#pragma once

#include <Arduino.h>

// New firmware over Wi-Fi. Nobody may send any until a password has been set.
namespace firmware {

constexpr char VERSION[] = "2.5";
constexpr uint8_t MIN_PASSWORD = 8;

bool hasPassword();
// The first password needs no old one. False when the old one is wrong or the new one too short.
bool setPassword(const String &old, const String &fresh);

// The upload arrives piece by piece; after the first failure the rest is ignored.
void start(const String &password, uint32_t size);
void write(uint8_t *data, size_t size);
const char *finish();  // nullptr = done, restart; otherwise what went wrong

}  // namespace firmware
