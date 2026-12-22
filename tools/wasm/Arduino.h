#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
using std::max; using std::min;
#define ARDUINO 10819
#define PROGMEM
#define memcpy_P memcpy
#define pgm_read_byte(p) (*(const uint8_t*)(p))
#define pgm_read_word(p) (*(const uint16_t*)(p))
#define pgm_read_dword(p) (*(const uint32_t*)(p))
#define constrain(v,a,b) ((v)<(a)?(a):((v)>(b)?(b):(v)))
uint32_t millis(); uint32_t micros(); void delay(uint32_t);
struct EspClass { uint32_t random(); }; extern EspClass ESP;
