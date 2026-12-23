#include "firmware.h"

#if defined(ESP32)
#include <Update.h>
#include <mbedtls/sha256.h>
#else
#include <Crypto.h>
#include <Updater.h>
#endif

#include "store.h"

namespace {

constexpr char PATH[] = "/password1.bin";
constexpr uint32_t WAIT_AFTER_MISTAKE_MS = 3000;

struct Secret {
  uint8_t hash[32];
};

uint32_t mistakeAt = 0;
bool mistaken = false;
const char *problem = nullptr;
bool nothingYet = true;  // of the new firmware

Secret secretOf(const String &password) {
  Secret secret;
#if defined(ESP32)
  const String salted = String(static_cast<uint32_t>(ESP.getEfuseMac() >> 16), HEX) + ':' + password;
  mbedtls_sha256(reinterpret_cast<const uint8_t *>(salted.c_str()), salted.length(), secret.hash, 0);
#else
  const String salted = String(ESP.getChipId(), HEX) + ':' + password;
  experimental::crypto::SHA256::hash(salted.c_str(), salted.length(), secret.hash);
#endif
  return secret;
}

bool isRight(const String &password) {
  Secret stored;
  if (!store::read(PATH, &stored, sizeof(stored))) return false;
  if (mistaken && millis() - mistakeAt < WAIT_AFTER_MISTAKE_MS) return false;  // no quick guessing
  const Secret given = secretOf(password);
  uint8_t difference = 0;
  for (size_t i = 0; i < sizeof(stored.hash); i++) difference |= stored.hash[i] ^ given.hash[i];
  mistaken = difference != 0;
  mistakeAt = millis();
  return !mistaken;
}

// Firmware for the ESP8266 and for the ESP32 begins with the same mark, and the wrong one
// would leave the board dead until the next USB cable. The address the program starts at
// tells them apart: 0x4010.... on the ESP8266, 0x4008.... or 0x4009.... on the ESP32.
bool isForThisBoard(const uint8_t *image, size_t size) {
#if defined(ESP32)
  constexpr uint16_t MEMORY = 0x400;
#else
  constexpr uint16_t MEMORY = 0x401;
#endif
  return size >= 8 && image[0] == 0xE9 && (image[7] << 8 | image[6]) >> 4 == MEMORY;
}

}  // namespace

namespace firmware {

bool hasPassword() {
  Secret stored;
  return store::read(PATH, &stored, sizeof(stored));
}

bool setPassword(const String &old, const String &fresh) {
  if (fresh.length() < MIN_PASSWORD || (hasPassword() && !isRight(old))) return false;
  const Secret secret = secretOf(fresh);
  return store::write(PATH, &secret, sizeof(secret));
}

void start(const String &password, uint32_t size) {
  problem = nullptr;
  nothingYet = true;
  if (!isRight(password)) {
    problem = "password";
  } else if (size == 0 || !Update.begin(size, U_FLASH)) {
    problem = "size";
  }
}

void write(uint8_t *data, size_t size) {
  if (problem) return;
  if (nothingYet && !isForThisBoard(data, size)) {
    problem = "file";
    return;
  }
  nothingYet = false;
  if (Update.write(data, size) != size) problem = "file";
}

const char *finish() {
  const bool complete = Update.end();  // also clears up after a failure, ready for the next try
  if (!problem && !complete) problem = "file";
  const char *result = problem;
  problem = "file";  // until the next start()
  return result;
}

}  // namespace firmware
