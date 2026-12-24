# Architecture

How the garland works inside, and why it is built this way. Paths are relative to the repository.

1. [Modules](#modules)
2. [From a tap to the light](#from-a-tap-to-the-light)
3. [One frame](#one-frame)
4. [Where every light hangs](#where-every-light-hangs)
5. [Effects](#effects)
6. [Brightness and current](#brightness-and-current)
7. [Storage](#storage)
8. [Network and time](#network-and-time)
9. [Updates over Wi-Fi](#updates-over-wi-fi)
10. [The page](#the-page)
11. [Two boards, one firmware](#two-boards-one-firmware)
12. [What is protected and what is not](#what-is-protected-and-what-is-not)

---

## Modules

```mermaid
flowchart TB
    main["main.cpp<br/>button, main loop"]
    network["network.cpp<br/>Wi-Fi, setup page"]
    web["web.cpp<br/>page and JSON API"]
    firmware["firmware.cpp<br/>updates, password"]
    garland["garland.cpp<br/>what is lit right now"]
    schedule["schedule.cpp<br/>on, off, sleep timer"]
    clock["clock.cpp<br/>time, sunset"]
    newyear["newyear.cpp<br/>countdown"]
    calibration["calibration.cpp<br/>test pictures"]
    effects["effects.cpp<br/>built-in effects, speed,<br/>transitions, sparkles"]
    recipes["recipes.cpp, presets.cpp, groups.cpp<br/>own effects, countries, strobes, groups"]
    recipe["recipe.cpp<br/>patterns of the builder"]
    music["music.cpp<br/>effects that listen"]
    geometry["geometry.cpp, shape.h<br/>place of every light"]
    settings["settings.cpp"]
    store["store.cpp<br/>records in flash"]
    leds["FastLED → strip"]

    main --> network & garland
    network --> web
    network -->|sound| music
    web --> garland & firmware
    schedule <--> garland
    schedule --> clock
    garland --> newyear & calibration & effects & settings
    newyear --> recipe
    calibration --> geometry
    effects --> geometry & recipes & music
    music --> geometry
    recipes --> recipe
    recipe --> geometry
    settings & recipes & firmware --> store
    garland --> leds
```

**Only `garland.cpp` changes the lights.** The browser, the button and the timetable all go through it, so they
always agree on the current state, and there is one place that decides what is shown.

`loop()` calls three `tick()` functions, each does a small piece of work and returns, so the lights go on while the
Wi-Fi is being searched for. Two things do hold the loop up, because the web server handles them in one go: sending the
page, which takes about a second, and receiving new firmware. The picture stands still until they are done.

## From a tap to the light

```mermaid
sequenceDiagram
    actor You
    participant Page
    participant API as web.cpp
    participant G as garland.cpp
    participant Strip
    participant Flash

    You->>Page: holds + next to the brightness
    Page->>Page: shows the new value at once
    Page->>API: POST /api/state brightness=62
    API->>API: checks every field first
    API->>G: configure(...)
    G-->>API: accepted
    API-->>Page: the whole state
    G->>Strip: next frame, at most 31 ms later
    Note over Page,API: Newer values wait here<br/>and replace each other
    Note over G,Flash: 4 s after the last change
    G->>Flash: one write
```

- **One request at a time.** While one is under way, newer values replace older ones on the phone, so
  holding a button never floods the chip. A lost request is sent again, up to three times in all.
- **All or nothing.** The request is checked in full before anything is applied. One bad field, and nothing
  changes.
- **One write instead of dozens.** Flash wears out; saving waits until nothing has changed for a while.

---

## One frame

![Timeline: 20 ms for the effect, the page and Wi-Fi, 10.5 ms for sending the colors, 31 ms in all](images/frame.svg)

A WS2812B has no clock wire; a bit is told by the length of a pulse. On the ESP8266 the processor makes those pulses
itself, with interrupts switched off, 30 µs per light. An interrupt in the middle would shift every color after
it. So 350 lights leave the Wi-Fi without the processor for 10.5 ms, and the frame rate is chosen to keep at
least two thirds of the time free: 90 µs per light, which makes about 32 frames a second for 350 lights and
never more than about 60.

On the ESP32 separate hardware sends the colors, and Wi-Fi goes on working meanwhile. 40 µs per light are enough there, so
350 lights get about 60 frames a second. Both numbers are `FRAME_US_PER_LED` in `src/config.h`. The strip itself takes
30 µs per light on any board, so 350 lights can never have more than about 95.

What is drawn in a frame, first match wins:

```mermaid
flowchart TB
    A{"Setup picture<br/>asked for?"} -->|yes| P["lamp, front, white,<br/>rehearsal"]
    A -->|no| B{"Switched off?"}
    B -->|yes| K["black, every frame"]
    B -->|no| C{"New Year<br/>countdown?"}
    C -->|yes| N["gold, numbers,<br/>fireworks"]
    C -->|no| E["effect or two of them<br/>during a transition"]
    E --> S["+ sparkles"] --> D["back dimmed<br/>or wall light"]
    D & N & P --> T["warmth, brightness"] --> W["order on the wire,<br/>hidden lights dark"] --> L["current limit,<br/>strip"]
```

- **Setup pictures** end by themselves 90 seconds after the browser goes silent, so a phone that fell asleep in the
  middle of the wizard does not leave the tree with a single lamp. That lamp skips the brightness setting: it
  has to be found in daylight.
- **Black is sent again and again.** The lights keep the last color they received, and FastLED gives up on a
  frame whose timing was disturbed. Right after a web request that is the rule: on the board the first black frame was
  lost 15 times out of 15, and the garland froze instead of going out.

## Where every light hangs

![Side view: height from 0 at the top to 255 at the foot. Top view: angle, 0 in front, 64 on the right, 128 behind](images/geometry.svg)

The garland is a spiral on a cone. Every light gets three numbers (`Geometry` in `src/geometry.h`), and patterns are
drawn in these coordinates instead of along the wire:

| | |
|---|---|
| `height` | 0 at the top, 255 at the foot |
| `angle` | around the trunk, 256 is a full turn, 0 faces the viewers, 64 is on their right |
| `front` | 255 visible, 0 behind the tree, soft in between |

**Without the wizard** only the number of turns is known. The code walks down a cone and lays the lights at equal
steps of wire along an even spiral.

**With the wizard** there are *marks*: lights that face the viewer, each with the number of its turn. A turn is
as long as the tree is wide there, so the wire used up grows as the square of the turns:

> lights passed ∝ (turns from the tip)²

Two distant marks are enough to find how far away the tip is. Between marks the square is interpolated, so an
uneven winding is followed as well. The number of turns comes out by itself.

The wire may start at the top or at the foot, run left or right, and have hidden ends. All of that is settled in two
places, `Geometry::wind()` and `onWire()` in `garland.cpp`; effects always count from the top.

## Effects

There are two main kinds, and both draw into the same buffer.

| | Built-in, ids 0–41 | Builder, countries and strobes, from id 42 |
|---|---|---|
| Code | `effects.cpp` | `recipe.cpp` |
| Works in | steps, each changing the previous picture | the clock alone, no memory between frames |
| Direction | down, up, or in turns | set per layer |
| Stored as | a row in a table | text of about 50 characters per layer |

Ids 42–69 are the two countries, 90–94 [listen to music](music.md#how-it-works), 99 is the draft being edited, 100–131 are the 32 effects
of your own, 140–151 the strobes.

**Speed is a clock.** Effects do not know about the setting. They read an animation clock that runs from 0.2 to 5
times as fast as real time, in ticks of 10 ms. If a frame takes too long, the clock slows down rather than
falling behind.

**A transition is two effects at once.** Everything an effect changes lives in its own `Layer`, so the old and
the new one run side by side while the edge between them moves.

**A strobe counts in frames.** By the clock alone a flash of 20 ms would be seen in one frame or in two, that is now dim, now bright. So the
painter is told how long the last frame and the usual one took: every flash is shown in at least one frame, short ones always in the
same number, and one frame before the next flash is dark. That also sets the limit, 25 flashes a second at 60 frames, about 14 at 32.

**Randomness without memory.** Snowflakes, bursts and sparkles are placed by `scatter(a, b, salt)`: the same numbers
always give the same result. A flake is described by its number and the number of its flight, and nothing about
it has to be stored.

## Brightness and current

**The percentage is meant for the eye.** Half the light looks much brighter than half, so the percentage is squared:
50 % sends a quarter of the light.

**Dimmed colors do not jump.** At low brightness a channel has only a few levels left, and lights fading together
would all step at the same moment. Each light rounds at a threshold of its own, spread by the golden ratio,
so the steps scatter and the whole looks smooth.

**The current limit is worked out, not measured.** FastLED adds up what the frame would take at 5 V, 43 mA for a light at full
white, and scales it down when the sum is over the limit. Lights that take more [need a lower limit](lights.md#current). `allowed` in the [state](api.md#state) is the percentage that gets through.

## Storage

Four small records on LittleFS, each with a checksum:

| File | What |
|---|---|
| `/settings2.bin` | all settings and the chosen effect |
| `/recipes2.bin` | the 32 own effects. Without it `/recipes1.bin` of versions before 2.9 is read |
| `/groups1.bin` | groups of your own and the order of all groups |
| `/password1.bin` | hash of the update password |

A record is written to `/new.tmp` and renamed over the old one only when complete. **A power cut at any moment leaves
either the old record or the new one**, never half of one.

**Settings only grow at the end.** A shorter record from an older version is still read, and the new fields keep their
defaults. A `static_assert` stops the build if somebody inserts a field in the middle. Values out of range lead
to the defaults rather than to a garland that does not start.

Not everything is stored: autoplay does not write its current effect, or it would wear the flash out, and a draft
disappears with the power on purpose.

---

## Network and time

The states of the connection are drawn in [Getting started](getting-started.md#3-join-the-wi-fi). The setup page is
made by WiFiManager in its non-blocking mode.

**Silent connections wait aside.** Browsers open spare connections and say nothing on them. The web server of the ESP32
core waits five seconds for each and serves nobody else meanwhile, long enough for a phone to give up on a tap. `HttpServer`
in `src/http_server.h` keeps up to five of them aside and answers whoever has asked for something. Measured with three silent
connections open: more than 12 s before, 0.1 s now. The ESP8266 core does this by itself.

**Time comes from the internet** (`pool.ntp.org`, `time.google.com`). Until it is known, everything that needs it simply does
not happen. The board has no idea where it is, so the phone tells it: every visit to the page sends
the time zone, and the first one the coordinates of the city, when the zone gives them away. Sunset is computed on the
board from the date and the coordinates, to within a minute or two.

```mermaid
flowchart LR
    Z["Time zone and place<br/>from the phone"] --> C
    N["Time servers"] --> C["clock.cpp"]
    C -->|"sunset, or the set time"| ON["on"]
    C -->|"set time"| OFF["off"]
    C -->|"December 31, 23:59"| NY["countdown"]
    T["Sleep timer"] --> OFF
```

## Updates over Wi-Fi

```mermaid
sequenceDiagram
    participant C as Browser or update.sh
    participant W as web.cpp
    participant F as firmware.cpp
    participant M as Spare half of the flash

    C->>W: POST /api/update, X-Password, X-Size, file
    W->>F: start(password, size)
    alt wrong password
        F-->>C: 403, and a pause of 3 s
    else right
        loop piece by piece
            W->>F: write(piece)
            F->>F: first piece: firmware for this chip?
            F->>M: store
        end
        W->>F: finish()
        F->>F: complete?
        alt cut short, damaged or foreign
            F-->>C: 400, the old version stays
        else complete
            F-->>C: 200
            F->>F: lights off, restart into the new version
        end
    end
```

**The other board's firmware is refused.** Files for both chips begin with the same byte, and the wrong one would leave the
board dead until the next USB cable. They differ in the address the program starts at, `0x401…` on the ESP8266 and
`0x400…` on the ESP32, and that is checked before the first write.

## The page

One file, `web/index.html`, without a framework. Every build compresses it to about 97 KB and puts it into the firmware. The only
thing it asks the internet for is two fonts from Google Fonts, and it does not wait for them: in a home network without
internet the page opens just as fast, in the font of the phone.

**The tree runs the real code.** `tools/wasm/build.sh` compiles the effects, the geometry and the builder to WebAssembly and
writes the result into the page. The picture therefore costs the board nothing: the phone computes it.
It shows the same effect, not the same moment; the two clocks are not synchronized.

**Made for a phone in one hand.** Speed and brightness are buttons, because iOS takes a sideways swipe at the bottom of the
screen for its own. The height of the tree is measured once: the bars of a phone's browser come and go while scrolling, and with
them the whole page used to jump.

**Opened as a file, it is a preview.** The build marks the page that goes into the firmware. Without that mark all
requests are answered inside the page and kept in the browser.

## Two boards, one firmware

`default_envs` in `platformio.ini` picks the board, `src/config.h` its pins and network name. The few places that differ are
behind `#if defined(ESP32)`.

| | ESP8266 | ESP32 |
|---|---|---|
| Strip output | by the processor, interrupts off | by the RMT hardware, with a buffer of four memory blocks |
| Program, version 2.9 | 580 KB of 1044 KB, 56 % | 1131 KB of 1966 KB, 58 % |
| Memory taken at build time | 49 of 82 KB, 59 % | 63 of 328 KB, 19 % |
| Why that program limit | the chip maps 1 MB of flash at a time, however large it is | two copies side by side in the partition table |
| Tested | on the tree: 350 lights, 30–32 frames a second, 29–30 KB of memory free | 350 lights, about 60 frames a second, 216 KB of memory free |

Space is tight on the ESP8266, so names, palettes and samples stay in flash and are copied out one at a time, and long
answers of the API are sent piece by piece.

## What is protected and what is not

The garland is meant for a home network you trust.

| | |
|---|---|
| New firmware | needs the password. The board keeps only a salted SHA-256 hash; a wrong try costs a pause of 3 seconds |
| Everything else | open to anyone in the same network: lights, settings, own effects, sound, *Change Wi-Fi network* |
| The music page | answers only this computer, and only its own page: other sites open in the same browser cannot use it |
| Traffic | plain HTTP. The update password is readable to anyone who can listen in on the network |
| Setup network | its password is in `src/config.h` and in this documentation. Change it there if it matters |

> [!WARNING]
> Do not forward a port of the router to the garland. It has no login, and `/api/state` tells the approximate location
> used for the sunset.
