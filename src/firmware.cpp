#include "firmware.h"

#include <Crypto.h>
#include <Updater.h>

#include "store.h"

namespace {

constexpr char PATH[] = "/password1.bin";
constexpr uint32_t WAIT_AFTER_MISTAKE_MS = 3000;

using experimental::crypto::SHA256;

struct Secret {
  uint8_t hash[SHA256::NATURAL_LENGTH];
};

uint32_t mistakeAt = 0;
bool mistaken = false;
const char *problem = nullptr;

Secret secretOf(const String &password) {
  Secret secret;
  const String salted = String(ESP.getChipId(), HEX) + ':' + password;
  SHA256::hash(salted.c_str(), salted.length(), secret.hash);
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
  if (!isRight(password)) {
    problem = "password";
  } else if (size == 0 || !Update.begin(size, U_FLASH)) {
    problem = "size";
  }
}

void write(uint8_t *data, size_t size) {
  if (!problem && Update.write(data, size) != size) problem = "file";
}

const char *finish() {
  const bool complete = Update.end();  // also clears up after a failure, ready for the next try
  if (!problem && !complete) problem = "file";
  const char *result = problem;
  problem = "file";  // until the next start()
  return result;
}

}  // namespace firmware
