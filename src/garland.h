#pragma once

#include "calibration.h"
#include "recipes.h"
#include "settings.h"

// The one place that changes the lights: the browser, the button and the
// timetable all go through here, so they always agree on the current state.
namespace garland {

void begin();
void tick();

const Settings &state();

void setPower(bool on);
void setMode(uint8_t id);        // also stops autoplay, as in the original
void stepMode(int8_t direction);
void setAutoplay(bool on);
void setSparkles(bool on);
void setBrightness(uint8_t percent);

// Takes over everything but power, mode and autoplay. A change to the wire that
// moves the lights drops the marks of the front, unless new ones come with it.
bool configure(Settings next);

// Effects made in the browser.
void showDraft(const Recipe &recipe);  // on the tree at once, not stored
uint8_t saveRecipe(uint8_t id, const Recipe &recipe);
void removeRecipe(uint8_t id);
void removeGroup(uint8_t number);  // see groups.h

// Pictures for setting the garland up. They give way to the effect after a while
// without news from the browser, and light up even a garland that is off.
constexpr uint8_t MAX_HINTS = Shape::MAX_MARKS;
void showLamp(uint16_t led, const uint16_t *hints, uint8_t hintCount);  // numbered along the wire
void showVisiblePart();
void showColors();  // red, green, blue and white in turn
void showWhite();
void showCountdown();  // the last seconds of the year, as a rehearsal
void showCalibration(const calibration::Test &test);
void endShow();

void goDark();  // for as long as the chip is busy with something else

// How much of the wanted light the power supply limit lets through right now.
uint8_t allowedPercent();

}  // namespace garland
