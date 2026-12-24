#pragma once

#include "geometry.h"

// An effect made in the browser: up to three layers, the brightest one wins on
// every light. A rainbow is the exception: it recolours what the others have drawn.

enum class Pattern : uint8_t { Snow, Icicles, Fireworks, Twinkle, Rings, Carousel, Candy, Wire, Fill, Turns, Curtain, Flag, Rainbow, Strobe, Count };

// Only a strobe has these, and it reads some numbers of the layer its own way: size is
// the length of a flash in percent of the time between two of them, smooth how long it
// dies away, amount the number of parts or the share of the lights in steps of 2.5 %,
// period the pause between two series, reverse the way the parts take turns.
struct Strobe {
  enum class Place : uint8_t { Tree, Lights, Levels, Sides, Wire, Spots, Count };
  enum class Order : uint8_t { Together, InTurn, EveryOther, Random, OwnRhythm, Count };
  enum class Paint : uint8_t { Flash, Series, Part, Random, Count };  // what takes the next colour
  // Light up in its own colours; let the layers before it show only in the flash; make
  // them go dark in the flash. As the first layer it does both of these to its own colours.
  enum class Action : uint8_t { Light, Reveal, Darken, Count };

  uint8_t rate = 3;     // 1..25 flashes a second
  uint8_t flashes = 0;  // 1..20 in a series, 0 = no pauses
  Place place = Place::Tree;
  Order order = Order::Together;
  uint8_t bySeries = 0;  // the next part has its turn with every series, not with every flash
  Paint paint = Paint::Flash;
  Action action = Action::Light;
  uint8_t chaos = 0;  // percent: an uneven rhythm
  uint8_t rise = 0;   // percent: a series starts slower than it ends, at 100 four times
  uint8_t glow = 0;   // percent of light left between the flashes
};

struct LayerSpec {
  static constexpr uint8_t MAX_COLORS = 6;
  static constexpr uint8_t TEXT_BYTES = 100;  // the longest text form

  Pattern pattern = Pattern::Snow;
  uint8_t reverse = 0;    // up instead of down, anticlockwise instead of clockwise
  uint8_t smooth = 50;    // percent: 0 = colours change at once, 100 = always blending
  uint8_t size = 50;      // percent: flake, tail, burst or stripe size
  uint8_t amount = 10;    // 1..40: flakes, icicles, bursts, stripes
  uint8_t level = 100;    // percent of brightness
  uint16_t period = 50;   // tenths of a second for one pass
  uint8_t colorCount = 1;
  CRGB colors[MAX_COLORS];
  Strobe strobe;

  // Pattern::Turns reads some of them its own way: size and smooth are tenths of
  // a second to light up and to go out, period is the time in between, amount is
  // the share of the lights in steps of 5 %, reverse = the next share starts
  // while this one goes out instead of after it.

  // Pattern::Flag: the colours are its stripes from the top down, size is the height
  // of the waves, amount their number around the tree, smooth the softness of the borders.

  // Pattern::Rainbow moves the colours of the layers before it along the rainbow: size is
  // how far, 100 = all the way round, period the time of one wave, amount the number of
  // waves on the tree, smooth how much of the white gets a colour too. Its own colours
  // and level count only when it comes first and there is nothing to recolour.

  // Text form: "pattern,reverse,smooth,size,amount,level,period,RRGGBB[,RRGGBB...]". After
  // the colours of a strobe there may be ";" and the numbers of Strobe in their order;
  // the ones left out keep their usual values.
  bool parse(const char *text);
  void print(char *out, size_t size) const;
};

// What a strobe has to know about the frames, in milliseconds of the animation clock.
struct Pace {
  uint16_t last = 16;           // since the previous frame
  uint16_t usualSixteenths = 256;  // between two frames as a rule, in 1/16 ms
  uint16_t shortest = 40;       // from one flash to the next: there must be a dark frame between them
};

struct Recipe {
  static constexpr uint8_t MAX_LAYERS = 3;
  static constexpr uint8_t NAME_BYTES = 49;  // 24 Cyrillic letters

  char name[NAME_BYTES] = "";
  uint8_t layerCount = 0;  // 0 = empty slot
  LayerSpec layers[MAX_LAYERS];

  void render(CRGB *out, uint16_t leds, const Geometry &tree, uint32_t ms, const Pace &pace = Pace()) const;
};
