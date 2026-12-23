#pragma once

#include <FastLED.h>

// ---- Board and wiring (GPIO numbers) ---------------------------------------
// The board is chosen in platformio.ini, in the line default_envs. None of these
// pins affects how the chip boots.
#if defined(ESP32)
#define BOARD_NAME "esp32"
#define DEVICE_HOSTNAME "girlyanda32"  // http://girlyanda32.local, so both boards can be online at once
constexpr uint8_t LED_PIN = 13;        // D13 -> resistor 220-470 Ohm -> DIN of the strip
constexpr uint8_t BUTTON_PIN = 27;     // D27 -> button -> GND (optional)
// The strip takes 30 us per light, and hardware sends it while Wi-Fi goes on working.
constexpr uint32_t FRAME_US_PER_LED = 40;
#else
#define BOARD_NAME "esp8266"
#define DEVICE_HOSTNAME "girlyanda"  // http://girlyanda.local
// D5 and D6 are the same GPIOs on NodeMCU and on the D1 boards, where D13 and D12
// are second names for them.
constexpr uint8_t LED_PIN = 14;     // D5 -> resistor 220-470 Ohm -> DIN of the strip
constexpr uint8_t BUTTON_PIN = 12;  // D6 -> button -> GND (optional)
// The strip takes 30 us per light with interrupts off: leave two thirds of the time to Wi-Fi.
constexpr uint32_t FRAME_US_PER_LED = 90;
#endif

#define LED_CHIPSET WS2812B
constexpr EOrder LED_COLOR_ORDER = RGB;  // use GRB if red and green are swapped

// ---- Limits ----------------------------------------------------------------
constexpr uint16_t MIN_LEDS = 10;
constexpr uint16_t MAX_LEDS = 350;
constexpr uint16_t MIN_SPEED = 20;  // percent of the original sketch's speed
constexpr uint16_t MAX_SPEED = 500;
constexpr uint16_t MIN_MILLIAMPS = 300;
constexpr uint16_t MAX_MILLIAMPS = 20000;
constexpr uint8_t SUPPLY_VOLTS = 5;
constexpr uint8_t MIN_TURNS = 3;
constexpr uint8_t MAX_TURNS = 40;
constexpr uint16_t MIN_AUTOPLAY_SECONDS = 5;
constexpr uint16_t MAX_AUTOPLAY_SECONDS = 3600;
constexpr uint16_t MAX_WIPE_TENTHS = 150;
constexpr uint16_t MAX_SLEEP_MINUTES = 12 * 60;
constexpr uint16_t MIN_SPARKLE_MS = 30;  // one frame
constexpr uint16_t MAX_SPARKLE_MS = 3000;
constexpr uint8_t MIN_SPARKLE_LEVEL = 5;

// ---- Behaviour -------------------------------------------------------------
constexpr uint16_t MANUAL_WIPE_MS = 900;      // quick change after a tap in the browser
constexpr uint32_t DIRECTION_SECONDS = 20;    // effects turn around this often
constexpr uint32_t PALETTE_SECONDS = 30;      // next colour palette this often
constexpr bool NIGHT_BLUE_BACKGROUND = true;  // unlit LEDs of built-in effects glow faint blue

// ---- Network ---------------------------------------------------------------
#define SETUP_AP_NAME "Girlyanda-Setup"    // Wi-Fi network for the first setup
#define SETUP_AP_PASSWORD "girlyanda"      // at least 8 characters
