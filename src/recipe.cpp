#include "recipe.h"

#include <stdio.h>
#include <stdlib.h>

#include <utility>

#include "scatter.h"

namespace {

// Everything here is computed from the clock alone, with no state between frames.
struct Flight {
  uint32_t number;  // how many flights came before
  uint16_t part;    // 0..4095: how much of this one has passed
};

// Endless flights of roughly the given length; each item keeps its own rhythm.
Flight flightOf(uint16_t item, uint32_t ms, uint32_t period) {
  const uint32_t length = period * (192 + scatter(item, 0, 1) % 128) / 256;
  const uint32_t at = ms + scatter(item, 0, 2) % length;
  return {at / length, static_cast<uint16_t>(at % length * 4096 / length)};
}

class LayerPainter {
 public:
  LayerPainter(const LayerSpec &spec, bool isFirst, CRGB *out, uint16_t leds, const Geometry &tree, uint32_t ms, const Pace &pace)
      : spec(spec), isFirst(isFirst), out(out), leds(leds), tree(tree), ms(ms), pace(pace), period(max<uint32_t>(spec.period, 1) * 100),
        level(dim8_video(spec.level * 255 / 100)) {}

  void paint() {
    switch (spec.pattern) {
      case Pattern::Snow: snow(); break;
      case Pattern::Icicles: icicles(); break;
      case Pattern::Fireworks: fireworks(); break;
      case Pattern::Twinkle: twinkle(); break;
      case Pattern::Turns: turns(); break;
      case Pattern::Flag: flag(); break;
      case Pattern::Rainbow: rainbow(); break;
      case Pattern::Strobe: strobe(); break;
      default: stripes(); break;
    }
  }

 private:
  const LayerSpec &spec;
  const bool isFirst;
  CRGB *out;
  const uint16_t leds;
  const Geometry &tree;
  const uint32_t ms;
  const Pace &pace;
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
      const uint8_t from = max(scatter(k, f.number, 3) & 255, scatter(k, f.number, 4) & 255) * 200 / 255;
      int16_t height = from + static_cast<int32_t>(f.part) * (255 + radius) / 4096;
      if (height > 255 + radius) continue;
      const uint8_t sway = (sin8(f.part / 12 + scatter(k, 0, 5)) - 128) / 10;
      const uint8_t fadeIn = min(255, f.part / 2);
      if (spec.reverse) height = 255 - height;
      blob(tree.visibleAngle(scatter(k, f.number, 6)) + sway, height, radius, anyColor(scatter(k, f.number, 7)), fadeIn);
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
      tops[c] = (scatter(c, f.number, 3) & 255) * 80 / 255;
      heads[c] = tops[c] + static_cast<int32_t>(f.part) * (255 + tail - tops[c]) / 4096;
      colors[c] = anyColor(scatter(c, f.number, 4));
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
      const uint8_t angle = tree.visibleAngle(scatter(k, f.number, 3));
      const int16_t centre = 45 + (scatter(k, f.number, 4) & 255) * 175 / 255;
      const CRGB color = anyColor(scatter(k, f.number, 5));
      const uint8_t opening = ease8InOutQuad(min(255, f.part / 10));
      const int16_t radius = (25 + spec.size * 3 / 2) * opening / 255;
      const uint8_t fade = f.part < 1200 ? 255 : 255 - (f.part - 1200) * 255 / 2896;
      for (uint16_t i = 0; i < leds; i++) {
        const uint16_t distance = sqrt16(min<uint32_t>(tree.distance2(i, angle, centre), 65535));
        const int16_t off = abs(static_cast<int16_t>(distance) - radius);
        if (off < thickness) {
          light(i, color, scale8(255 - off * 255 / thickness, fade));
        } else if (distance < radius && (scatter(i, ms / 70, k) & 7) == 0) {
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
      if ((scatter(i, f.number, 3) & 255) > share || f.part >= shine) continue;
      const uint8_t wave = f.part * 255 / shine;
      light(i, anyColor(scatter(i, f.number, 4)), dim8_video(quadwave8(wave)));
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
    for (uint8_t i = DECK - 1; i > 0; i--) std::swap(order[i], order[scatter(start + i, number, 8) % (i + 1)]);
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

  // Blue and yellow light add up to white, which would draw a pale line between
  // the stripes. A little shade in the middle keeps the border clean.
  static CRGB mixColors(const CRGB &color, const CRGB &other, uint8_t mixed) {
    if (color == other) return color;
    CRGB result = blend(color, other, mixed);
    return result.nscale8(255 - mixed * 5 / 4);
  }

  // Stripes across the tree that a wind makes wave. The borders swing up and down,
  // and the folds catch the light on one side: that is what reads as cloth.
  void flag() {
    const uint8_t waves = min<uint8_t>(spec.amount, 8);
    uint8_t shift = (ms % period) * 256 / period;
    if (spec.reverse) shift = -shift;
    const int16_t soft = max(tree.turnHeight() / 3, 4 + spec.smooth * 45 / 100);  // half of the blurred border
    const uint8_t depth = min(205, 75 + spec.size * 15 / 10);
    for (uint16_t i = 0; i < leds; i++) {
      // Whole waves only, or there would be a seam behind the tree. The smaller
      // wave runs at twice the pace and keeps the big one from looking mechanical.
      const uint8_t big = tree.angle[i] * waves - shift;
      const uint8_t small = tree.angle[i] * waves * 2 - shift * 2 + tree.height[i] / 2;
      const int16_t swing = ((sin8(big) - 128) * 3 + (sin8(small) - 128)) / 4 * spec.size / 100 / 2;
      // A cone has little room at the top. Half-way between equal heights and equal
      // areas the stripes look the same width.
      const int16_t height = (tree.height[i] + tree.height[i] * tree.height[i] / 255) / 2;
      const int16_t at = constrain(height + swing, 0, 255);

      const uint8_t stripe = at * spec.colorCount / 256;
      const int16_t top = stripe * 256 / spec.colorCount;
      const int16_t bottom = (stripe + 1) * 256 / spec.colorCount;
      CRGB color = spec.colors[stripe];
      uint8_t mixed = 0;  // 128 right on the border
      if (stripe > 0 && at - top < soft) {
        mixed = 128 - (at - top) * 127 / soft;
        color = mixColors(color, spec.colors[stripe - 1], mixed);
      } else if (stripe + 1 < spec.colorCount && bottom - at <= soft) {
        mixed = 128 - (bottom - at) * 127 / soft;
        color = mixColors(color, spec.colors[stripe + 1], mixed);
      }
      light(i, color, 255 - scale8(cos8(big), depth));
    }
  }

  static constexpr int16_t SECTOR = 256;  // from red to yellow, from yellow to green and so on
  static constexpr int16_t CIRCLE = 6 * SECTOR;

  // The same brightness and paleness in another colour. No shift gives back exactly
  // what was there; FastLED's own way to hues and back does not.
  static CRGB shifted(const CRGB &color, int16_t shift, uint8_t keepWhite) {
    const uint8_t high = max(color.r, max(color.g, color.b));
    const uint8_t low = min(color.r, min(color.g, color.b));
    const int16_t range = high - low;
    int16_t hue = 0;
    if (range == 0) {
      hue = 0;  // white has no hue of its own: it starts from red
    } else if (high == color.r) {
      hue = (color.g - color.b) * SECTOR / range;
    } else if (high == color.g) {
      hue = 2 * SECTOR + (color.b - color.r) * SECTOR / range;
    } else {
      hue = 4 * SECTOR + (color.r - color.g) * SECTOR / range;
    }
    hue = (hue + shift + 2 * CIRCLE) % CIRCLE;

    const uint8_t base = scale8(low, keepWhite);
    const int16_t part = hue % SECTOR;
    const uint8_t rising = base + (high - base) * part / SECTOR;
    const uint8_t falling = high - (high - base) * part / SECTOR;
    switch (hue / SECTOR) {
      case 0: return CRGB(high, rising, base);
      case 1: return CRGB(falling, high, base);
      case 2: return CRGB(base, high, rising);
      case 3: return CRGB(base, falling, high);
      case 4: return CRGB(rising, base, high);
      default: return CRGB(high, base, falling);
    }
  }

  // Waves of colour run over the tree. A full shift goes round the circle and never turns
  // back; a smaller one swings to both sides of the colour that is there.
  void rainbow() {
    const uint8_t waves = min<uint8_t>(spec.amount, 8);
    uint16_t moved = (ms % period) * 65536 / period;
    if (spec.reverse) moved = -moved;
    const uint8_t keepWhite = 255 - spec.smooth * 255 / 100;
    for (uint16_t i = 0; i < leds; i++) {
      if (isFirst) light(i, ownColor(tree.height[i]));
      if (!out[i]) continue;
      const uint16_t at = tree.height[i] * 257 * waves - moved;
      const int16_t shift = spec.size >= 100 ? (static_cast<uint32_t>(at) * CIRCLE) >> 16
                                             : static_cast<int32_t>(sin16(at)) * spec.size / 100 * (CIRCLE / 2) / 32768;
      out[i] = shifted(out[i], shift, keepWhite);
    }
  }

  // Its colours from the top down, one melting into the next.
  CRGB ownColor(uint8_t height) const {
    const uint16_t at = height * (spec.colorCount - 1);
    const uint8_t index = at / 255;
    return index + 1 < spec.colorCount ? blend(spec.colors[index], spec.colors[index + 1], at % 255) : spec.colors[index];
  }

  // One beat of a strobe. Counted from the start of the clock, so that every flash can
  // have a colour, a place and a chance of its own.
  struct Flash {
    uint32_t number;
    uint32_t series;
    uint8_t light;  // 255 = the flash, less = it dies away, 0 = dark
  };

  // The rhythm of the whole strobe, or of one part when each has its own.
  Flash flashOf(uint16_t item) const {
    const Strobe &s = spec.strobe;
    const uint8_t flashes = max<uint8_t>(s.flashes, 1);
    uint32_t gap = 1000 / s.rate;
    if (s.order == Strobe::Order::OwnRhythm) gap = gap * (192 + scatter(item, 0, 30) % 128) / 256;
    gap = max<uint32_t>(gap, pace.shortest);
    // Every flash of a rising series is this much closer to the next one than the one before.
    const uint32_t closer = flashes > 1 ? gap * 3 * s.rise / 100 / (flashes - 1) : 0;
    const uint32_t pause = s.flashes ? period : 0;
    const uint32_t cycle = gap * flashes + closer * (flashes * (flashes - 1) / 2) + pause;

    uint32_t at = ms;
    if (s.order == Strobe::Order::OwnRhythm) at += scatter(item, 0, 31) * 7UL % cycle;
    Flash flash = {0, at / cycle, 0};
    flash.number = flash.series * flashes;
    at %= cycle;
    const uint32_t late = scatter(item, flash.series, 32) % (pause * s.chaos / 100 + 1);
    if (at < late) return flash;
    at -= late;

    uint32_t wait = gap + closer * (flashes - 1);
    for (uint8_t i = 1; i < flashes && at >= wait; i++) {
      at -= wait;
      wait -= closer;
      flash.number++;
    }

    const uint32_t length = gap * spec.size / 100;
    if (s.chaos) {
      if ((scatter(item, flash.number, 33) & 255) < s.chaos) return flash;  // up to two of five are left out
      const int32_t room = wait - max<uint32_t>(pace.shortest, length + pace.shortest / 2);
      const uint32_t shift = room > 0 ? scatter(item, flash.number, 34) % (room * s.chaos / 100 + 1) : 0;
      if (at < shift) return flash;
      at -= shift;
      wait -= shift;
    }
    flash.light = lightAfter(at, wait, length, gap);
    return flash;
  }

  // Counts in frames, not in time: a flash falls between two frames at random, and by the
  // clock short ones would be seen now once, now twice, that is now dim, now bright.
  uint8_t lightAfter(uint32_t age, uint32_t wait, uint32_t length, uint32_t gap) const {
    if (age < pace.last) return 255;  // however short it is, one frame shows it
    if (age + pace.last * 5 / 4 >= wait) return 0;  // and one is dark before the next
    const uint32_t frame = max<uint16_t>(pace.usualSixteenths, 1);
    const uint32_t fit = max<uint32_t>(gap * 16 / frame, 2) - 1;
    const uint32_t lit = constrain((length * 16 + frame / 2) / frame, 1, fit);
    const uint32_t passed = max<uint32_t>(age * 16 / frame, 1);
    if (passed < lit) return 255;
    const uint32_t tail = (fit - lit) * spec.smooth / 100;
    if (passed >= lit + tail) return 0;
    return dim8_video(255 - (passed - lit + 1) * 255 / (tail + 1));
  }

  // Which lights flash. Parts are told apart by their number, lights and spots are
  // drawn by lot every time.
  void strobe() {
    const Strobe &s = spec.strobe;
    const bool own = s.order == Strobe::Order::OwnRhythm;
    if (s.place == Strobe::Place::Spots) return spots();
    const uint8_t parts = s.place == Strobe::Place::Tree ? 1 : min<uint8_t>(spec.amount, MAX_PARTS);
    const uint8_t share = min(255, spec.amount * 255 / 40);
    Flash flashes[MAX_PARTS];
    if (s.place != Strobe::Place::Lights) {
      for (uint8_t part = 0; part < parts; part++) flashes[part] = own || part == 0 ? flashOf(part) : flashes[0];
      if (!own) takeTurns(flashes, parts);
    }
    const Flash together = flashOf(0);
    for (uint16_t i = 0; i < leds; i++) {
      if (s.place == Strobe::Place::Lights) {
        Flash flash = own ? flashOf(i) : together;
        if ((scatter(i, turnOf(flash), 35) & 255) > share) flash.light = 0;
        flashLight(i, flash, i);
        continue;
      }
      uint8_t part = 0;
      if (s.place == Strobe::Place::Levels) part = tree.height[i] * parts / 256;
      if (s.place == Strobe::Place::Sides) part = tree.angle[i] * parts / 256;
      if (s.place == Strobe::Place::Wire) part = static_cast<uint32_t>(i) * parts / leds;
      flashLight(i, flashes[part], part);
    }
  }

  static constexpr uint8_t MAX_PARTS = 20;

  // Counts the changes of place: with every flash or with every series.
  uint32_t turnOf(const Flash &flash) const { return spec.strobe.bySeries ? flash.series : flash.number; }

  void takeTurns(Flash *flashes, uint8_t parts) const {
    const uint32_t turn = turnOf(flashes[0]);
    uint8_t chosen = turn % parts;
    if (spec.reverse) chosen = parts - 1 - chosen;
    if (spec.strobe.order == Strobe::Order::Random) {
      // Not the same one twice in a row, or it would look like a missed turn.
      chosen = scatter(turn, 0, 36) % parts;
      if (turn && chosen == scatter(turn - 1, 0, 36) % parts) chosen = (chosen + 1) % parts;
    }
    for (uint8_t part = 0; part < parts; part++) {
      switch (spec.strobe.order) {
        case Strobe::Order::InTurn:
        case Strobe::Order::Random:
          if (part != chosen) flashes[part].light = 0;
          break;
        case Strobe::Order::EveryOther:
          if ((part + turn) & 1) flashes[part].light = 0;
          break;
        default: break;
      }
    }
  }

  // Round flashes at random places, like cameras in a crowd.
  void spots() {
    const bool own = spec.strobe.order == Strobe::Order::OwnRhythm;
    const uint8_t count = min<uint8_t>(spec.amount, MAX_PARTS);
    const uint8_t radius = min(80, tree.turnHeight() * 3 / 2 + 12);
    uint8_t angles[MAX_PARTS], heights[MAX_PARTS];
    Flash flashes[MAX_PARTS];
    for (uint8_t k = 0; k < count; k++) {
      flashes[k] = own || k == 0 ? flashOf(k) : flashes[0];
      angles[k] = tree.visibleAngle(scatter(k, turnOf(flashes[k]), 37));
      // The cone is wider below, so more of them flash there.
      heights[k] = max(scatter(k, turnOf(flashes[k]), 38) & 255, scatter(k, turnOf(flashes[k]), 39) & 255);
    }
    for (uint16_t i = 0; i < leds; i++) {
      Flash flash = flashes[0];
      uint8_t nearest = 0;
      flash.light = 0;
      for (uint8_t k = 0; k < count; k++) {
        if (flashes[k].light <= flash.light || abs(tree.height[i] - heights[k]) >= radius) continue;
        const uint32_t distance2 = tree.distance2(i, angles[k], heights[k]);
        const uint32_t radius2 = static_cast<uint32_t>(radius) * radius;
        if (distance2 >= radius2) continue;
        const uint8_t light = scale8(flashes[k].light, 255 - distance2 * 200 / radius2);
        if (light <= flash.light) continue;
        flash = flashes[k];
        flash.light = light;
        nearest = k;
      }
      flashLight(i, flash, nearest);
    }
  }

  CRGB colorOf(const Flash &flash, uint16_t part) const {
    switch (spec.strobe.paint) {
      case Strobe::Paint::Series: return anyColor(flash.series % spec.colorCount);
      case Strobe::Paint::Part: return anyColor(part);
      case Strobe::Paint::Random: return anyColor(scatter(part, flash.number, 40));
      default: return anyColor(flash.number % spec.colorCount);
    }
  }

  void flashLight(uint16_t led, const Flash &flash, uint16_t part) {
    const uint8_t rest = dim8_video(spec.strobe.glow * 255 / 100);
    const uint8_t bright = max(flash.light, rest);
    if (spec.strobe.action == Strobe::Action::Darken) {
      const uint8_t left = 255 - scale8(flash.light, 255 - rest);
      if (isFirst) light(led, colorOf(flash, part), left);
      else out[led].nscale8(255 - scale8(255 - left, level));
    } else if (spec.strobe.action == Strobe::Action::Reveal && !isFirst) {
      out[led].nscale8(scale8(bright, level));
    } else if (bright) {
      light(led, colorOf(flash, part), bright);
    }
  }

  // Rings, sectors, diagonals, curtains, wire and fill are the same stripes along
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
        // Both ways from the front; the two halves meet behind the tree.
        case Pattern::Curtain: place = min(abs(static_cast<int8_t>(tree.angle[i])), 127) * 516; break;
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

// In the order of the fields of Strobe, which are all single bytes.
constexpr uint8_t STROBE_NUMBERS = sizeof(Strobe);
constexpr uint8_t STROBE_LOW[STROBE_NUMBERS] = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0};
constexpr uint8_t STROBE_HIGH[STROBE_NUMBERS] = {
    25, 20, static_cast<uint8_t>(Strobe::Place::Count) - 1, static_cast<uint8_t>(Strobe::Order::Count) - 1, 1,
    static_cast<uint8_t>(Strobe::Paint::Count) - 1, static_cast<uint8_t>(Strobe::Action::Count) - 1, 100, 100, 100};
static_assert(STROBE_NUMBERS == 10, "a new number needs its limits here");

bool readStrobe(const char *text, Strobe &strobe) {
  uint8_t *fields = reinterpret_cast<uint8_t *>(&strobe);
  for (uint8_t i = 0; i < STROBE_NUMBERS; i++) {
    char *end;
    if (*text < '0' || *text > '9') return false;
    const long number = strtol(text, &end, 10);
    if (number < STROBE_LOW[i] || number > STROBE_HIGH[i]) return false;
    fields[i] = number;
    if (*end == 0) return true;
    if (*end != ',') return false;
    text = end + 1;
  }
  return false;
}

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
    if (*end != ',') break;
    text = end + 1;
  }
  Strobe flashing;
  if (*end && (*end != ';' || numbers[0] != static_cast<long>(Pattern::Strobe) || !readStrobe(end + 1, flashing))) return false;
  strobe = flashing;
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
  if (pattern != Pattern::Strobe) return;
  const uint8_t *fields = reinterpret_cast<const uint8_t *>(&strobe);
  for (uint8_t i = 0; i < STROBE_NUMBERS; i++) used += snprintf(out + used, capacity - used, i ? ",%u" : ";%u", fields[i]);
}

void Recipe::render(CRGB *out, uint16_t leds, const Geometry &tree, uint32_t ms, const Pace &pace) const {
  fill_solid(out, leds, CRGB::Black);
  for (uint8_t i = 0; i < layerCount; i++) LayerPainter(layers[i], i == 0, out, leds, tree, ms, pace).paint();
}
