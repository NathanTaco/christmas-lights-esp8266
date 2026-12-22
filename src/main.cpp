#include <Arduino.h>
#include <GyverButton.h>

#include "garland.h"
#include "network.h"

namespace {

GButton button(BUTTON_PIN);

// Same gestures as in the original sketch.
void handleButton() {
  static bool dimming = false;
  static int8_t brightnessStep = -8;

  button.tick();
  if (button.isSingle()) garland::setPower(!garland::state().on);
  if (button.isDouble()) garland::stepMode(1);
  if (button.isTriple()) garland::stepMode(-1);
  if (button.hasClicks() && button.getClicks() == 4) garland::setSparkles(!garland::state().sparkles);

  if (button.isStep()) {
    dimming = true;
    garland::setBrightness(constrain(garland::state().brightness + brightnessStep, 1, 100));
  }
  if (button.isRelease() && dimming) {
    dimming = false;
    brightnessStep = -brightnessStep;
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  Serial.println();
  garland::begin();
  network::begin();
}

void loop() {
  handleButton();
  garland::tick();
  network::tick();
}
