#include "web.h"

#include "clock.h"
#include "effects.h"
#include "firmware.h"
#include "garland.h"
#include "groups.h"
#include "http_server.h"
#include "music.h"
#include "presets.h"
#include "schedule.h"
#include "web_page.h"

namespace {

HttpServer server(80);
bool forgetRequested = false;
bool updated = false;

// Appends "name":value pairs to an open JSON object.
class JsonFields {
 public:
  explicit JsonFields(String &json) : json(json) { json += '{'; }

  void add(const char *name, long value) { raw(name, String(value)); }
  void flag(const char *name, bool value) { raw(name, value ? "true" : "false"); }
  void text(const char *name, const char *value) { raw(name, String('"') + value + '"'); }  // nothing to escape
  void raw(const char *name, const String &value) {
    if (json[json.length() - 1] != '{') json += ',';
    json += '"';
    json += name;
    json += "\":";
    json += value;
  }

 private:
  String &json;
};

String favoritesOf(const Settings &s) {
  String list = "[";
  for (uint16_t id = 0; id < 256; id++) {
    if (!s.isFavorite(id)) continue;
    if (list.length() > 1) list += ',';
    list += String(id);
  }
  return list + ']';
}

void sendState() {
  const Settings &s = garland::state();
  char marks[Shape::MAX_MARKS * 8];
  s.shape.printMarks(marks, sizeof(marks));
  char wall[7];
  snprintf(wall, sizeof(wall), "%02x%02x%02x", s.wallColor[0], s.wallColor[1], s.wallColor[2]);
  const bool timeKnown = daytime::isKnown();

  String json;
  json.reserve(1250);
  JsonFields fields(json);
  fields.flag("on", s.on);
  fields.add("mode", s.mode);
  fields.flag("auto", s.autoplay);
  fields.flag("sparkles", s.sparkles);
  fields.add("speed", s.speed);
  fields.add("brightness", s.brightness);
  fields.add("count", s.ledCount);
  fields.add("skipStart", s.skipStart);
  fields.add("skipEnd", s.skipEnd);
  fields.add("start", static_cast<long>(s.start));
  fields.add("turns", s.shape.turns);
  fields.text("marks", marks);
  fields.add("mirror", s.shape.mirrored);
  fields.add("left", s.shape.left);
  fields.add("right", s.shape.right);
  fields.add("back", s.backLevel);
  fields.add("wall", s.wallLight);
  fields.text("wallColor", wall);
  fields.add("motion", static_cast<long>(s.motion));
  fields.add("wipe", static_cast<long>(s.wipe));
  fields.add("wipeTime", s.wipeTenths);
  fields.add("seconds", s.autoplaySeconds);
  fields.raw("favorites", favoritesOf(s));
  fields.add("group", s.playGroup);
  fields.add("current", s.maxMilliamps);
  fields.add("warmth", s.warmth);
  fields.add("powerUp", static_cast<long>(s.powerUp));
  fields.add("schedule", s.schedule);
  fields.add("sunset", s.atSunset);
  fields.add("onAt", s.onMinute);
  fields.add("offAt", s.offMinute);
  fields.add("lat", s.latitude);
  fields.add("lon", s.longitude);
  fields.text("tz", s.timezone);
  fields.add("newYear", s.newYear);
  char sparkleColors[Sparkles::TEXT_BYTES];
  s.sparkleLook.printColors(sparkleColors);
  fields.text("sparkleColors", sparkleColors);
  fields.add("sparkleTime", s.sparkleLook.lastsMs);
  fields.add("sparkleAmount", s.sparkleLook.amount);
  fields.add("sparkleLevel", s.sparkleLook.level);
  // What the garland knows by itself.
  fields.add("windings", effects::geometry().turns);
  fields.add("now", timeKnown ? daytime::now().minute : -1);
  fields.add("onToday", schedule::onMinute());
  fields.add("sleep", schedule::sleepMinutes());
  fields.add("allowed", garland::allowedPercent());
  fields.flag("music", music::isHearing());
  fields.flag("password", firmware::hasPassword());
  fields.text("version", firmware::VERSION);
  fields.text("board", BOARD_NAME);
  fields.add("heap", ESP.getFreeHeap());
  fields.add("fps", FastLED.getFPS());
  json += '}';
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

// "layers":["...","..."]
String layersOf(const Recipe &recipe) {
  String json = "\"layers\":[";
  for (uint8_t i = 0; i < recipe.layerCount; i++) {
    char text[LayerSpec::TEXT_BYTES];
    recipe.layers[i].print(text, sizeof(text));
    if (i) json += ',';
    json += '"';
    json += text;
    json += '"';
  }
  return json + ']';
}

// Goes out effect by effect: all of it at once would take a third of the free memory.
void sendEffects() {
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "[");
  for (uint8_t i = 0; i < effects::COUNT; i++) {
    const effects::Info effect = effects::info(i);
    String json = i ? "," : "";
    json += "{\"id\":";
    json += String(effect.id);
    json += ",\"group\":\"";
    json += effect.group;
    json += "\",\"name\":\"";
    json += effect.name;
    json += '"';
    if (presets::isPreset(effect.id)) json += ',' + layersOf(presets::get(effect.id));
    json += '}';
    server.sendContent(json);
  }
  server.sendContent("]");
  server.sendContent("");
}

void sendRecipes() {
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "[");
  bool isFirst = true;
  for (uint8_t id = recipes::FIRST_ID; recipes::isOwn(id); id++) {
    const Recipe *recipe = recipes::find(id);
    if (!recipe) continue;
    String json = isFirst ? "" : ",";
    isFirst = false;
    json += "{\"id\":";
    json += String(id);
    json += ",\"name\":\"";
    json += recipe->name;  // cleaned by readName()
    json += "\",";
    json += layersOf(*recipe);
    json += '}';
    server.sendContent(json);
  }
  server.sendContent("]");
  server.sendContent("");
}

String listOf(const uint8_t *numbers, uint8_t count) {
  String json = "[";
  for (uint8_t i = 0; i < count; i++) {
    if (i) json += ',';
    json += String(numbers[i]);
  }
  return json + ']';
}

void sendGroups() {
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", String("{\"order\":") + listOf(groups::order().numbers, groups::order().count) + ",\"own\":[");
  bool isFirst = true;
  for (uint8_t number = groups::FIRST; groups::isOwn(number); number++) {
    const groups::Group *group = groups::find(number);
    if (!group) continue;
    String json = isFirst ? "" : ",";
    isFirst = false;
    json += "{\"id\":";
    json += String(number);
    json += ",\"name\":\"";
    json += group->name;  // cleaned by readName()
    json += "\",\"effects\":";
    json += listOf(group->effects, group->count);
    json += '}';
    server.sendContent(json);
  }
  server.sendContent("]}");
  server.sendContent("");
}

void sendError(const char *what) {
  server.send(400, "application/json", String("{\"error\":\"") + what + "\"}");
}

// The field "id"; 0 when it is absent or no number an effect or a group can have.
uint8_t idOf() {
  const long id = server.arg("id").toInt();
  return id > 0 && id <= 255 ? id : 0;
}

// Reads "name" of the request without anything that would have to be escaped in JSON.
void readName(char (&out)[Recipe::NAME_BYTES]) {
  const String name = server.arg("name");
  uint8_t used = 0;
  for (size_t i = 0; i < name.length() && used < Recipe::NAME_BYTES - 1; i++) {
    const char c = name[i];
    if (static_cast<uint8_t>(c) >= ' ' && c != '"' && c != '\\') out[used++] = c;
  }
  // Do not leave half of a multi-byte letter at the end.
  if (used == Recipe::NAME_BYTES - 1) {
    while (used && (out[used - 1] & 0xC0) == 0x80) used--;
    if (used && (out[used - 1] & 0x80)) used--;
  }
  out[used] = 0;
}

// Reads "name" and the layers "l0".."l2" of the request.
bool readRecipe(Recipe &recipe) {
  readName(recipe.name);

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
  const uint8_t id = garland::saveRecipe(idOf(), recipe);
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
  garland::removeRecipe(idOf());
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
    const size_t first = low < 0 && text[0] == '-' ? 1 : 0;
    if (text.length() == first || text.length() > 6) return false;
    for (size_t i = first; i < text.length(); i++) {
      if (text[i] < '0' || text[i] > '9') return false;
    }
    present = true;
    value = text.toInt();
    return value >= low && value <= high;
  }
};

// Reads one numeric field into a setting; the first bad one is remembered.
class SettingsReader {
 public:
  template <typename T>
  void number(const char *name, long low, long high, T &target) {
    Field field(name, low, high);
    if (!field.read()) {
      if (!wrong) wrong = name;
    } else if (field.present) {
      target = static_cast<T>(field.value);
    }
  }

  template <typename Read>
  void text(const char *name, Read read) {
    if (server.hasArg(name) && !read(server.arg(name)) && !wrong) wrong = name;
  }

  const char *wrong = nullptr;
};

bool readColor(const String &text, uint8_t *color) {
  if (text.length() != 6) return false;
  for (size_t i = 0; i < 6; i++) {
    if (!isxdigit(static_cast<unsigned char>(text[i]))) return false;
  }
  const uint32_t rgb = strtoul(text.c_str(), nullptr, 16);
  color[0] = rgb >> 16;
  color[1] = rgb >> 8;
  color[2] = rgb;
  return true;
}

// Calls take(number) for every number of "1,2,3"; false when the text is wrong or take() refuses.
template <typename Take>
bool readList(const String &text, Take take) {
  const char *at = text.c_str();
  while (*at) {
    char *end;
    if (*at < '0' || *at > '9') return false;
    const long number = strtol(at, &end, 10);
    if (number > 255 || (*end && *end != ',') || !take(static_cast<uint8_t>(number))) return false;
    at = *end ? end + 1 : end;
  }
  return true;
}

bool readFavorites(const String &text, Settings &s) {
  memset(s.favorites, 0, sizeof(s.favorites));
  memset(s.moreFavorites, 0, sizeof(s.moreFavorites));
  return readList(text, [&](uint8_t id) {
    s.setFavorite(id, true);
    return true;
  });
}

void saveGroup() {
  groups::Group group;
  readName(group.name);
  if (group.name[0] == 0) return sendError("name");
  const bool good = readList(server.arg("effects"), [&](uint8_t id) {
    return id != recipes::DRAFT_ID && effects::exists(id) && group.add(id);
  });
  if (!good) return sendError("effects");
  if (!groups::save(idOf(), group)) return sendError("full");
  sendGroups();
}

void removeGroup() {
  garland::removeGroup(idOf());
  sendGroups();
}

void arrangeGroups() {
  groups::Order order;
  if (!readList(server.arg("order"), [&](uint8_t number) { return order.add(number); })) return sendError("order");
  groups::setOrder(order);
  sendGroups();
}

void changeState() {
  Field on("on", 0, 1);
  Field mode("mode", 0, 255);
  Field autoplay("auto", 0, 1);
  Field sleep("sleep", 0, MAX_SLEEP_MINUTES);
  Settings next = garland::state();

  // Check everything first, so that a bad request changes nothing.
  for (Field *field : {&on, &mode, &autoplay, &sleep}) {
    if (!field->read()) return sendError(field->name);
  }
  if (mode.present && !effects::exists(mode.value)) return sendError("mode");

  SettingsReader read;
  read.number("sparkles", 0, 1, next.sparkles);
  read.number("speed", MIN_SPEED, MAX_SPEED, next.speed);
  read.number("brightness", 1, 100, next.brightness);
  read.number("count", MIN_LEDS, MAX_LEDS, next.ledCount);
  read.number("skipStart", 0, MAX_LEDS, next.skipStart);
  read.number("skipEnd", 0, MAX_LEDS, next.skipEnd);
  read.number("start", 0, static_cast<long>(WireStart::Count) - 1, next.start);
  read.number("turns", MIN_TURNS, MAX_TURNS, next.shape.turns);
  read.text("marks", [&](const String &text) { return next.shape.parseMarks(text.c_str()); });
  read.number("mirror", 0, 1, next.shape.mirrored);
  read.number("left", 0, Shape::ALL_ROUND, next.shape.left);
  read.number("right", 0, Shape::ALL_ROUND, next.shape.right);
  read.number("back", 0, 100, next.backLevel);
  read.number("wall", 0, 1, next.wallLight);
  read.text("wallColor", [&](const String &text) { return readColor(text, next.wallColor); });
  read.number("motion", 0, static_cast<long>(Motion::Count) - 1, next.motion);
  read.number("wipe", 0, static_cast<long>(Wipe::Count) - 1, next.wipe);
  read.number("wipeTime", 0, MAX_WIPE_TENTHS, next.wipeTenths);
  read.number("seconds", MIN_AUTOPLAY_SECONDS, MAX_AUTOPLAY_SECONDS, next.autoplaySeconds);
  read.text("favorites", [&](const String &text) { return readFavorites(text, next); });
  read.number("group", 0, groups::FIRST + groups::SLOTS - 1, next.playGroup);
  read.number("current", MIN_MILLIAMPS, MAX_MILLIAMPS, next.maxMilliamps);
  read.number("warmth", 0, 100, next.warmth);
  read.number("powerUp", 0, static_cast<long>(PowerUp::Count) - 1, next.powerUp);
  read.number("schedule", 0, 1, next.schedule);
  read.number("sunset", 0, 1, next.atSunset);
  read.number("onAt", 0, 24 * 60 - 1, next.onMinute);
  read.number("offAt", 0, 24 * 60 - 1, next.offMinute);
  read.number("lat", -900, 900, next.latitude);
  read.number("lon", -1800, 1800, next.longitude);
  read.text("tz", [&](const String &text) {
    if (text.length() >= sizeof(next.timezone)) return false;
    strcpy(next.timezone, text.c_str());
    return true;  // configure() checks the letters
  });
  read.number("newYear", 0, 1, next.newYear);
  read.text("sparkleColors", [&](const String &text) { return next.sparkleLook.parseColors(text.c_str()); });
  read.number("sparkleTime", MIN_SPARKLE_MS, MAX_SPARKLE_MS, next.sparkleLook.lastsMs);
  read.number("sparkleAmount", 1, 100, next.sparkleLook.amount);
  read.number("sparkleLevel", MIN_SPARKLE_LEVEL, 100, next.sparkleLook.level);
  if (read.wrong) return sendError(read.wrong);
  if (!garland::configure(next)) return sendError("settings");

  if (mode.present) garland::setMode(mode.value);
  if (autoplay.present) garland::setAutoplay(autoplay.value);
  if (on.present) garland::setPower(on.value);
  if (sleep.present) schedule::setSleep(sleep.value);
  sendState();
}

// what=solid with color, strings with size, string with size and number, film with size
// and step, levels, sides. Answers with the name of the wrong field, or with nullptr.
const char *showCalibration(const String &what) {
  using calibration::Picture;
  calibration::Test test;
  if (what == "solid") test.picture = Picture::Solid;
  else if (what == "strings") test.picture = Picture::Strings;
  else if (what == "string") test.picture = Picture::OneString;
  else if (what == "film") test.picture = Picture::Film;
  else if (what == "levels") test.picture = Picture::Levels;
  else if (what == "sides") test.picture = Picture::Sides;
  else return "what";

  Field size("size", calibration::MIN_SIZE, MAX_LEDS), number("number", 0, MAX_LEDS / calibration::MIN_SIZE - 1),
      step("step", calibration::MIN_STEP_MS, calibration::MAX_STEP_MS);
  for (Field *field : {&size, &number, &step}) {
    if (!field->read()) return field->name;
  }
  if (size.present) test.size = size.value;
  if (number.present) test.number = number.value;
  if (step.present) test.stepMs = step.value;
  if (server.hasArg("color")) {
    uint8_t color[3];
    if (!readColor(server.arg("color"), color)) return "color";
    test.color = CRGB(color[0], color[1], color[2]);
  }
  garland::showCalibration(test);
  return nullptr;
}

// Pictures for setting up: lamp=<number on the wire> with hints=<number,...>, or
// what=part | colors | white | countdown | off, or one of the calibration.
void changeShow() {
  if (server.hasArg("lamp")) {
    Field lamp("lamp", 0, MAX_LEDS - 1);
    if (!lamp.read()) return sendError("lamp");
    uint16_t hints[garland::MAX_HINTS];
    uint8_t count = 0;
    const String text = server.arg("hints");
    const char *at = text.c_str();
    while (*at && count < garland::MAX_HINTS) {
      char *end;
      hints[count++] = min<unsigned long>(strtoul(at, &end, 10), MAX_LEDS - 1);
      if (end == at || (*end && *end != ',')) return sendError("hints");
      at = *end ? end + 1 : end;
    }
    garland::showLamp(lamp.value, hints, count);
  } else {
    const String what = server.arg("what");
    if (what == "part") garland::showVisiblePart();
    else if (what == "colors") garland::showColors();
    else if (what == "white") garland::showWhite();
    else if (what == "countdown") garland::showCountdown();
    else if (what == "off") garland::endShow();
    else if (const char *wrong = showCalibration(what)) return sendError(wrong);
  }
  server.send(200, "application/json", "{}");
}

void receiveFirmware() {
  HTTPUpload &upload = server.upload();
  switch (upload.status) {
    case UPLOAD_FILE_START:
      firmware::start(server.header("X-Password"), server.header("X-Size").toInt());
      break;
    case UPLOAD_FILE_WRITE: firmware::write(upload.buf, upload.currentSize); break;
    case UPLOAD_FILE_ABORTED: firmware::finish(); break;
    default: break;
  }
}

void finishFirmware() {
  const char *problem = firmware::finish();
  if (problem) {
    server.send(strcmp(problem, "password") == 0 ? 403 : 400, "application/json",
                String("{\"error\":\"") + problem + "\"}");
    return;
  }
  server.send(200, "application/json", "{}");
  garland::goDark();
  updated = true;
}

void changePassword() {
  if (!firmware::setPassword(server.arg("old"), server.arg("new"))) return sendError("password");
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
  server.on("/api/groups", HTTP_GET, sendGroups);
  server.on("/api/groups", HTTP_POST, saveGroup);
  server.on("/api/groups/remove", HTTP_POST, removeGroup);
  server.on("/api/groups/order", HTTP_POST, arrangeGroups);
  server.on("/api/draft", HTTP_POST, showDraft);
  server.on("/api/show", HTTP_POST, changeShow);
  server.on("/api/password", HTTP_POST, changePassword);
  server.on("/api/update", HTTP_POST, finishFirmware, receiveFirmware);
  server.on("/api/wifi/forget", HTTP_POST, [] {
    server.send(200, "application/json", "{}");
    forgetRequested = true;
  });
  server.onNotFound([] { server.send(404, "text/plain", "Not found"); });
  static const char *HEADERS[] = {"X-Password", "X-Size"};
  server.collectHeaders(HEADERS, sizeof(HEADERS) / sizeof(HEADERS[0]));
  server.begin();
}

void tick() { server.handleClient(); }

bool wifiForgetRequested() { return forgetRequested; }

bool restartRequested() { return updated; }

}  // namespace web
