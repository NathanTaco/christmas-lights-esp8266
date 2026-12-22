#pragma once

#include <stdint.h>

// Switches the garland on in the evening and off at night, runs the sleep timer.
namespace schedule {

void tick();

int16_t onMinute();  // today's, sunset included; -1 while the time is not known

// Minutes until the garland goes out by itself, 0 = no timer. Not stored.
void setSleep(uint16_t minutes);
uint16_t sleepMinutes();

}  // namespace schedule
