#pragma once

#include <stddef.h>

// Small binary records on the flash file system. A record is replaced only once
// its new copy is complete, so a power cut never leaves a broken one.
namespace store {

void begin();
bool read(const char *path, void *data, size_t size);
bool write(const char *path, const void *data, size_t size);

}  // namespace store
