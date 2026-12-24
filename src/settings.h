#pragma once

#include "shape.h"
#include "sparkles.h"

// How one effect gives way to the next.
enum class Wipe : uint8_t { Down, Around, Dissolve, Curtain, Count };

// Where the first LED, the one wired to the board, sits on the tree.
enum class WireStart : uint8_t { Top, Foot, Count };

// Which way the built-in effects travel; fire and rain have a way of their own.
enum class Motion : uint8_t { Down, Up, Alternate, Count };

// What to do when the power comes back.
enum class PowerUp : uint8_t { AsBefore, On, Off, Count };

// Everything the user can change; survives a power cut.
struct Settings {
  static constexpr uint8_t FAVORITE_BYTES = 15;       // one bit for every effect id up to 119,
  static constexpr uint8_t MORE_FAVORITE_BYTES = 17;  // and for the rest up to 255
  static constexpr uint8_t TIMEZONE_BYTES = 48;

  bool on = true;
  bool autoplay = true;
  bool sparkles = true;
  uint8_t mode = 0;         // effect id, see effects::LIST and recipes.h
  uint8_t brightness = 60;  // percent as the eye sees it
  uint8_t playGroup = 0;    // autoplay stays in this group, see effects::groupOf and groups.h; 0 = no
  uint16_t speed = 100;     // percent

  // The garland and the tree.
  uint16_t ledCount = MAX_LEDS;  // all LEDs on the wire
  uint16_t skipStart = 0;        // hidden ones, always dark: next to the board
  uint16_t skipEnd = 0;          // and at the far end
  WireStart start = WireStart::Top;
  Shape shape;  // shape.leds is worked out from the three counts above
  uint8_t backLevel = 100;  // percent
  bool wallLight = false;
  uint8_t wallColor[3] = {255, 140, 40};

  // The show.
  Motion motion = Motion::Down;
  Wipe wipe = Wipe::Down;
  uint16_t wipeTenths = 40;  // tenths of a second, in autoplay
  uint16_t autoplaySeconds = 30;
  uint8_t favorites[FAVORITE_BYTES] = {};  // none = autoplay shows everything

  // Power and colour.
  uint16_t maxMilliamps = 2000;
  uint8_t warmth = 0;  // percent: takes blue and some green out of every colour
  PowerUp powerUp = PowerUp::AsBefore;

  // Time.
  bool schedule = false;
  bool atSunset = true;
  uint16_t onMinute = 17 * 60;  // of the day; also when the sun never sets
  uint16_t offMinute = 23 * 60 + 30;
  int16_t latitude = 0;  // tenths of a degree
  int16_t longitude = 0;
  char timezone[TIMEZONE_BYTES] = "";  // POSIX form, sent by the phone
  bool newYear = true;

  // Since version 2.3. New settings are only ever added here, at the end: a shorter
  // record of an older version is then still read, see load().
  Sparkles sparkleLook;

  // Since version 2.9.
  uint8_t moreFavorites[MORE_FAVORITE_BYTES] = {};

  bool isFavorite(uint8_t id) const { return favoriteByte(id) >> id % 8 & 1; }
  void setFavorite(uint8_t id, bool on);

  // Brings shape.leds in line with the counts; false when nothing sensible is left.
  bool fitShape();
  bool isValid() const;

 private:
  uint8_t favoriteByte(uint8_t id) const {
    return id / 8 < FAVORITE_BYTES ? favorites[id / 8] : moreFavorites[id / 8 - FAVORITE_BYTES];
  }
};

namespace settings {

// Returns the stored settings, or the defaults when nothing valid is stored.
Settings load();

// Writes to flash a few seconds after the last call, so that dragging a slider
// costs one flash write instead of dozens.
void saveSoon(const Settings &value);
void tick();
void flush();

}  // namespace settings
