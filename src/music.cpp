#include "music.h"

#include "scatter.h"

namespace {

using music::BANDS;

constexpr uint32_t PATIENCE_MS = 3000;  // a pause this long means nobody is sending any more
constexpr uint8_t RINGS = 4;
constexpr uint32_t RING_MS = 900;    // from the foot to the top and out
constexpr uint8_t FALL = 2;          // how fast a band dies away: levels in 4 ms
constexpr uint8_t GLOW = 70;       // of the lights that have nothing to play: a silent tree is not a black one
constexpr uint32_t PEAK_FALL_MS = 6;  // the dot above a column comes down one level in this time

// What was heard last.
uint8_t heard[BANDS];
uint8_t heardVolume = 0;
uint8_t beats = 0;
uint32_t heardAt = 0;
bool everHeard = false;

// What is shown. Jumps up with the sound and dies away softly.
uint8_t level[BANDS];
uint8_t peak[BANDS];
uint8_t volume = 0;
uint32_t followedAt = 0;
uint32_t peaksAt = 0;

uint8_t beatsSeen = 0;
uint8_t hue = 0;  // another one on every beat
uint32_t ringAt[RINGS];
uint8_t ringHue[RINGS];
bool ringOn[RINGS];
uint8_t nextRing = 0;

uint8_t falling(uint32_t sinceMs) { return sinceMs >= 255 ? 0 : 255 - sinceMs; }

// Two beats a second, cymbals in between and a tune wandering over the middle.
void playOwnBeat(uint32_t now) {
  const uint8_t kick = falling(now % 500);
  const uint8_t cymbal = falling((now + 250) % 500 * 2);
  heardVolume = 70 + scale8(kick, 150);
  beats = now / 500;
  for (uint8_t b = 0; b < BANDS; b++) {
    if (b < 4) {
      heard[b] = scale8(kick, 255 - b * 40);
    } else if (b > 11) {
      heard[b] = scale8(cymbal, 130 + b * 8);
    } else {
      heard[b] = scale8(sin8(now / 9 + b * 37), sin8(now / 23 + b * 90));
    }
  }
}

// Brings the picture up to the sound, once for every frame.
void follow() {
  const uint32_t now = millis();
  if (!music::isHearing()) playOwnBeat(now);

  const uint32_t passed = now - followedAt;
  if (passed >= 4) {
    followedAt = now;
    const uint8_t fall = min<uint32_t>(passed * FALL / 4, 255);
    for (uint8_t b = 0; b < BANDS; b++) level[b] = max(heard[b], qsub8(level[b], fall));
    volume = max(heardVolume, qsub8(volume, fall));
  }
  const uint8_t lower = min<uint32_t>((now - peaksAt) / PEAK_FALL_MS, 255);
  if (lower) peaksAt = now;
  for (uint8_t b = 0; b < BANDS; b++) peak[b] = max(level[b], qsub8(peak[b], lower));

  if (beats == beatsSeen) return;
  beatsSeen = beats;
  hue += 47;  // far enough to look like another colour, and never the same round
  ringAt[nextRing] = now;
  ringHue[nextRing] = hue;
  ringOn[nextRing] = true;
  nextRing = (nextRing + 1) % RINGS;
}

uint8_t bass() { return max(level[0], max(level[1], level[2])); }
uint8_t treble() { return max(level[12], max(level[13], level[14])); }

// Low notes at the foot, high ones at the top, every light as bright as its own note.
void spectrum(CRGB *out, uint16_t leds, const Geometry &tree) {
  for (uint16_t i = 0; i < leds; i++) {
    const uint8_t up = 255 - tree.height[i];
    const uint16_t at = up * (BANDS - 1);
    const uint8_t band = min(at / 255, BANDS - 2);
    const uint8_t loud = lerp8by8(level[band], level[band + 1], min(at - band * 255, 255));
    // The loudest go towards white.
    out[i] = CHSV(scale8(up, 215), 255 - qsub8(loud, 215) * 3, max(loud, GLOW));
  }
}

// Eight columns side by side, the low notes on the viewers' left. The back mirrors the front.
void equalizer(CRGB *out, uint16_t leds, const Geometry &tree) {
  const uint8_t halfTurn = tree.turnHeight() / 2 + 1;
  for (uint16_t i = 0; i < leds; i++) {
    int16_t side = static_cast<int8_t>(tree.angle[i]);  // -64 is on the left, 63 on the right
    if (side > 63) side = 127 - side;
    if (side < -64) side = -128 - side;
    const uint8_t column = (side + 64) / 16;
    const uint8_t loud = max(level[column * 2], level[column * 2 + 1]);
    const uint8_t top = max(peak[column * 2], peak[column * 2 + 1]);
    const uint8_t up = 255 - tree.height[i];
    // Green at the foot, then yellow, red at the top. The end of a column is soft.
    const int16_t inside = loud < 8 ? 0 : (loud - up) * 12 + 128;
    out[i] = CHSV(96 - scale8(up, 96), 255, constrain(inside, GLOW, 255));
    if (top > 30 && abs(up - top) < halfTurn) out[i] = CRGB(255, 230, 200);
  }
}

// Every beat sends a ring up the tree, each in a colour of its own.
void rings(CRGB *out, uint16_t leds, const Geometry &tree) {
  const uint32_t now = millis();
  const CRGB glow = CHSV(hue + 128, 200, GLOW + volume / 4);
  for (uint16_t i = 0; i < leds; i++) out[i] = glow;
  for (uint8_t r = 0; r < RINGS; r++) {
    const uint32_t age = now - ringAt[r];
    if (!ringOn[r] || age >= RING_MS) {
      ringOn[r] = false;
      continue;
    }
    const int16_t front = age * 340 / RING_MS;
    const CRGB color = CHSV(ringHue[r], 255, 255);
    for (uint16_t i = 0; i < leds; i++) {
      const int16_t behind = front - (255 - tree.height[i]);
      const int16_t bright = behind < 0 ? 255 + behind * 18 : 255 - behind * 3;  // a sharp edge and a tail
      if (bright > 0) out[i] = blend(out[i], color, bright);
    }
  }
}

// The whole tree breathes with the bass and changes colour on the beat; high notes glitter.
void pulse(CRGB *out, uint16_t leds, const Geometry &tree) {
  const uint8_t bright = GLOW + scale8(bass(), 255 - GLOW);
  const uint8_t glitter = treble();
  const uint32_t moment = millis() / 70;
  for (uint16_t i = 0; i < leds; i++) {
    out[i] = CHSV(hue + tree.height[i] / 7, 235, bright);
    if ((scatter(i, moment, 40) & 1023) < glitter / 4) out[i] = CRGB::White;
  }
}

// Fills from the foot up, as far as the music is loud.
void column(CRGB *out, uint16_t leds, const Geometry &tree) {
  const uint8_t halfTurn = tree.turnHeight() / 2 + 1;
  for (uint16_t i = 0; i < leds; i++) {
    const uint8_t up = 255 - tree.height[i];
    const int16_t inside = volume < 8 ? 0 : (volume - up) * 10 + 128;
    out[i] = CHSV(160 - scale8(up, 160), 245, constrain(inside, GLOW, 255));
    if (volume > 20 && abs(up - volume) < halfTurn) out[i] = CRGB(255, 230, 200);
  }
}

}  // namespace

namespace music {

void hear(const uint8_t *packet, size_t size) {
  if (size != PACKET_BYTES || packet[0] != 'G' || packet[1] != 'M' || packet[2] != 1) return;
  if (!isHearing()) beatsSeen = packet[3];  // the count of a new sender is not a beat
  beats = packet[3];
  heardVolume = packet[4];
  memcpy(heard, packet + 5, BANDS);
  heardAt = millis();
  everHeard = true;
}

bool isHearing() { return everHeard && millis() - heardAt < PATIENCE_MS; }

void render(uint8_t id, CRGB *out, uint16_t leds, const Geometry &tree) {
  follow();
  switch (id - FIRST_ID) {
    case 0: spectrum(out, leds, tree); break;
    case 1: equalizer(out, leds, tree); break;
    case 2: rings(out, leds, tree); break;
    case 3: pulse(out, leds, tree); break;
    case 4: column(out, leds, tree); break;
  }
}

}  // namespace music
