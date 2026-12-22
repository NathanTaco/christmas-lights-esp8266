#include "network.h"

#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <WiFiManager.h>

#include "clock.h"
#include "config.h"
#include "garland.h"
#include "settings.h"
#include "web.h"

namespace {

constexpr uint32_t CONNECT_TIMEOUT_MS = 30000;
constexpr uint32_t PORTAL_RETRY_MS = 120000;

enum class Phase { Connecting, Setup, Online };

WiFiManager manager;
Phase phase = Phase::Connecting;
uint32_t phaseStartedAt = 0;

void enter(Phase next) {
  phase = next;
  phaseStartedAt = millis();
}

void connect() {
  WiFi.mode(WIFI_STA);
  WiFi.begin();  // the network saved by the setup page
  enter(Phase::Connecting);
}

void openSetup() {
  manager.startConfigPortal(SETUP_AP_NAME, SETUP_AP_PASSWORD);
  Serial.printf("Setup: join Wi-Fi \"%s\", password \"%s\"\n", SETUP_AP_NAME, SETUP_AP_PASSWORD);
  enter(Phase::Setup);
}

void goOnline() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);  // the page answers at once
  daytime::begin(garland::state().timezone);
  web::begin();
  MDNS.begin(DEVICE_HOSTNAME);
  MDNS.addService("http", "tcp", 80);
  Serial.printf("Open http://%s or http://%s.local\n", WiFi.localIP().toString().c_str(), DEVICE_HOSTNAME);
  enter(Phase::Online);
}

}  // namespace

namespace network {

void begin() {
  WiFi.mode(WIFI_STA);
  WiFi.hostname(DEVICE_HOSTNAME);
  manager.setHostname(DEVICE_HOSTNAME);
  manager.setDebugOutput(false);
  manager.setConfigPortalBlocking(false);
  manager.setConnectTimeout(20);
  manager.setTitle("Garland");
  std::vector<const char *> menu = {"wifi", "info", "exit"};
  manager.setMenu(menu);

  if (manager.getWiFiIsSaved()) {
    connect();
  } else {
    openSetup();
  }
}

void tick() {
  const uint32_t elapsed = millis() - phaseStartedAt;
  switch (phase) {
    case Phase::Connecting:
      if (WiFi.status() == WL_CONNECTED) {
        goOnline();
      } else if (elapsed >= CONNECT_TIMEOUT_MS) {
        openSetup();
      }
      break;

    case Phase::Setup:
      manager.process();
      if (manager.getConfigPortalActive()) {
        if (elapsed >= PORTAL_RETRY_MS && manager.getWiFiIsSaved() && WiFi.softAPgetStationNum() == 0) {
          manager.stopConfigPortal();
          connect();
        }
      } else if (WiFi.status() == WL_CONNECTED) {
        goOnline();
      } else {
        connect();  // the user left the setup page
      }
      break;

    case Phase::Online:
      MDNS.update();
      web::tick();
      if (web::wifiForgetRequested()) {
        delay(300);  // let the answer reach the phone
        settings::flush();
        manager.resetSettings();
        ESP.restart();
      }
      if (web::restartRequested()) {
        delay(500);
        settings::flush();
        ESP.restart();
      }
      break;
  }
}

}  // namespace network
