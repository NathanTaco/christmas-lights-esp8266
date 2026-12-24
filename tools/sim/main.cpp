// The firmware without the board: real effects, settings and web API at
// http://127.0.0.1:8266, and music on the UDP port of the board. The clock can be moved with GARLAND_TIME=<unix time>.
#include <arpa/inet.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include <chrono>
#include <thread>
#include "clock.h"
#include "garland.h"
#include "music.h"
#include "web.h"

EspClass ESP;
SerialClass Serial;
CFastLED FastLED;
static const auto started = std::chrono::steady_clock::now();
template <typename T> static uint32_t since() { return std::chrono::duration_cast<T>(std::chrono::steady_clock::now() - started).count(); }
uint32_t micros() { return since<std::chrono::microseconds>(); }
uint32_t millis() { return since<std::chrono::milliseconds>(); }
void delay(uint32_t ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
uint16_t XY(uint8_t, uint8_t) { return 0; }
void configTime(const char *timezone, const char *, const char *) { setenv("TZ", timezone, 1); tzset(); }

// clock.cpp is compiled with these in place of time() and gettimeofday().
int simGettimeofday(timeval *at, void *) {
  static const time_t moved = getenv("GARLAND_TIME") ? atoll(getenv("GARLAND_TIME")) : 0;
  if (!moved) return gettimeofday(at, nullptr);
  at->tv_sec = moved + millis() / 1000;
  at->tv_usec = millis() % 1000 * 1000;
  return 0;
}
time_t simTime(time_t *) { timeval at; simGettimeofday(&at, nullptr); return at.tv_sec; }

static int openSound() {
  sockaddr_in at{};
  at.sin_family = AF_INET;
  at.sin_port = htons(music::PORT);
  at.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  const int sound = socket(AF_INET, SOCK_DGRAM, 0);
  fcntl(sound, F_SETFL, O_NONBLOCK);
  if (bind(sound, reinterpret_cast<sockaddr *>(&at), sizeof(at)) != 0) puts("no music: the port is taken");
  return sound;
}

int main() {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  garland::begin();
  daytime::begin(garland::state().timezone);
  web::begin();
  const int sound = openSound();
  puts("ready");
  while (!web::wifiForgetRequested() && !web::restartRequested()) {
    uint8_t packet[64];
    for (ssize_t size; (size = recv(sound, packet, sizeof(packet), 0)) > 0;) music::hear(packet, size);
    garland::tick();
    web::tick();
    delay(1);
  }
  settings::flush();
  puts(web::restartRequested() ? "restart into new firmware" : "Wi-Fi forgotten");
}
