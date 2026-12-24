# Development

- [Tools](#tools)
- [The simulator](#the-simulator)
- [After a change](#after-a-change)
- [Add a built-in effect](#add-a-built-in-effect)
- [Add a music effect](#add-a-music-effect)
- [Add a pattern to the builder](#add-a-pattern-to-the-builder)
- [Add a country](#add-a-country)
- [Words on the page](#words-on-the-page)
- [Add a setting](#add-a-setting)

---

## Tools

| | |
|---|---|
| `pio run` | builds the firmware for `default_envs`; `-e esp8266 -e esp32` builds both |
| `tools/update.sh [address]` | builds for the board on the other end and sends it over Wi-Fi |
| `tools/music/music.py [address]` | the [music](music.md) page: listens to the microphone and sends the loudness of 16 bands to the board |
| `tools/sim/build.sh <file>` | builds the firmware as a program for this computer |
| `tools/wasm/build.sh` | compiles the effects for the tree on the page and writes them into `web/index.html` |
| `tools/embed_page.py` | runs before every build: packs `web/index.html` into `src/web_page.h` |
| `tools/esp32_tools.py` | runs before an ESP32 build: adds a Python module its image tool needs |

`src/web_page.h` is generated and not in git.

**The page alone** needs no tools at all: edit `web/index.html` and open it in a browser. As a file it is a preview and
keeps everything in that browser. The [demo](https://nathantaco.github.io/christmas-lights-esp8266/web/) is this file from the
`main` branch, served by GitHub Pages; it follows every push within a few minutes. `.nojekyll` keeps GitHub from rebuilding the
rest of the repository as a site.

## The simulator

The real firmware on a computer: effects, settings, schedule and the web API, without a board. It needs `clang++` and
one finished `pio run`, which brings the FastLED sources.

```bash
sh tools/sim/build.sh .pio/garland-sim
GARLAND_FS=.pio/garland-fs .pio/garland-sim     # http://127.0.0.1:8266
```

| Variable | |
|---|---|
| `PORT` | another port |
| `GARLAND_FS` | folder that plays the flash memory, `garland-fs` by default |
| `GARLAND_TIME` | Unix time to start from: try the sunset or New Year's night without waiting for them |

```bash
# a minute and a half before midnight on December 31, 2026, in Riga;
# the time zone comes from your browser when it opens the page
GARLAND_TIME=1798754310 GARLAND_FS=.pio/garland-fs .pio/garland-sim
```

It is built with the address and undefined-behaviour sanitizers, so an overrun stops it with a report instead of
passing unnoticed. *Change Wi-Fi network* on the page ends the program.

Wi-Fi, the pins and the timing of the strip are not simulated. Music is: the simulator listens on UDP port 2812 of this
computer, so `python3 tools/music/music.py 127.0.0.1:8266` makes it dance. Chrome can play a file instead of a microphone:
`--use-fake-device-for-media-stream --use-file-for-fake-audio-capture=music.wav`.

## After a change

```mermaid
flowchart LR
    E["effects, patterns,<br/>geometry, sparkles"] --> W["tools/wasm/build.sh"] --> S["simulator"]
    C["other code"] --> S
    P["web/index.html"] --> B
    S --> B["build for<br/>both boards"] --> U["raise VERSION,<br/>tools/update.sh"]
```

Both boards: `pio run -e esp8266 -e esp32`. `VERSION` is in `src/firmware.h`.

Forgetting `tools/wasm/build.sh` breaks nothing, but the tree on the page then shows the old effect while the garland
plays the new one. It needs the Python package `ziglang` (`pip install ziglang`).

## Add a built-in effect

All in `src/effects.cpp`:

1. Write a function that draws one step into `l.px`. Anything it has to remember goes into `Layer`: during a transition
   two effects run at once.
2. Set its parameters in `prepare()`. `period` is the time between steps, a multiple of 10 ms.
3. Call it in `step()`.
4. Add a row to `LIST`: id, group (up to 18 characters), name (up to 23).
5. Add the Russian name to `RU` in `web/index.html` and rebuild the WebAssembly.

Ids have to stay below 42, where the countries begin, and **only 16 and 38 are free**. Beyond that, move
`presets::FIRST_ID`; favorites and backups refer to ids, so they will then point elsewhere.

An effect made of moving shapes is usually easier as a pattern of the builder.

## Add a music effect

1. A function in `src/music.cpp` that draws one frame from `level`, `peak`, `volume`, `bass()`, `treble()` and `hue`, which changes with
   every beat. Keep `GLOW` as the least light: a tree in a quiet moment is not black.
2. Its line in `render()` at the end of the file, and `COUNT` in `src/music.h`. The ids run from 90.
3. `LIST` in `src/effects.cpp`, in the same order. The Russian name goes into `RU` in `web/index.html`.
4. `EFFECTS` in `tools/music/index.html`, again in the same order, with its own `RU`.
5. Rebuild the WebAssembly.

## Add a pattern to the builder

1. `Pattern` in `src/recipe.h`: add it before `Count`. The order is stored in saved effects, so never insert in the middle.
2. `LayerPainter::paint()` in `src/recipe.cpp`: draw it from `tree.angle`, `tree.height` and `ms` alone.
3. `PATTERNS` in `web/index.html`, in the same order: its sliders, their limits and the starting values.
4. Rebuild the WebAssembly.

## Add a country

1. `COUNTRIES` in `src/presets.cpp`: the colors, top to bottom. A repeated color makes a wider stripe. The first text is for
   flags, the second for everything else.
2. `COUNTRIES` in `src/presets.h`: raise the number.
3. `LIST` in `src/effects.cpp`: one more `FLAG_EFFECTS` line, starting `PER_COUNTRY` higher than the last. Put it at the very
   end of the list: autoplay remembers a group by its number.
4. `CLOTH` in `web/index.html`: the little flag next to the name. Add the Russian name to `RU`.
5. Rebuild the WebAssembly.

There is room for **one more**: three countries take the ids up to 83, and music begins at 90; the strobes are far away, from 140. The build stops if any of them meet. The name can have up to
eight letters, because the whole `Countries/…` has to fit into 18.

Colors on a garland are not the colors of a screen: the light is brighter and paler. Dark ones have to be chosen by
eye, on the tree.

## Words on the page

The page is written in English; `RU` in `web/index.html` is a dictionary from those English texts to Russian ones.
`t('Goes out in {0} min', 5)` translates and fills in values. A text without a translation stays English. Change an English
text, and its key in `RU` has to change too.

There are two languages, and `t()` knows only these. A third one means turning `RU` into a set of dictionaries and adding
a button to the *Language* panel.

## Add a setting

1. A field **at the end** of `Settings` in `src/settings.h`, with a default. Records of older versions are shorter, and that is how
   they are recognized; so `load()` in `src/settings.cpp` has to learn the size of the previous record, the way it
   knows `SIZE_BEFORE_SPARKLES`.
2. Its limits in `isValid()`.
3. Reading and writing in `changeState()` and `sendState()` in `src/web.cpp`.
4. A field with `data-key` in a panel of `web/index.html`, a starting value in `local.state` for the preview, and its name in `KEPT`, or
   backups will leave it out.
5. A row in [the API](api.md#state).
