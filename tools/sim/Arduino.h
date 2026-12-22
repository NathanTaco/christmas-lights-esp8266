// Just enough of the Arduino world to run the firmware on a computer.
#pragma once
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
using std::max;
using std::min;
#define ARDUINO 10819
#define PROGMEM
#define PGM_P const char *
#define memcpy_P memcpy
#define HEX 16
#define pgm_read_byte(p) (*(const uint8_t *)(p))
#define pgm_read_word(p) (*(const uint16_t *)(p))
#define pgm_read_dword(p) (*(const uint32_t *)(p))
#define constrain(v, a, b) ((v) < (a) ? (a) : ((v) > (b) ? (b) : (v)))
uint32_t millis();
uint32_t micros();
void delay(uint32_t ms);
void configTime(const char *timezone, const char *, const char *);

class String : public std::string {
 public:
  using std::string::string;
  String() {}
  String(const std::string &s) : std::string(s) {}
  explicit String(char c) : std::string(1, c) {}
  explicit String(long v) : std::string(std::to_string(v)) {}
  explicit String(int v) : std::string(std::to_string(v)) {}
  String(unsigned v, int) { char b[12]; snprintf(b, sizeof(b), "%x", v); assign(b); }
  long toInt() const { return atol(c_str()); }
};
inline String operator+(const String &a, const char *b) { return String(std::string(a) + b); }
inline String operator+(const String &a, char b) { return String(std::string(a) + b); }
inline String operator+(const String &a, const String &b) { return String(std::string(a) + std::string(b)); }

struct EspClass {
  uint32_t random() { return micros() * 2654435761u; }
  uint32_t getChipId() { return 0xC0FFEE; }
  uint32_t getFreeHeap() { return 30000; }
};
extern EspClass ESP;
struct SerialClass {
  void println(const char *text) { puts(text); }
};
extern SerialClass Serial;
