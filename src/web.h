#pragma once

// The control page and its small JSON API. Request bodies are form fields.
//   GET  /             the page
//   GET  /api/effects  built-in effects: [{"id":1,"group":"...","name":"..."}, ...];
//                      the ones for countries also have "layers", like recipes
//   GET  /api/state    current state
//   POST /api/state    any of the settings it shows, plus sleep=<minutes>; answers
//                      with the state. The list and the limits are in changeState().
//   GET  /api/recipes  effects made in the browser: [{"id":100,"name":"...","layers":["..."]}]
//   POST /api/recipes  name, l0..l2 (see LayerSpec::parse), id to replace; plays the effect
//   POST /api/recipes/remove   id
//   GET  /api/groups   {"order":[0,100,3],"own":[{"id":101,"name":"...","effects":[39,100]}]}
//   POST /api/groups   name, effects=<ids>, id to replace; answers with all groups, like the next two
//   POST /api/groups/remove    id
//   POST /api/groups/order     order=<numbers>, empty = the usual one
//   POST /api/draft    l0..l2: show on the tree without saving
//   POST /api/show     setup pictures, see changeShow()
//   POST /api/password old, new: the password for new firmware
//   POST /api/update   the firmware as a file; headers X-Password and X-Size
//   POST /api/wifi/forget      forget the Wi-Fi network and restart into setup
namespace web {

void begin();
void tick();
bool wifiForgetRequested();
bool restartRequested();  // new firmware is in place

}  // namespace web
