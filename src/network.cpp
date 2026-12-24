#include "network.h"

#if defined(ESP32)
#include <ESPmDNS.h>
#include <WiFi.h>
#else
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#endif
#include <WiFiManager.h>
#include <WiFiUdp.h>

#include "clock.h"
#include "config.h"
#include "garland.h"
#include "music.h"
#include "settings.h"
#include "web.h"

namespace {

constexpr uint32_t CONNECT_TIMEOUT_MS = 30000;
constexpr uint32_t PORTAL_RETRY_MS = 120000;

enum class Phase { Connecting, Setup, Online };

WiFiManager manager;
WiFiUDP sound;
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

// Only the latest packet counts; a late one would be a beat behind.
void listen() {
  while (sound.parsePacket() > 0) {
    uint8_t packet[64];
    const int size = sound.read(packet, sizeof(packet));
    if (size > 0) music::hear(packet, size);
  }
}

void openSetup() {
  manager.startConfigPortal(SETUP_AP_NAME, SETUP_AP_PASSWORD);
  Serial.printf("Setup: join Wi-Fi \"%s\", password \"%s\"\n", SETUP_AP_NAME, SETUP_AP_PASSWORD);
  enter(Phase::Setup);
}

void goOnline() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  // Without naps the page answers at once.
#if defined(ESP32)
  WiFi.setSleep(false);
#else
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
#endif
  daytime::begin(garland::state().timezone);
  web::begin();
  sound.begin(music::PORT);
  MDNS.begin(DEVICE_HOSTNAME);
  MDNS.addService("http", "tcp", 80);
  Serial.printf("Open http://%s or http://%s.local\n", WiFi.localIP().toString().c_str(), DEVICE_HOSTNAME);
  enter(Phase::Online);
}

}  // namespace

namespace network {

void begin() {
#if defined(ESP32)
  WiFi.setHostname(DEVICE_HOSTNAME);  // here it has to come first
  WiFi.mode(WIFI_STA);
#else
  WiFi.mode(WIFI_STA);
  WiFi.hostname(DEVICE_HOSTNAME);
#endif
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
#if !defined(ESP32)
      MDNS.update();
#endif
      listen();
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
