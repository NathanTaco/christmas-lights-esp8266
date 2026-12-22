#pragma once

#include "recipes.h"
#include "settings.h"

// The one place that changes the lights: the browser and the button both go
// through here, so they always agree on the current state.
namespace garland {

void begin();
void tick();

const Settings &state();

void setPower(bool on);
void setMode(uint8_t id);        // also stops autoplay, as in the original
void stepMode(int8_t direction);
void setAutoplay(bool on);
void setSparkles(bool on);
void setSpeed(uint16_t percent);
void setBrightness(uint8_t percent);
void setShape(uint16_t ledCount, uint8_t turns);
void setMaxMilliamps(uint16_t milliamps);
void setAutoplayTiming(uint16_t seconds, uint16_t wipeTenths, Wipe wipe);

// Effects made in the browser.
void showDraft(const Recipe &recipe);  // on the tree at once, not stored
uint8_t saveRecipe(uint8_t id, const Recipe &recipe);
void removeRecipe(uint8_t id);

}  // namespace garland
