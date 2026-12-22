#include "web.h"

#include <ESP8266WebServer.h>

#include "effects.h"
#include "garland.h"
#include "web_page.h"

namespace {

ESP8266WebServer server(80);
bool forgetRequested = false;

void sendState() {
  const Settings &s = garland::state();
  char json[320];
  snprintf(json, sizeof(json),
           "{\"on\":%s,\"mode\":%u,\"auto\":%s,\"sparkles\":%s,\"speed\":%u,\"brightness\":%u,"
           "\"count\":%u,\"current\":%u,\"turns\":%u,\"seconds\":%u,\"wipe\":%u,\"wipeTime\":%u}",
           s.on ? "true" : "false", s.mode, s.autoplay ? "true" : "false", s.sparkles ? "true" : "false",
           s.speed, s.brightness, s.ledCount, s.maxMilliamps, s.turns, s.autoplaySeconds,
           static_cast<unsigned>(s.wipe), s.wipeTenths);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void sendEffects() {
  String json;
  json.reserve(5000);
  json += '[';
  for (uint8_t i = 0; i < effects::COUNT; i++) {
    const effects::Info &effect = effects::LIST[i];
    if (i) json += ',';
    json += "{\"id\":";
    json += String(effect.id);
    json += ",\"group\":\"";
    json += effect.group;
    json += "\",\"name\":\"";
    json += effect.name;
    json += "\"}";
  }
  json += ']';
  server.send(200, "application/json", json);
}

void sendRecipes() {
  String json;
  json.reserve(4000);
  json += '[';
  for (uint8_t id = recipes::FIRST_ID; id < recipes::FIRST_ID + recipes::SLOTS; id++) {
    const Recipe *recipe = recipes::find(id);
    if (!recipe) continue;
    if (json.length() > 1) json += ',';
    json += "{\"id\":";
    json += String(id);
    json += ",\"name\":\"";
    json += recipe->name;  // cleaned by readRecipe()
    json += "\",\"layers\":[";
    for (uint8_t i = 0; i < recipe->layerCount; i++) {
      char text[80];
      recipe->layers[i].print(text, sizeof(text));
      if (i) json += ',';
      json += '"';
      json += text;
      json += '"';
    }
    json += "]}";
  }
  json += ']';
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void sendError(const char *what) {
  server.send(400, "application/json", String("{\"error\":\"") + what + "\"}");
}

// Reads "name" and the layers "l0".."l2" of the request.
bool readRecipe(Recipe &recipe) {
  const String name = server.arg("name");
  uint8_t used = 0;
  for (size_t i = 0; i < name.length() && used < Recipe::NAME_BYTES - 1; i++) {
    const char c = name[i];
    if (static_cast<uint8_t>(c) >= ' ' && c != '"' && c != '\\') recipe.name[used++] = c;
  }
  // Do not leave half of a multi-byte letter at the end.
  if (used == Recipe::NAME_BYTES - 1) {
    while (used && (recipe.name[used - 1] & 0xC0) == 0x80) used--;
    if (used && (recipe.name[used - 1] & 0x80)) used--;
  }
  recipe.name[used] = 0;

  const char *fields[Recipe::MAX_LAYERS] = {"l0", "l1", "l2"};
  for (const char *field : fields) {
    if (!server.hasArg(field)) break;
    if (!recipe.layers[recipe.layerCount].parse(server.arg(field).c_str())) return false;
    recipe.layerCount++;
  }
  return recipe.layerCount > 0;
}

void saveRecipe() {
  Recipe recipe;
  if (!readRecipe(recipe)) return sendError("layers");
  if (recipe.name[0] == 0) return sendError("name");
  const uint8_t id = garland::saveRecipe(server.arg("id").toInt(), recipe);
  if (!id) return sendError("full");
  sendState();
}

void showDraft() {
  Recipe recipe;
  if (!readRecipe(recipe)) return sendError("layers");
  garland::showDraft(recipe);
  sendState();
}

void removeRecipe() {
  garland::removeRecipe(server.arg("id").toInt());
  sendState();
}

// A field is absent, a whole number within its range, or a reason to refuse the request.
struct Field {
  const char *name;
  long low;
  long high;
  bool present = false;
  long value = 0;

  Field(const char *name, long low, long high) : name(name), low(low), high(high) {}

  bool read() {
    if (!server.hasArg(name)) return true;
    const String text = server.arg(name);
    if (text.length() == 0 || text.length() > 6) return false;
    for (size_t i = 0; i < text.length(); i++) {
      if (text[i] < '0' || text[i] > '9') return false;
    }
    present = true;
    value = text.toInt();
    return value >= low && value <= high;
  }
};

void changeState() {
  Field on("on", 0, 1);
  Field mode("mode", 0, 255);
  Field autoplay("auto", 0, 1);
  Field sparkles("sparkles", 0, 1);
  Field speed("speed", MIN_SPEED, MAX_SPEED);
  Field brightness("brightness", 1, 100);
  Field count("count", MIN_LEDS, MAX_LEDS);
  Field current("current", MIN_MILLIAMPS, MAX_MILLIAMPS);
  Field turns("turns", MIN_TURNS, MAX_TURNS);
  Field seconds("seconds", MIN_AUTOPLAY_SECONDS, MAX_AUTOPLAY_SECONDS);
  Field wipe("wipe", 0, static_cast<long>(Wipe::Count) - 1);
  Field wipeTime("wipeTime", 0, MAX_WIPE_TENTHS);

  // Check everything first, so that a bad request changes nothing.
  for (Field *field : {&on, &mode, &autoplay, &sparkles, &speed, &brightness, &count, &current, &turns, &seconds,
                       &wipe, &wipeTime}) {
    if (!field->read() || (field == &mode && mode.present && !effects::exists(mode.value))) {
      sendError(field->name);
      return;
    }
  }

  const Settings &s = garland::state();
  if (count.present || turns.present) {
    garland::setShape(count.present ? count.value : s.ledCount, turns.present ? turns.value : s.turns);
  }
  if (seconds.present || wipe.present || wipeTime.present) {
    garland::setAutoplayTiming(seconds.present ? seconds.value : s.autoplaySeconds,
                               wipeTime.present ? wipeTime.value : s.wipeTenths,
                               wipe.present ? static_cast<Wipe>(wipe.value) : s.wipe);
  }
  if (current.present) garland::setMaxMilliamps(current.value);
  if (brightness.present) garland::setBrightness(brightness.value);
  if (speed.present) garland::setSpeed(speed.value);
  if (sparkles.present) garland::setSparkles(sparkles.value);
  if (mode.present) garland::setMode(mode.value);
  if (autoplay.present) garland::setAutoplay(autoplay.value);
  if (on.present) garland::setPower(on.value);
  sendState();
}

}  // namespace

namespace web {

void begin() {
  server.on("/", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "no-cache");
    server.sendHeader("Content-Encoding", "gzip");
    server.send_P(200, "text/html; charset=utf-8", reinterpret_cast<PGM_P>(WEB_PAGE), sizeof(WEB_PAGE));
  });
  server.on("/api/effects", HTTP_GET, sendEffects);
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/state", HTTP_POST, changeState);
  server.on("/api/recipes", HTTP_GET, sendRecipes);
  server.on("/api/recipes", HTTP_POST, saveRecipe);
  server.on("/api/recipes/remove", HTTP_POST, removeRecipe);
  server.on("/api/draft", HTTP_POST, showDraft);
  server.on("/api/wifi/forget", HTTP_POST, [] {
    server.send(200, "application/json", "{}");
    forgetRequested = true;
  });
  server.onNotFound([] { server.send(404, "text/plain", "Not found"); });
  server.begin();
}

void tick() { server.handleClient(); }

bool wifiForgetRequested() { return forgetRequested; }

}  // namespace web
