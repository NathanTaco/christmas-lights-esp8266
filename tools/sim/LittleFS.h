#pragma once
#include <sys/stat.h>
#include "Arduino.h"
class File {
 public:
  File(FILE *f = nullptr) : f(f) {}
  explicit operator bool() const { return f; }
  size_t size() { struct stat s; fflush(f); fstat(fileno(f), &s); return s.st_size; }
  int read(uint8_t *d, size_t n) { return fread(d, 1, n, f); }
  size_t write(const uint8_t *d, size_t n) { return fwrite(d, 1, n, f); }
  void close() { if (f) fclose(f); f = nullptr; }
 private:
  FILE *f;
};
struct FakeFS {
  std::string root = getenv("GARLAND_FS") ? getenv("GARLAND_FS") : "garland-fs";
  bool begin() { mkdir(root.c_str(), 0755); return true; }
  File open(const char *name, const char *mode) { return File(fopen((root + name).c_str(), *mode == 'r' ? "rb" : "wb")); }
  bool rename(const char *a, const char *b) { return ::rename((root + a).c_str(), (root + b).c_str()) == 0; }
};
static FakeFS LittleFS;
