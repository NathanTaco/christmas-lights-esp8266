#pragma once
#include "Arduino.h"
#define U_FLASH 0
struct UpdaterClass {
  size_t size = 0, got = 0; bool bad = false;
  bool begin(size_t s, int) { if (size || s > 1000000) return false; size = s; got = 0; bad = false; return true; }
  size_t write(uint8_t *d, size_t n) { if (!got && n && d[0] != 0xE9) bad = true; got += n; return bad || got > size ? 0 : n; }
  bool end() { const bool ok = size && got == size && !bad; size = 0; return ok; }
};
inline UpdaterClass Update;
