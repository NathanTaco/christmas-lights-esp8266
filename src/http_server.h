#pragma once

// The web server of the Arduino core, under one name for both boards.

#if defined(ESP32)

#include <WebServer.h>

// Browsers open spare connections and say nothing on them. The ESP32 library
// waits five seconds for each and serves nobody else meanwhile, long enough for a
// phone to give up on a request. Here the silent ones wait aside, and whoever has
// asked for something is served at once. The ESP8266 library does so by itself.
class HttpServer : public WebServer {
 public:
  using WebServer::WebServer;

  void handleClient() override {
    seat();
    Guest *next = nullptr;
    for (Guest &guest : guests) {
      if (guest.client.available()) {
        if (!next || waited(guest) > waited(*next)) next = &guest;
      } else if (!guest.client.connected() || waited(guest) > HTTP_MAX_DATA_WAIT) {
        guest.client = WiFiClient();  // hangs up
      }
    }
    if (!next) {
      delay(1);
      return;
    }
    _currentClient = next->client;
    next->client = WiFiClient();
    _currentStatus = HC_WAIT_READ;
    _statusChange = millis();
    WebServer::handleClient();  // answers and hangs up
  }

 private:
  struct Guest {
    WiFiClient client;
    uint32_t since = 0;
  };
  Guest guests[5];

  static uint32_t waited(const Guest &guest) { return millis() - guest.since; }

  // Takes in one new connection. With every seat taken the longest silent one leaves.
  void seat() {
    if (!_server.hasClient()) return;
    Guest *free = nullptr;
    for (Guest &guest : guests) {
      if (guest.client.available()) continue;
      if (!guest.client.connected()) {
        free = &guest;
        break;
      }
      if (!free || waited(guest) > waited(*free)) free = &guest;
    }
    if (!free) return;  // all of them have asked for something: their turn first
    free->client = _server.available();
    free->since = millis();
  }
};

#else

#include <ESP8266WebServer.h>
using HttpServer = ESP8266WebServer;

#endif
