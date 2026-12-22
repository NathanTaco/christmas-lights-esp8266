#pragma once
#include "Arduino.h"
namespace experimental { namespace crypto {
struct SHA256 {  // not the real one: good enough to tell passwords apart
  static constexpr uint8_t NATURAL_LENGTH = 32;
  static void *hash(const void *data, size_t size, void *out) {
    uint32_t h = 2166136261u;
    for (int i = 0; i < 32; i++) {
      for (size_t k = 0; k < size; k++) h = (h ^ ((const uint8_t *)data)[k]) * 16777619u;
      ((uint8_t *)out)[i] = h >> 13;
    }
    return out;
  }
};
}}
