#include "store.h"

#include <LittleFS.h>

namespace {

constexpr char NEW_COPY[] = "/new.tmp";

uint32_t checksum(const void *data, size_t size) {
  const uint8_t *bytes = static_cast<const uint8_t *>(data);
  uint32_t hash = 2166136261u;
  for (size_t i = 0; i < size; i++) hash = (hash ^ bytes[i]) * 16777619u;
  return hash;
}

}  // namespace

namespace store {

void begin() {
#if defined(ESP32)
  const bool ready = LittleFS.begin(true);  // unlike the ESP8266, formats a new board only when told to
#else
  const bool ready = LittleFS.begin();
#endif
  if (!ready) Serial.println("Flash file system failed, settings will not be saved");
}

bool read(const char *path, void *data, size_t size) {
  File file = LittleFS.open(path, "r");
  if (!file) return false;
  uint32_t sum = 0;
  const bool ok = file.size() == size + sizeof(sum) && file.read(static_cast<uint8_t *>(data), size) == static_cast<int>(size) &&
                  file.read(reinterpret_cast<uint8_t *>(&sum), sizeof(sum)) == sizeof(sum) &&
                  sum == checksum(data, size);
  file.close();
  return ok;
}

bool write(const char *path, const void *data, size_t size) {
  File file = LittleFS.open(NEW_COPY, "w");
  if (!file) return false;
  const uint32_t sum = checksum(data, size);
  const bool ok = file.write(static_cast<const uint8_t *>(data), size) == size &&
                  file.write(reinterpret_cast<const uint8_t *>(&sum), sizeof(sum)) == sizeof(sum);
  file.close();
  return ok && LittleFS.rename(NEW_COPY, path);
}

}  // namespace store
