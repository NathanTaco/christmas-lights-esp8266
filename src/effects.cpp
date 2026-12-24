#include "effects.h"

#include "music.h"
#include "palettes.h"
#include "presets.h"
#include "recipes.h"
#include "scatter.h"

namespace {

// ---- Animation clock -------------------------------------------------------

constexpr uint8_t TICK_MS = 10;             // every effect period is a multiple of this
constexpr uint32_t MAX_CATCH_UP_MS = 100;   // do not fast-forward after a long pause
constexpr uint32_t RENDER_BUDGET_US = 12000;

uint32_t animationMs = 0;  // runs at speedPercent of real time
uint16_t speedPercent = 100;
uint32_t tickDebt = 0;  // hundredths of an animation millisecond not played yet
uint32_t lastRenderAt = 0;

// The same clock without rounding to TICK_MS, in hundredths of a millisecond.
uint32_t exactTime() { return animationMs * 100 + tickDebt; }

// And in whole milliseconds, for effects made of layers.
uint32_t layerTime() { return animationMs + tickDebt / 100; }

// A strobe counts in frames, see recipe.cpp. How long one takes is measured: it depends on
// the board, on the number of lights and on how much there is to draw.
constexpr uint32_t SHORTEST_FLASH_MS = 40;  // no more than 25 flashes a second, whatever the speed
uint32_t usualFrame = 17 * 256;             // real time, in 1/256 ms
uint32_t settledFrame = 17 * 256;           // the same, but it only moves when the change is a real one
Pace pace;

void measureFrame(uint32_t passed, uint32_t animated) {
  if (passed == 0) return;
  // One long frame, as after a web request, says little about the others.
  usualFrame += static_cast<int32_t>(min(passed * 256, usualFrame * 3 / 2) - usualFrame) / 32;
  if (usualFrame > settledFrame + 384 || usualFrame + 384 < settledFrame) settledFrame = usualFrame;
  pace.last = animated;
  pace.usualSixteenths = max<uint32_t>(usualFrame * speedPercent / 1600, 1);
  pace.shortest = max(SHORTEST_FLASH_MS * 256, settledFrame * 9 / 4) * speedPercent / 25600;
}

// ---- Layers ----------------------------------------------------------------

// One running effect: its pixels plus its parameters. A wipe shows two of them
// at once, so nothing an effect changes may live outside its layer.
struct Layer {
  CRGB px[MAX_LEDS];
  uint8_t id;
  uint8_t period;  // milliseconds of animation time between two steps
  uint8_t waited;

  // Parameters keep their names from the original sketch.
  uint8_t allfreq;     // wave frequency
  uint8_t bgclr;       // background hue
  uint8_t bgbri;       // background brightness
  uint8_t startindex;  // first palette colour
  uint8_t thisbeat;
  uint8_t thiscutoff, thatcutoff;  // the wave is dark below this level
  uint8_t thisdiff;                // palette step
  uint8_t thisfade;
  uint8_t thishue, thathue;
  uint8_t thisindex;
  uint8_t thisinc;
  uint8_t thisrot, thatrot;  // how fast the hues rotate
  uint8_t thisphase, thatphase;
  int8_t thisspeed, thatspeed;
  int8_t thisdir;
  int8_t down;  // the value of thisdir that moves the picture down, 0 = it does not travel
  uint8_t numdots;
  uint8_t mul1, wave1, wave2, wave3;
  uint16_t dist;                     // noise8
  uint8_t octaves, hue_octaves;      // noise16
  int16_t xscale;                    // 16 bits on purpose: large values must go negative as on AVR
  int16_t hue_scale;
  uint32_t x, hxy, hue_time;
  uint8_t x_speed, hue_speed, hxyinc;
  uint16_t circleX, circleY;         // serendipitous circles
  uint32_t circleStartedAt;
  uint16_t pseudotime, hue16;        // colour waves
  uint32_t lastStepAt;
  uint32_t rainbowHue, rainbowDrawnAt;  // marching rainbows, see rainbow_march()
};

Layer layers[2];
Layer *current = &layers[0];
Layer *incoming = &layers[1];
uint16_t leds = MAX_LEDS;
Geometry tree;

// The original was drawn for 50 LEDs. Effects made of single lights put this
// many times more of them on a longer strip, so that it does not look empty.
uint8_t density() { return max(1, leds / 50); }

bool wiping = false;
uint32_t wipeStartedAt = 0;
uint16_t wipeMs = 0;
Wipe wipeStyle = Wipe::Down;

Motion motion = Motion::Down;
uint8_t backLevel = 255;
bool wallLit = false;
CRGB wallColor;
Sparkles sparkles;

CRGBPalette16 currentPalette;
CRGBPalette16 targetPalette;
uint8_t paletteNumber = 0;

// The palettes live in flash, which FastLED reads as if it were ordinary memory.
CRGBPalette16 palette(uint8_t number) {
  alignas(4) uint8_t copy[MAX_PALETTE_BYTES];
  memcpy_P(copy, gGradientPalettes[number], sizeof(copy));
  return CRGBPalette16(static_cast<TProgmemRGBGradientPalettePtr>(copy));
}

uint32_t paletteBlendedAt = 0;
uint32_t paletteChangedAt = 0;
uint32_t directionChangedAt = 0;

// ---- Effects ---------------------------------------------------------------

uint8_t above(uint8_t value, uint8_t cutoff) { return value > cutoff ? value - cutoff : 0; }

CRGB paletteColor(uint8_t index, uint8_t brightness = 255) {
  return ColorFromPalette(currentPalette, index, brightness, LINEARBLEND);
}

void blendwave(Layer &l) {
  const uint8_t speed = beatsin8(6, 0, 255);
  const CRGB clr1 = blend(CHSV(beatsin8(3, 0, 255), 255, 255), CHSV(beatsin8(4, 0, 255), 255, 255), speed);
  const CRGB clr2 = blend(CHSV(beatsin8(4, 0, 255), 255, 255), CHSV(beatsin8(3, 0, 255), 255, 255), speed);
  const uint16_t loc1 = beatsin16(10, 0, leds - 1);
  fill_gradient_RGB(l.px, 0, clr2, loc1, clr1);
  fill_gradient_RGB(l.px, loc1, clr2, leds - 1, clr1);
}

void rainbow_beat(Layer &l) {
  const uint8_t beatA = beatsin8(17, 0, 255);
  const uint8_t beatB = beatsin8(13, 0, 255);
  fill_rainbow(l.px, leds, (beatA + beatB) / 2, 8);
}

// Drawn once per frame from the exact time, with colours between the 256 hues.
// Shifting by a whole hue every "period" ms fell out of step with the frames of
// a long strip and looked jerky.
void rainbow_march(Layer &l) {
  constexpr uint32_t HUE = 1UL << 24;  // one of the 256 hues; a full circle wraps around by itself
  const uint32_t now = exactTime();
  const uint32_t moved = (now - l.rainbowDrawnAt) * (l.thisrot * HUE / (l.period * 100));
  l.rainbowDrawnAt = now;
  l.rainbowHue += l.thisdir > 0 ? moved : -moved;

  uint32_t hue = l.rainbowHue;
  for (uint16_t i = 0; i < leds; i++, hue += l.thisdiff * HUE) {
    const uint8_t whole = hue >> 24;
    l.px[i] = blend(CRGB(CHSV(whole, 240, 255)), CRGB(CHSV(whole + 1, 240, 255)), (hue >> 16) & 255);
  }
}

void two_sin(Layer &l) {
  l.thisphase += l.thisspeed * l.thisdir;
  l.thatphase += l.thatspeed * l.thisdir;
  l.thishue += l.thisrot;
  l.thathue += l.thatrot;
  for (uint16_t k = 0; k < leds; k++) {
    const uint8_t thisbright = above(cubicwave8(k * l.allfreq + l.thisphase), l.thiscutoff);
    const uint8_t thatbright = above(cubicwave8(k * l.allfreq + 128 + l.thatphase), l.thatcutoff);
    l.px[k] = paletteColor(l.thishue, thisbright);
    l.px[k] += paletteColor(l.thathue, thatbright);
  }
}

void one_sin_pal(Layer &l) {
  l.startindex += l.thisinc * l.thisdir;  // the colours travel with the stripes
  l.thisindex = l.startindex;
  l.thisphase += l.thisdir;
  for (uint16_t k = 0; k < leds; k++) {
    const bool lit = cubicwave8(k * l.allfreq + l.thisphase) > l.thiscutoff;
    l.px[k] = CHSV(l.bgclr, 255, l.bgbri);
    if (lit) l.px[k] += paletteColor(l.thisindex + k * l.thisinc);
    l.thisindex += l.thisrot;
  }
}

void three_sin_pal(Layer &l) {
  l.wave1 += beatsin8(10, -4, 4) * l.thisdir;
  l.wave2 += beatsin8(15, -2, 2) * l.thisdir;
  l.wave3 += beatsin8(12, -3, 3) * l.thisdir;
  for (uint16_t k = 0; k < leds; k++) {
    const uint8_t index = sin8(l.mul1 * k + l.wave1) + sin8(l.mul1 * k + l.wave2) + sin8(l.mul1 * k + l.wave3);
    l.px[k] = paletteColor(index);
  }
}

void plasma(Layer &l, uint8_t freq1, uint8_t freq2, uint8_t phase1, uint8_t phase2) {
  const uint8_t thisPhase = beatsin8(phase1, -64, 64);
  const uint8_t thatPhase = beatsin8(phase2, -64, 64);
  const uint8_t cutoff = beatsin8(7, 0, 96);
  for (uint16_t k = 0; k < leds; k++) {
    const uint8_t index = cubicwave8(k * freq1 + thisPhase) / 2 + cos8(k * freq2 + thatPhase) / 2;
    l.px[k] = paletteColor(index, above(index, cutoff));
  }
}

void noise8_pal(Layer &l) {
  constexpr uint8_t scale = 30;
  for (uint16_t i = 0; i < leds; i++) {
    l.px[i] = paletteColor(inoise8(i * scale, l.dist + i * scale) % 255);
  }
  l.dist += beatsin8(10, 1, 4) * l.thisdir;
}

// Same maths as FastLED's fill_noise16(), which counts pixels in a uint8_t and
// would leave everything after LED 255 dark.
void noise16_pal(Layer &l) {
  for (uint16_t i = 0; i < leds; i++) {
    uint8_t value = 0;
    const uint32_t valueX = l.x + static_cast<int32_t>(i) * l.xscale;
    for (uint8_t o = 0; o < l.octaves; o++) {
      const uint32_t sum = (inoise16(valueX << o, l.hue_time) >> o) + (value << 8);
      value = min<uint32_t>(sum, 65535) >> 8;
    }
    uint8_t hue = 0;
    const uint32_t hueX = l.hxy + static_cast<int32_t>(i) * l.hue_scale;
    for (uint8_t o = 0; o < l.hue_octaves; o++) {
      hue = qadd8(hue, inoise8(static_cast<uint16_t>(hueX << o), static_cast<uint16_t>(l.hue_time)) >> o);
    }
    l.px[i] = CHSV(hue, 255, value);
  }
  l.hxy += l.hxyinc * l.thisdir;
  l.x += l.x_speed * l.thisdir;
  l.hue_time += l.hue_speed * l.thisdir;
}

void juggle_pal(Layer &l) {
  uint8_t index = 0;
  fadeToBlackBy(l.px, leds, l.thisfade);
  const int16_t reach = density() / 2;
  for (uint8_t i = 0; i < l.numdots; i++) {
    const int16_t centre = beatsin16(l.thisbeat + i + l.numdots, 0, leds - 1);
    for (int16_t offset = -reach; offset <= reach; offset++) {
      const int16_t at = centre + offset;
      if (at < 0 || at >= leds) continue;
      l.px[at] += paletteColor(index, 255 - 200 * abs(offset) / (reach + 1));
    }
    index += l.thisdiff;
  }
}

void confetti_pal(Layer &l) {
  fadeToBlackBy(l.px, leds, l.thisfade);
  for (uint8_t i = 0; i < density(); i++) {
    l.px[random16(leds)] = paletteColor(l.thisindex + random8(l.thisdiff) / 4);
  }
  l.thisindex += l.thisinc;
}

// Rain: drops start at LED 0, the top of the tree, and run down the garland.
void matrix_pal(Layer &l) {
  if (l.thisrot) l.thisindex++;
  memmove8(&l.px[1], &l.px[0], (leds - 1) * sizeof(CRGB));
  l.px[0] = random8(90) > 80 ? paletteColor(l.thisindex) : CRGB(CHSV(l.bgclr, 255, l.bgbri));
}

void serendipitous_pal(Layer &l) {
  if (animationMs - l.circleStartedAt >= 5000) {
    l.circleStartedAt = animationMs;
    l.circleX = 0x013;
    l.circleY = 0x021;
  }
  for (uint8_t i = 0; i < density(); i++) {
    l.circleX -= l.circleY / 2;
    l.circleY += l.circleX / 2;
    l.px[l.circleX % leds] = paletteColor((sin8(l.circleX) + cos8(l.circleY)) / 2);
  }
  fadeToBlackBy(l.px, leds, 16);
}

void colorwaves(Layer &l) {
  const uint8_t brightdepth = beatsin88(341, 96, 224);
  const uint16_t brightnessthetainc16 = beatsin88(203, 25 * 256, 40 * 256);
  const uint8_t msmultiplier = beatsin88(147, 23, 60);
  const uint16_t hueinc16 = beatsin88(113, 300, 1500);

  const uint16_t deltams = animationMs - l.lastStepAt;
  l.pseudotime += deltams * msmultiplier;
  l.hue16 += deltams * beatsin88(400, 5, 9);

  uint16_t hue16 = l.hue16;
  uint16_t brightnesstheta16 = l.pseudotime;
  for (uint16_t i = 0; i < leds; i++) {
    hue16 += hueinc16;
    const uint16_t h16_128 = hue16 >> 7;
    const uint8_t hue8 = (h16_128 & 0x100) ? 255 - (h16_128 >> 1) : h16_128 >> 1;

    brightnesstheta16 += brightnessthetainc16;
    const uint32_t b16 = static_cast<uint16_t>(sin16(brightnesstheta16) + 32768);
    const uint16_t bri16 = b16 * b16 / 65536;
    const uint8_t bri8 = static_cast<uint32_t>(bri16) * brightdepth / 65536 + (255 - brightdepth);

    const CRGB color = ColorFromPalette(currentPalette, scale8(hue8, 240), bri8);
    nblend(l.px[l.thisdir == 1 ? leds - 1 - i : i], color, 128);
  }
}

// The original redrew fire and candles at random 100 times a second. On a long
// garland that is a strobe, so both follow smooth noise here; the look and the
// colours are the same.

// Burns at the last LED, the foot of the tree, and dies down towards the top.
void fire(Layer &l) {
  for (uint16_t i = 0; i < leds; i++) {
    const uint8_t height = 255 - static_cast<uint32_t>(i) * 255 / (leds - 1);  // 0 at the foot
    const uint8_t tongues = inoise8(i * 40, animationMs * 3 / 4);
    const uint8_t flicker = inoise8(i * 110 + 9000, animationMs * 2);
    const int16_t heat = 235 - height * 5 / 4 + (tongues - 128) * 5 / 4 + (flicker - 128) / 2;
    l.px[i] = HeatColor(constrain(heat, 0, 255));
  }
}

void candles(Layer &l) {
  for (uint16_t i = 0; i < leds; i++) {
    const uint8_t noise = inoise8(i * 1500, animationMs * 5 / 4 + i * 77);
    const uint8_t flicker = scale8(constrain((noise - 50) * 5 / 3, 0, 255), 95);
    l.px[i] = CRGB(255 - flicker * 2, 150 - flicker, flicker / 2);
  }
}

// ---- Effect table ----------------------------------------------------------

void setTwoSin(Layer &l, uint8_t freq, int8_t speed1, int8_t speed2, uint8_t hue1, uint8_t hue2, int8_t dir,
               int8_t rot1, int8_t rot2, uint8_t cutoff1, uint8_t cutoff2) {
  l.allfreq = freq;
  l.thisspeed = speed1;
  l.thatspeed = speed2;
  l.thishue = hue1;
  l.thathue = hue2;
  l.thisdir = dir;
  l.thisrot = rot1;
  l.thatrot = rot2;
  l.thiscutoff = cutoff1;
  l.thatcutoff = cutoff2;
}

void setOneSin(Layer &l, uint8_t freq, uint8_t backgroundHue, uint8_t backgroundBrightness) {
  l.period = 20;
  l.allfreq = freq;
  l.bgclr = backgroundHue;
  l.bgbri = backgroundBrightness;
  l.startindex = 64;
  l.thisinc = 2;
  l.thiscutoff = 224;
}

void setMatrix(Layer &l, uint8_t period, uint8_t index, uint8_t rot, uint8_t backgroundHue,
               uint8_t backgroundBrightness) {
  // Drops cross the whole garland in 2-3 seconds whatever its length.
  l.period = max(1, period / density() / TICK_MS) * TICK_MS;
  l.thisindex = index;
  l.thisrot = rot;
  l.bgclr = backgroundHue;
  l.bgbri = backgroundBrightness;
}

void setMarch(Layer &l, uint8_t period, int8_t dir, uint8_t rot, uint8_t diff) {
  l.period = period;
  l.thisdir = dir;
  l.thisrot = rot;
  l.thisdiff = diff;
}

void setConfetti(Layer &l, uint8_t inc, uint8_t fade, uint8_t diff) {
  l.period = 20;
  l.thisinc = inc;
  l.thisfade = fade;
  l.thisdiff = diff;
}

void setJuggle(Layer &l, uint8_t dots, uint8_t fade, uint8_t beat, uint8_t diff) {
  l.numdots = dots;
  l.thisfade = fade;
  l.thisbeat = beat;
  l.thisdiff = diff;
}

void setDirection(Layer &l) {
  if (motion != Motion::Alternate && l.down) l.thisdir = motion == Motion::Down ? l.down : -l.down;
}

// Which way thisdir = 1 carries the picture differs from effect to effect.
int8_t downOf(const Layer &l) {
  switch (l.id) {
    case 2: case 5: case 9: case 14: case 18: case 26: return l.thisspeed > 0 ? -1 : 1;
    case 3: case 6: case 10: case 13: case 23: case 28: case 32: return -1;
    case 4: case 19: case 21: case 22: case 34: case 37: return -1;
    case 41: return 1;
  }
  return 0;
}

void prepare(Layer &l, uint8_t id) {
  memset(static_cast<void *>(&l), 0, sizeof(l));
  l.id = id;
  l.period = 10;
  l.thisdir = 1;
  l.dist = 12345;
  l.hxyinc = 3;
  l.circleX = 0x013;
  l.circleY = 0x021;
  l.circleStartedAt = animationMs;
  l.lastStepAt = animationMs;
  l.rainbowDrawnAt = exactTime();

  switch (id) {
    case 2: setTwoSin(l, 2, 1, 2, 0, 128, 1, 1, 1, 128, 192); break;
    case 5: setTwoSin(l, 4, -1, 0, 64, 192, 1, 0, 0, 64, 192); break;
    case 9: setTwoSin(l, 6, 2, 3, 96, 224, 1, 0, 0, 64, 64); break;
    case 14: setTwoSin(l, 20, 2, -1, 24, 180, 1, 0, 1, 64, 128); break;
    case 18: l.period = 20; setTwoSin(l, 10, 1, -2, 48, 160, -1, 1, -1, 128, 192); break;
    // The original left the frequency to whatever ran before; 6 is what its demo gave.
    case 26: setTwoSin(l, 6, 2, 3, 96, 224, 1, 1, 2, 128, 64); break;

    case 3: setOneSin(l, 4, 0, 0); break;
    case 6: setOneSin(l, 10, 64, 4); break;
    case 10: setOneSin(l, 16, 0, 0); break;
    case 13: setOneSin(l, 8, 0, 4); break;
    case 23: setOneSin(l, 6, 0, 0); break;
    case 28: setOneSin(l, 20, 0, 0); break;
    case 32:
      setOneSin(l, 4, 64, 4);
      l.period = 30;
      l.thiscutoff = 128;
      l.thisrot = 1;
      break;

    case 7: setJuggle(l, 2, 16, 8, 64); break;
    case 31: setJuggle(l, 4, 32, 12, 20); break;

    case 8: setMatrix(l, 40, 128, 0, 200, 6); break;
    case 15: setMatrix(l, 50, 64, 1, 100, 10); break;
    case 27: setMatrix(l, 30, 192, 1, 50, 0); break;  // rotates: a fixed colour is black in some palettes

    case 11: l.period = 50; l.mul1 = 5; break;
    case 20: l.mul1 = 6; break;
    case 33: l.period = 50; l.mul1 = 3; break;

    case 19: setMarch(l, 50, 1, 1, 1); break;
    case 21: setMarch(l, 10, 1, 2, 10); break;
    case 34: setMarch(l, 10, -1, 1, 5); break;

    case 25: setConfetti(l, 1, 2, 32); break;
    case 29: setConfetti(l, 2, 8, 64); break;
    case 36: setConfetti(l, 1, 1, 5); break;

    case 22:
      l.period = 20;
      l.hxyinc = random16(1, 15);
      l.octaves = random16(1, 3);
      l.hue_octaves = random16(1, 5);
      l.hue_scale = random16(10, 50);
      l.x = random16();
      l.xscale = random16();
      l.hxy = random16();
      l.hue_time = random16();
      l.hue_speed = random16(1, 3);
      l.x_speed = random16(1, 30);
      break;
    case 37:
      l.period = 20;
      l.octaves = 1;
      l.hue_octaves = 2;
      l.hxy = 6000;
      l.x = 5000;
      l.xscale = 3000;
      l.hue_scale = 50;
      l.hue_speed = 15;
      l.x_speed = 100;
      break;
  }
  l.down = downOf(l);
  setDirection(l);
}

void step(Layer &l) {
  switch (l.id) {
    case 0: blendwave(l); break;
    case 1: rainbow_beat(l); break;
    case 2: case 5: case 9: case 14: case 18: case 26: two_sin(l); break;
    case 3: case 6: case 10: case 13: case 23: case 28: case 32: one_sin_pal(l); break;
    case 4: noise8_pal(l); break;
    case 7: case 31: juggle_pal(l); break;
    case 8: case 15: case 27: matrix_pal(l); break;
    case 11: case 20: case 33: three_sin_pal(l); break;
    case 12: serendipitous_pal(l); break;
    case 17: plasma(l, 11, 23, 4, 18); break;
    case 22: case 37: noise16_pal(l); break;
    case 24: plasma(l, 23, 15, 6, 7); break;
    case 25: case 29: case 36: confetti_pal(l); break;
    case 30: plasma(l, 8, 7, 9, 13); break;
    case 35: plasma(l, 11, 17, 20, 23); break;
    case 39: fire(l); break;
    case 40: candles(l); break;
    case 41: colorwaves(l); break;
  }
  l.lastStepAt = animationMs;
}

// ---- Frame -----------------------------------------------------------------

void tickLayer(Layer &l) {
  l.waited += TICK_MS;
  if (l.waited < l.period) return;
  l.waited = 0;
  step(l);
}

void finishWipe() {
  if (!wiping) return;
  wiping = false;
  std::swap(current, incoming);
}

void advance() {
  const uint32_t now = millis();
  const uint32_t passed = min<uint32_t>(now - lastRenderAt, MAX_CATCH_UP_MS);
  lastRenderAt = now;
  const uint32_t before = layerTime();
  tickDebt += passed * speedPercent;

  const uint32_t startedAt = micros();
  while (tickDebt >= TICK_MS * 100u) {
    tickDebt -= TICK_MS * 100u;
    animationMs += TICK_MS;
    tickLayer(*current);
    if (wiping) tickLayer(*incoming);
    if (micros() - startedAt > RENDER_BUDGET_US) {
      tickDebt = 0;  // a long strip at top speed: run slower rather than fall behind
      break;
    }
  }
  measureFrame(passed, layerTime() - before);
}

void updatePaletteAndDirection() {
  const uint32_t now = millis();
  if (now - paletteBlendedAt >= 50) {
    paletteBlendedAt = now;
    nblendPaletteTowardPalette(currentPalette, targetPalette, 24);
  }
  if (now - paletteChangedAt >= PALETTE_SECONDS * 1000) {
    paletteChangedAt = now;
    paletteNumber = (paletteNumber + 1) % gGradientPaletteCount;
    targetPalette = palette(paletteNumber);
  }
  if (motion == Motion::Alternate && now - directionChangedAt >= DIRECTION_SECONDS * 1000) {
    directionChangedAt = now;
    current->thisdir = -current->thisdir;
    incoming->thisdir = -incoming->thisdir;
  }
}

bool isRecipe(uint8_t id) { return id >= presets::FIRST_ID; }

// Marching rainbows, flags, music and effects made in the browser depend on the clock
// or the sound alone: one drawing per frame.
void finishLayer(Layer &l) {
  if (l.id == 19 || l.id == 21 || l.id == 34) rainbow_march(l);
  if (music::isMusic(l.id)) return music::render(l.id, l.px, leds, tree);
  if (!isRecipe(l.id)) return;
  if (const Recipe *recipe = recipes::find(l.id)) recipe->render(l.px, leds, tree, layerTime(), pace);
}

CRGB pixelOf(const Layer &l, uint16_t i) {
  CRGB color = l.px[i];
  if (NIGHT_BLUE_BACKGROUND && !isRecipe(l.id) && color.r < 5 && color.g < 5 && color.b < 5) color.b = 5;
  return color;
}

void drawWipe(CRGB *out, uint32_t passed) {
  const uint16_t edge = static_cast<uint32_t>(leds) * passed / wipeMs;
  const uint8_t part = passed * 256 / wipeMs;
  for (uint16_t i = 0; i < leds; i++) {
    if (wipeStyle == Wipe::Dissolve) {
      out[i] = blend(pixelOf(*current, i), pixelOf(*incoming, i), part);
    } else {
      const bool changed = wipeStyle == Wipe::Around    ? tree.angle[i] < part
                           : wipeStyle == Wipe::Curtain ? abs(static_cast<int8_t>(tree.angle[i])) < part / 2
                                                        : i < edge;
      out[i] = pixelOf(changed ? *incoming : *current, i);
    }
  }
  if (wipeStyle == Wipe::Down) {
    // A sparkler burns at the edge between the old and the new effect.
    for (uint8_t i = 0; i < 3; i++) out[edge - min<uint16_t>(random8(6), edge)] = CRGB::White;
  }
}

void shadeBack(CRGB *out) {
  if (backLevel == 255 && !wallLit) return;
  for (uint16_t i = 0; i < leds; i++) {
    if (tree.front[i] == 255) continue;
    CRGB behind = wallColor;
    if (!wallLit) behind = out[i].scale8(backLevel);
    out[i] = blend(behind, out[i], tree.front[i]);
  }
}

// Every light sparkles once in a span of its own, at a random moment of it. The
// span is as long as it takes to have the wanted share of the lights lit at once.
void addSparkles(CRGB *out) {
  const uint32_t now = millis();
  const uint32_t lasts = sparkles.lastsMs;
  const uint32_t span = lasts * 500 / sparkles.amount;
  const uint8_t level = dim8_video(sparkles.level * 255 / 100);
  for (uint16_t i = 0; i < leds; i++) {
    const uint32_t at = now + scatter(i, 0, 20) * 23UL % span;
    const uint32_t number = at / span;
    const uint32_t start = scatter(i, number, 21) * 23UL % (span - lasts + 1);
    const uint32_t age = at % span - start;  // wraps around to something huge before the start
    if (age >= lasts) continue;
    const uint8_t *c = sparkles.colors[scatter(i, number, 22) % sparkles.colorCount];
    // A short one is a plain flash; a long one flares up and dies away.
    const uint32_t flare = lasts < 100 ? lasts : lasts / 8;
    const uint8_t glow = age < flare ? 255 : dim8_video(255 - (age - flare) * 255 / (lasts - flare));
    // Faint ones are mixed in, not darkened: a sparkle must never look like a hole.
    out[i] = blend(out[i], CRGB(c[0], c[1], c[2]), scale8_video(glow, level));
  }
}

}  // namespace

// FastLED's beat helpers take their time from here (USE_GET_MILLISECOND_TIMER).
uint32_t get_millisecond_timer() { return animationMs; }

namespace effects {

// Modes 16 and 38 of the original are exact copies of mode 4 and are left out.
const Info LIST[] PROGMEM = {
    {1, "Rainbow", "Swaying rainbow"},
    {34, "Rainbow", "Running rainbow"},
    {21, "Rainbow", "Fast rainbow"},
    {19, "Rainbow", "Slow rainbow"},
    {0, "Rainbow", "Color tide"},

    {39, "Fire", "Bonfire"},
    {40, "Fire", "Candles"},

    {25, "Lights in motion", "Confetti"},
    {29, "Lights in motion", "Fast confetti"},
    {36, "Lights in motion", "Dense confetti"},
    {12, "Lights in motion", "Stardust"},
    {7, "Lights in motion", "Two lights"},
    {31, "Lights in motion", "Four lights"},
    {8, "Lights in motion", "Rain"},
    {15, "Lights in motion", "Color rain"},
    {27, "Lights in motion", "Fast rain"},

    {4, "Shimmer", "Northern lights"},
    {37, "Shimmer", "Color ripples"},
    {22, "Shimmer", "New every time"},
    {11, "Shimmer", "Lava lamp"},
    {33, "Shimmer", "Big drops"},
    {20, "Shimmer", "Fast lava"},
    {41, "Shimmer", "Silk ribbon"},
    {17, "Shimmer", "Plasma"},
    {30, "Shimmer", "Large plasma"},
    {24, "Shimmer", "Dense plasma"},
    {35, "Shimmer", "Fast plasma"},

    {2, "Waves", "Quiet waves"},
    {5, "Waves", "Lone wave"},
    {9, "Waves", "Fast waves"},
    {18, "Waves", "Crossing waves"},
    {14, "Waves", "Weave"},
    {26, "Waves", "Flares"},

    {3, "Running stripes", "Huge stripes"},
    {23, "Running stripes", "Large stripes"},
    {13, "Running stripes", "Medium stripes"},
    {6, "Running stripes", "Small stripes"},
    {10, "Running stripes", "Fine stripes"},
    {28, "Running stripes", "Dense stripes"},
    {32, "Running stripes", "Long trail"},

    // In the order of the templates in presets.cpp.
#define FLAG_EFFECTS(first, country)                                                                    \
  {first, country, "Flag in the wind"}, {first + 1, country, "Flag in a storm"},                              \
      {first + 2, country, "Calm flag"}, {first + 3, country, "Sparkling flag"},                      \
      {first + 4, country, "Fireworks over the flag"}, {first + 5, country, "Snow over the flag"},              \
      {first + 6, country, "Running stripes"}, {first + 7, country, "Ribbons"},                          \
      {first + 8, country, "Carousel"}, {first + 9, country, "Curtain"},                              \
      {first + 10, country, "Lights in turns"}, {first + 11, country, "Wire run"},          \
      {first + 12, country, "Icicles"}, {first + 13, country, "Breathing"}
    FLAG_EFFECTS(presets::FIRST_ID, "Countries/Ukraine"),
    FLAG_EFFECTS(presets::FIRST_ID + presets::PER_COUNTRY, "Countries/Latvia"),
#undef FLAG_EFFECTS

    // In the order of render() in music.cpp.
    {music::FIRST_ID, "Music", "Spectrum"},
    {music::FIRST_ID + 1, "Music", "Equalizer"},
    {music::FIRST_ID + 2, "Music", "Bass rings"},
    {music::FIRST_ID + 3, "Music", "Pulse"},
    {music::FIRST_ID + 4, "Music", "Loudness"},

    // In the order of STROBES in presets.cpp. Groups go by their number, so a new one belongs
    // at the end of this list.
#define STROBE(number, name) {presets::STROBE_FIRST_ID + number, "Strobe", name}
    STROBE(0, "White flashes"), STROBE(1, "Double flash"), STROBE(2, "Color flashes"), STROBE(3, "Police lights"),
    STROBE(4, "Paparazzi"), STROBE(5, "Lightning"), STROBE(6, "Flashing levels"), STROBE(7, "Flashing whirl"),
    STROBE(8, "Blackouts"), STROBE(9, "Frozen snow"), STROBE(10, "Build-up"), STROBE(11, "Fast strobe"),
#undef STROBE
};
const uint8_t COUNT = sizeof(LIST) / sizeof(LIST[0]);
static_assert(presets::END_ID <= music::FIRST_ID && music::FIRST_ID + music::COUNT <= recipes::DRAFT_ID &&
                  recipes::FIRST_ID + recipes::SLOTS <= presets::STROBE_FIRST_ID,
              "the ids overlap");

Info info(uint8_t i) {
  Info line;
  memcpy_P(&line, &LIST[i], sizeof(line));
  return line;
}

uint8_t idAt(uint8_t i) { return pgm_read_byte(&LIST[i].id); }

bool exists(uint8_t id) {
  for (uint8_t i = 0; i < COUNT; i++) {
    if (idAt(i) == id) return true;
  }
  return recipes::find(id) != nullptr;
}

uint8_t groupOf(uint8_t id) {
  if (recipes::isOwn(id)) return OWN_GROUP;
  uint8_t group = 0;
  Info before{};
  for (uint8_t i = 0; i < COUNT; i++) {
    const Info line = info(i);
    if (strcmp(line.group, before.group) != 0) group++;
    if (line.id == id) return group;
    before = line;
  }
  return 0;
}

// Goes by mode number, not by LIST: neighbours there come from different groups,
// which makes autoplay more varied. Countries and music keep to themselves: they
// appear only when somebody asks for them.
uint8_t neighbour(uint8_t id, int8_t step) {
  const auto keepsToItself = [](uint8_t id) { return presets::isPreset(id) || music::isMusic(id); };
  const uint8_t own = keepsToItself(id) ? groupOf(id) : 0;
  do {
    id += step;  // 0 and 255 are neighbours too
  } while (id == recipes::DRAFT_ID || !exists(id) || (own ? groupOf(id) != own : keepsToItself(id)));
  return id;
}

uint8_t nextInGroup(uint8_t id, uint8_t group) {
  for (uint8_t tries = 0; tries < 255; tries++) {
    id++;
    if (id != recipes::DRAFT_ID && exists(id) && groupOf(id) == group) return id;
  }
  return id;  // an empty group: stay
}

void begin(uint8_t id, const Shape &shape) {
#if defined(ESP32)
  random16_set_seed(esp_random());
#else
  random16_set_seed(ESP.random());
#endif
  leds = shape.leds;
  tree.wind(shape);
  paletteNumber = random8(gGradientPaletteCount);
  currentPalette = targetPalette = palette(paletteNumber);
  lastRenderAt = millis();
  prepare(*current, id);
}

void start(uint8_t id, uint16_t durationMs, Wipe style) {
  finishWipe();
  if (current->id == id) return;
  prepare(*incoming, id);
  wiping = true;
  wipeStartedAt = millis();
  wipeMs = max<uint16_t>(durationMs, 1);
  wipeStyle = style;
}

void setSpeed(uint16_t percent) { speedPercent = percent; }

void setShape(const Shape &shape) {
  finishWipe();
  tree.wind(shape);
  if (shape.leds == leds) return;
  leds = shape.leds;
  prepare(*current, current->id);
}

void setMotion(Motion value) {
  motion = value;
  setDirection(*current);
  setDirection(*incoming);
}

void setBack(uint8_t percent) { backLevel = percent >= 100 ? 255 : dim8_raw(percent * 255 / 100); }

void setWallLight(bool on, const CRGB &color) {
  wallLit = on;
  wallColor = color;
}

void setSparkles(const Sparkles &look) { sparkles = look; }

const Geometry &geometry() { return tree; }

void shufflePalette() {
  paletteNumber = random8(gGradientPaletteCount);
  targetPalette = palette(paletteNumber);
  paletteChangedAt = millis();
}

void render(CRGB *out, bool withSparkles) {
  updatePaletteAndDirection();
  advance();

  const uint32_t passed = millis() - wipeStartedAt;
  if (wiping && passed >= wipeMs) finishWipe();

  finishLayer(*current);
  if (wiping) {
    finishLayer(*incoming);
    drawWipe(out, passed);
  } else {
    for (uint16_t i = 0; i < leds; i++) out[i] = pixelOf(*current, i);
  }
  if (withSparkles) addSparkles(out);
  shadeBack(out);
}

}  // namespace effects
