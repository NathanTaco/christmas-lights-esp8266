#pragma once

// Joins the home Wi-Fi without ever stopping the lights. With no saved network,
// or when it stays out of reach, opens a setup network for the phone; keeps
// going back to the saved one, because after a power cut the garland boots
// long before the router does.
namespace network {

void begin();
void tick();

}  // namespace network
