// The firmware without the board: real effects, settings and web API at
// http://127.0.0.1:8266. The clock can be moved with GARLAND_TIME=<unix time>.
#include <sys/time.h>
#include <time.h>
#include <chrono>
#include <thread>
#include "clock.h"
#include "garland.h"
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

int main() {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  garland::begin();
  daytime::begin(garland::state().timezone);
  web::begin();
  puts("ready");
  while (!web::wifiForgetRequested() && !web::restartRequested()) {
    garland::tick();
    web::tick();
    delay(1);
  }
  settings::flush();
  puts(web::restartRequested() ? "restart into new firmware" : "Wi-Fi forgotten");
}
