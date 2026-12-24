#pragma once

#include "geometry.h"

// An effect made in the browser: up to three layers, the brightest one wins on
// every light. A rainbow is the exception: it recolours what the others have drawn.

enum class Pattern : uint8_t { Snow, Icicles, Fireworks, Twinkle, Rings, Carousel, Candy, Wire, Fill, Turns, Curtain, Flag, Rainbow, Count };

struct LayerSpec {
  static constexpr uint8_t MAX_COLORS = 6;

  Pattern pattern = Pattern::Snow;
  uint8_t reverse = 0;    // up instead of down, anticlockwise instead of clockwise
  uint8_t smooth = 50;    // percent: 0 = colours change at once, 100 = always blending
  uint8_t size = 50;      // percent: flake, tail, burst or stripe size
  uint8_t amount = 10;    // 1..40: flakes, icicles, bursts, stripes
  uint8_t level = 100;    // percent of brightness
  uint16_t period = 50;   // tenths of a second for one pass
  uint8_t colorCount = 1;
  CRGB colors[MAX_COLORS];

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

  // Text form: "pattern,reverse,smooth,size,amount,level,period,RRGGBB[,RRGGBB...]".
  bool parse(const char *text);
  void print(char *out, size_t size) const;
};

struct Recipe {
  static constexpr uint8_t MAX_LAYERS = 3;
  static constexpr uint8_t NAME_BYTES = 49;  // 24 Cyrillic letters

  char name[NAME_BYTES] = "";
  uint8_t layerCount = 0;  // 0 = empty slot
  LayerSpec layers[MAX_LAYERS];

  void render(CRGB *out, uint16_t leds, const Geometry &tree, uint32_t ms) const;
};
