#pragma once

// The control page and its small JSON API. Request bodies are form fields.
//   GET  /             the page
//   GET  /api/effects  built-in effects: [{"id":1,"group":"...","name":"..."}, ...]
//   GET  /api/state    current state
//   POST /api/state    any of: on, mode, auto, sparkles, speed, brightness, count,
//                      current, turns, seconds, wipe, wipeTime; answers with the state
//   GET  /api/recipes  effects made in the browser: [{"id":100,"name":"...","layers":["..."]}]
//   POST /api/recipes  name, l0..l2 (see LayerSpec::parse), id to replace; plays the effect
//   POST /api/recipes/remove   id
//   POST /api/draft    l0..l2: show on the tree without saving
//   POST /api/wifi/forget      forget the Wi-Fi network and restart into setup
namespace web {

void begin();
void tick();
bool wifiForgetRequested();

}  // namespace web
