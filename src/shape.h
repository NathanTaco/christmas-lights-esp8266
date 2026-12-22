#pragma once

#include "config.h"

// A light that faces the people looking at the tree. Lights are counted from the
// top; turns are counted down from the first mark.
struct Mark {
  uint16_t led;
  uint8_t turn;
};

// How the garland hangs on this very tree: what the setup in the browser finds out.
struct Shape {
  static constexpr uint8_t MAX_MARKS = 16;
  static constexpr uint8_t ALL_ROUND = 128;  // half a turn, in 1/256 of a turn

  uint16_t leds = MAX_LEDS;  // on the tree, without the hidden ends
  uint8_t turns = 15;        // counted by hand; with two marks or more it follows from them
  uint8_t markCount = 0;     // 0 = nobody knows where the front is
  Mark marks[MAX_MARKS] = {};
  bool mirrored = false;             // going down, the wire runs to the left at the front
  uint8_t left = ALL_ROUND;          // how far the visible part reaches from the front,
  uint8_t right = ALL_ROUND;         // as the viewers see it

  bool isValid() const;

  // Text form of the marks: "led:turn,led:turn,...", empty for none.
  bool parseMarks(const char *text);
  void printMarks(char *out, size_t size) const;
};
