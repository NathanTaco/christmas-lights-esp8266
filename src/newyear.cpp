#include "newyear.h"

#include <math.h>

#include "recipe.h"

namespace {

// Digits of 3 x 5 large dots: a turn of the garland is too coarse for more.
constexpr uint16_t DIGITS[10] = {0b111101101101111, 0b010110010010111, 0b111001111100111, 0b111001111001111,
                                 0b101101111001001, 0b111100111001111, 0b111100111101111, 0b111001001001001,
                                 0b111101111101111, 0b111101111001111};
constexpr uint8_t ROWS = 5;
constexpr int16_t DIGIT_TOP = 105;  // in height units, low enough for the tree to be wide
constexpr int16_t DIGIT_HEIGHT = 140;

const CRGB GOLD(255, 150, 30);
const CRGB NIGHT(0, 4, 24);

bool dot(uint8_t digit, uint8_t row, uint8_t column) { return DIGITS[digit] >> (14 - row * 3 - column) & 1; }

bool isInNumber(uint8_t number, int16_t across, uint8_t row, int16_t dotWidth) {
  if (number < 10) {
    const int16_t column = floorf(static_cast<float>(across) / dotWidth + 1.5f);
    return column >= 0 && column < 3 && dot(number, row, column);
  }
  // "10": a plain bar, a gap and a zero.
  const int16_t column = floorf(static_cast<float>(across) / dotWidth + 2.5f);
  return column == 0 || (column >= 2 && column < 5 && dot(0, row, column - 2));
}

void drawNumber(CRGB *out, uint16_t leds, const Geometry &tree, uint8_t number, uint8_t brightness) {
  const int16_t dotWidth = number < 10 ? 26 : 18;
  CRGB color = number <= 3 ? CRGB(255, 30, 10) : GOLD;
  color.nscale8(brightness);
  for (uint16_t i = 0; i < leds; i++) {
    const int16_t down = tree.height[i] - DIGIT_TOP;
    if (down < 0 || down >= DIGIT_HEIGHT) continue;
    const int8_t side = tree.angle[i];
    if (abs(side) > 60) continue;  // the back of the tree
    const int16_t across = sin16(side * 256) / 32768.0f * tree.height[i] * 0.39f;
    if (isInNumber(number, across, down * ROWS / DIGIT_HEIGHT, dotWidth)) out[i] = color;
  }
}

const Recipe &fireworks() {
  static Recipe recipe;
  if (recipe.layerCount == 0) {
    recipe.layers[recipe.layerCount++].parse("2,0,50,70,9,100,16,ff3b2f,ffd23f,37d67a,4aa8ff,ff6bd6");
    recipe.layers[recipe.layerCount++].parse("3,0,50,40,14,70,12,ffffff,ffd27a");
  }
  return recipe;
}

}  // namespace

namespace newyear {

void render(CRGB *out, uint16_t leds, const Geometry &tree, int32_t msLeft) {
  if (msLeft <= 0) {
    fireworks().render(out, leds, tree, 100000 - msLeft);
    return;
  }
  const uint8_t second = (msLeft + 999) / 1000;  // 60..1
  const uint8_t beat = 255 - (999 - (msLeft - 1) % 1000) * 180 / 1000;  // bright on the second, then softer

  if (second <= 10 && tree.frontKnown) {
    fill_solid(out, leds, NIGHT);
    drawNumber(out, leds, tree, second, beat);
    return;
  }
  // Gold rises from the foot and reaches the top when the numbers begin, or at
  // midnight when nobody knows where to show them.
  const int32_t goal = tree.frontKnown ? 10000 : 0;
  const int32_t rest = max<int32_t>(msLeft - goal, 0) * 255 / (STARTS_MS - goal);
  for (uint16_t i = 0; i < leds; i++) {
    const int16_t above = rest - tree.height[i];
    CRGB gold = GOLD;
    gold.nscale8(second <= 10 ? beat : 110 + inoise8(i * 900, msLeft / 3) / 2);
    out[i] = above > 12 ? NIGHT : above > 0 ? blend(gold, NIGHT, above * 21) : gold;
  }
}

}  // namespace newyear
