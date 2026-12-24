#pragma once

#include "recipe.h"

// Ready-made recipes that live in the firmware: the same set of flag effects for
// every country, and the strobes. In the browser they open in the builder as a copy.
namespace presets {

constexpr uint8_t FIRST_ID = 42;
constexpr uint8_t PER_COUNTRY = 14;
constexpr uint8_t COUNTRIES = 2;
constexpr uint8_t END_ID = FIRST_ID + PER_COUNTRY * COUNTRIES;

constexpr uint8_t STROBE_FIRST_ID = 140;  // beyond the effects made in the browser
constexpr uint8_t STROBES = 12;

inline bool isStrobe(uint8_t id) { return id >= STROBE_FIRST_ID && id < STROBE_FIRST_ID + STROBES; }
inline bool isPreset(uint8_t id) { return (id >= FIRST_ID && id < END_ID) || isStrobe(id); }

// The recipe is unpacked on demand. Two effects run at once during a change, and
// the browser may ask for a third, so the last three stay unpacked.
const Recipe &get(uint8_t id);

}  // namespace presets
