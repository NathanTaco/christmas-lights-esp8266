#include "recipe.h"

#include <stdio.h>
#include <stdlib.h>

#include <utility>

namespace {

// Everything here is computed from the clock alone, with no state between
// frames. "Random" values come from hashing the number of a flake and the
// number of its current flight.
uint16_t hash(uint32_t a, uint32_t b, uint32_t salt) {
  uint32_t x = a * 73856093u ^ b * 19349663u ^ (salt + 1) * 83492791u;
  x ^= x >> 13;
  x *= 0x5bd1e995u;
  x ^= x >> 15;
  return x;
}

struct Flight {
  uint32_t number;  // how many flights came before
  uint16_t part;    // 0..4095: how much of this one has passed
};

// Endless flights of roughly the given length; each item keeps its own rhythm.
Flight flightOf(uint16_t item, uint32_t ms, uint32_t period) {
  const uint32_t length = period * (192 + hash(item, 0, 1) % 128) / 256;
  const uint32_t at = ms + hash(item, 0, 2) % length;
  return {at / length, static_cast<uint16_t>(at % length * 4096 / length)};
}

class LayerPainter {
 public:
  LayerPainter(const LayerSpec &spec, CRGB *out, uint16_t leds, const Geometry &tree, uint32_t ms)
      : spec(spec), out(out), leds(leds), tree(tree), ms(ms), period(max<uint32_t>(spec.period, 1) * 100),
        level(dim8_video(spec.level * 255 / 100)) {}

  void paint() {
    switch (spec.pattern) {
      case Pattern::Snow: snow(); break;
      case Pattern::Icicles: icicles(); break;
      case Pattern::Fireworks: fireworks(); break;
      case Pattern::Twinkle: twinkle(); break;
      case Pattern::Turns: turns(); break;
      default: stripes(); break;
    }
  }

 private:
  const LayerSpec &spec;
  CRGB *out;
  const uint16_t leds;
  const Geometry &tree;
  const uint32_t ms;
  const uint32_t period;
  const uint8_t level;  // as the eye sees it: 50 % looks half as bright

  void light(uint16_t led, CRGB color, uint8_t brightness = 255) {
    color.nscale8(scale8(brightness, level));
    out[led] |= color;  // CRGB's |= keeps the brighter value of every channel
  }

  CRGB anyColor(uint16_t seed) const { return spec.colors[seed % spec.colorCount]; }

  int16_t heightOf(uint16_t led) const { return spec.reverse ? 255 - tree.height[led] : tree.height[led]; }

  void blob(uint8_t angle, int16_t height, uint8_t radius, const CRGB &color, uint8_t brightness) {
    const uint32_t radius2 = static_cast<uint32_t>(radius) * radius;
    for (uint16_t i = 0; i < leds; i++) {
      if (abs(tree.height[i] - height) >= radius) continue;
      const uint32_t distance2 = tree.distance2(i, angle, height);
      if (distance2 >= radius2) continue;
      light(i, color, scale8(dim8_video(255 - distance2 * 255 / radius2), brightness));
    }
  }

  // Flakes drift down the branches. They must span the gap between two turns,
  // or they would go dark on the way from one to the next.
  void snow() {
    const uint8_t radius = min<uint16_t>(tree.turnHeight() * (70 + spec.size * 3 / 2) / 100, 120);
    for (uint8_t k = 0; k < spec.amount; k++) {
      const Flight f = flightOf(k, ms, period);
      // The cone is wider below, so more flakes appear there.
      const uint8_t from = max(hash(k, f.number, 3) & 255, hash(k, f.number, 4) & 255) * 200 / 255;
      int16_t height = from + static_cast<int32_t>(f.part) * (255 + radius) / 4096;
      if (height > 255 + radius) continue;
      const uint8_t sway = (sin8(f.part / 12 + hash(k, 0, 5)) - 128) / 10;
      const uint8_t fadeIn = min(255, f.part / 2);
      if (spec.reverse) height = 255 - height;
      blob(hash(k, f.number, 6) + sway, height, radius, anyColor(hash(k, f.number, 7)), fadeIn);
    }
  }

  // Bright drops run down in straight columns and leave a melting tail.
  void icicles() {
    const uint8_t columns = max<uint8_t>(spec.amount, 2);
    const int16_t tail = 25 + spec.size * 2;
    const int16_t nose = tree.turnHeight();
    int16_t heads[40], tops[40];
    CRGB colors[40];
    for (uint8_t c = 0; c < columns; c++) {
      const Flight f = flightOf(c, ms, period);
      tops[c] = (hash(c, f.number, 3) & 255) * 80 / 255;
      heads[c] = tops[c] + static_cast<int32_t>(f.part) * (255 + tail - tops[c]) / 4096;
      colors[c] = anyColor(hash(c, f.number, 4));
    }
    for (uint16_t i = 0; i < leds; i++) {
      const uint16_t place = tree.angle[i] * columns;
      const uint8_t c = place >> 8;
      const uint8_t offCentre = abs((place & 255) - 128);
      const int16_t height = heightOf(i);
      const int16_t behind = heads[c] - height;
      if (height < tops[c] || behind <= -nose || behind >= tail) continue;
      const uint8_t along = behind < 0 ? 255 + behind * 255 / nose : dim8_video(255 - behind * 255 / tail);
      const uint8_t across = offCentre < 75 ? 255 : (128 - offCentre) * 255 / 53;
      const bool isHead = behind < nose;
      light(i, isHead ? blend(colors[c], CRGB::White, 90) : colors[c], scale8(along, across));
    }
  }

  // Bursts open into a ring and fade out.
  void fireworks() {
    const uint8_t bursts = min<uint8_t>(spec.amount, 16);
    const int16_t thickness = max<int16_t>(tree.turnHeight(), 14);
    for (uint8_t k = 0; k < bursts; k++) {
      const Flight f = flightOf(k, ms, period);
      const uint8_t angle = hash(k, f.number, 3);
      const int16_t centre = 45 + (hash(k, f.number, 4) & 255) * 175 / 255;
      const CRGB color = anyColor(hash(k, f.number, 5));
      const uint8_t opening = ease8InOutQuad(min(255, f.part / 10));
      const int16_t radius = (25 + spec.size * 3 / 2) * opening / 255;
      const uint8_t fade = f.part < 1200 ? 255 : 255 - (f.part - 1200) * 255 / 2896;
      for (uint16_t i = 0; i < leds; i++) {
        const uint16_t distance = sqrt16(min<uint32_t>(tree.distance2(i, angle, centre), 65535));
        const int16_t off = abs(static_cast<int16_t>(distance) - radius);
        if (off < thickness) {
          light(i, color, scale8(255 - off * 255 / thickness, fade));
        } else if (distance < radius && (hash(i, ms / 70, k) & 7) == 0) {
          light(i, color, fade / 2);  // crackling sparks inside the ring
        }
      }
    }
  }

  // Every light breathes on its own.
  void twinkle() {
    const uint8_t share = min(255, spec.amount * 255 / 40);
    const uint16_t shine = 800 + spec.size * 32;
    for (uint16_t i = 0; i < leds; i++) {
      const Flight f = flightOf(i, ms, period);
      if ((hash(i, f.number, 3) & 255) > share || f.part >= shine) continue;
      const uint8_t wave = f.part * 255 / shine;
      light(i, anyColor(hash(i, f.number, 4)), dim8_video(quadwave8(wave)));
    }
  }

  // A random share of the lights comes up, stays, goes out; then the next share
  // in the next colour.
  void turns() {
    const uint32_t rise = spec.size * 100UL;
    const uint32_t fall = spec.smooth * 100UL;
    const bool overlap = spec.reverse;
    // Overlapping shares never pile up: the third one waits until the first is dark.
    const uint32_t length = overlap ? max<uint32_t>(rise + period, fall) : rise + period + fall;
    const uint32_t turn = ms / length;
    const uint32_t at = ms % length;
    const uint32_t litUntil = overlap ? length : rise + period;

    if (at < rise) {
      lightShare(turn, at * 255 / rise);
    } else {
      lightShare(turn, at < litUntil ? 255 : 255 - (at - litUntil) * 255 / fall);
    }
    if (overlap && turn > 0 && at < fall) lightShare(turn - 1, 255 - at * 255 / fall);
  }

  // Every DECK neighbouring lights are shuffled like cards and dealt out share by
  // share. So a share is exact, spread over the whole garland, and a light waits
  // until all the others have had their turn.
  static constexpr uint8_t DECK = 20;

  void lightShare(uint32_t turn, uint8_t brightness) {
    const uint8_t share = min<uint8_t>(spec.amount, DECK);
    uint8_t turnsPerDeal = 1;
    while (turnsPerDeal * share % DECK) turnsPerDeal++;
    const uint8_t first = turn % turnsPerDeal * share % DECK;
    const CRGB color = spec.colors[turn % spec.colorCount];
    brightness = dim8_video(brightness);  // an even change for the eye
    uint8_t order[DECK];
    for (uint16_t start = 0; start < leds; start += DECK) {
      deal(order, start, turn / turnsPerDeal, share);
      for (uint8_t k = 0; k < share; k++) {
        const uint16_t led = start + order[(first + k) % DECK];
        if (led < leds) light(led, color, brightness);
      }
    }
  }

  static void shuffle(uint8_t *order, uint16_t start, uint32_t number) {
    for (uint8_t i = 0; i < DECK; i++) order[i] = i;
    for (uint8_t i = DECK - 1; i > 0; i--) std::swap(order[i], order[hash(start + i, number, 8) % (i + 1)]);
  }

  static void deal(uint8_t *order, uint16_t start, uint32_t number, uint8_t share) {
    shuffle(order, start, number);
    if (number == 0 || share * 3 > DECK) return;
    // Lights that closed the previous deal must not open this one. They change
    // places with lights from the middle, so the end of a deal stays as shuffled.
    uint8_t before[DECK];
    bool tired[DECK] = {};
    shuffle(before, start, number - 1);
    for (uint8_t k = 1; k <= share; k++) tired[before[DECK - k]] = true;
    uint8_t spare = share;
    for (uint8_t k = 0; k < share; k++) {
      if (!tired[order[k]]) continue;
      while (tired[order[spare]]) spare++;
      std::swap(order[k], order[spare++]);
    }
  }

  // Rings, sectors, diagonals, wire and fill are the same stripes along
  // different coordinates.
  void stripes() {
    const uint16_t repeats = spec.pattern == Pattern::Fill ? 1 : min<uint8_t>(spec.amount, 20);
    uint16_t shift = (ms % period) * 65536 / period * repeats;
    if (spec.reverse) shift = -shift;
    for (uint16_t i = 0; i < leds; i++) {
      uint16_t place = 0;
      switch (spec.pattern) {
        case Pattern::Rings: place = tree.height[i] * 257; break;
        case Pattern::Carousel: place = tree.angle[i] * 256; break;
        case Pattern::Candy: place = tree.angle[i] * 256 + tree.height[i] * 400; break;
        case Pattern::Wire: place = static_cast<uint32_t>(i) * 65536 / leds; break;
        default: break;
      }
      stripe(i, place * repeats - shift);
    }
  }

  void stripe(uint16_t led, uint16_t place) {
    const uint32_t scaled = static_cast<uint32_t>(place) * spec.colorCount;
    const uint8_t index = scaled >> 16;
    const uint8_t part = scaled >> 8;
    if (spec.size < 100 && spec.pattern != Pattern::Fill) {  // stripes with gaps between them
      const int16_t offCentre = abs(part - 128) * 2;
      const int16_t half = spec.size * 255 / 100;
      const int16_t soft = 12 + spec.smooth * 3 / 2;
      if (offCentre >= half + soft) return;
      light(led, spec.colors[index], offCentre <= half - soft ? 255 : (half + soft - offCentre) * 255 / (2 * soft));
      return;
    }
    const uint8_t hold = 255 - spec.smooth * 255 / 100;
    const CRGB &next = spec.colors[(index + 1) % spec.colorCount];
    light(led, part <= hold ? spec.colors[index] : blend(spec.colors[index], next, (part - hold) * 255 / (255 - hold)));
  }
};

}  // namespace

bool LayerSpec::parse(const char *text) {
  constexpr uint8_t NUMBERS = 7;
  constexpr long LOW_LIMIT[NUMBERS] = {0, 0, 0, 0, 1, 1, 2};
  constexpr long HIGH_LIMIT[NUMBERS] = {static_cast<long>(Pattern::Count) - 1, 1, 100, 100, 40, 100, 600};
  long numbers[NUMBERS];
  char *end;
  for (uint8_t i = 0; i < NUMBERS; i++) {
    if (*text < '0' || *text > '9') return false;
    numbers[i] = strtol(text, &end, 10);
    if (*end != ',' || numbers[i] < LOW_LIMIT[i] || numbers[i] > HIGH_LIMIT[i]) return false;
    text = end + 1;
  }
  CRGB parsed[MAX_COLORS];
  uint8_t count = 0;
  while (true) {
    if (count == MAX_COLORS) return false;
    for (uint8_t i = 0; i < 6; i++) {
      const char c = text[i];
      if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))) return false;
    }
    parsed[count++] = CRGB(static_cast<uint32_t>(strtol(text, &end, 16)));
    if (end != text + 6) return false;
    if (*end == 0) break;
    if (*end != ',') return false;
    text = end + 1;
  }
  pattern = static_cast<Pattern>(numbers[0]);
  reverse = numbers[1];
  smooth = numbers[2];
  size = numbers[3];
  amount = numbers[4];
  level = numbers[5];
  period = numbers[6];
  colorCount = count;
  for (uint8_t i = 0; i < count; i++) colors[i] = parsed[i];
  return true;
}

void LayerSpec::print(char *out, size_t capacity) const {
  int used = snprintf(out, capacity, "%u,%u,%u,%u,%u,%u,%u", static_cast<unsigned>(pattern), reverse, smooth, size,
                      amount, level, period);
  for (uint8_t i = 0; i < colorCount; i++) {
    used += snprintf(out + used, capacity - used, ",%02x%02x%02x", colors[i].r, colors[i].g, colors[i].b);
  }
}

void Recipe::render(CRGB *out, uint16_t leds, const Geometry &tree, uint32_t ms) const {
  fill_solid(out, leds, CRGB::Black);
  for (uint8_t i = 0; i < layerCount; i++) LayerPainter(layers[i], out, leds, tree, ms).paint();
}
