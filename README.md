# Garland

Firmware and a phone web app for a Christmas tree garland of up to 350 addressable lights, on an
ESP8266 or an ESP32. No cloud, no account, no app to install: the board serves its own page to any
browser in the home network.

![Five effects as the page draws them: Swaying rainbow, Bonfire, Snowfall, Carousel, Flag in the wind](docs/images/hero.webp)

**[Try it in your browser](https://nathantaco.github.io/christmas-lights-esp8266/web/)**: the real page with all the effects and the
builder, only without a garland on the other end.

The trees above are not a mock-up. The page runs the same effect code as the board, compiled to
WebAssembly, so the picture on the phone is what hangs in the room.

```
src/        the firmware: effects, builder, tree geometry, schedule, API
web/        the page, one HTML file; every build packs it into the firmware
tools/      update over Wi-Fi · music · desktop simulator · WebAssembly build
docs/       this documentation
platformio.ini   which board to build for, one line
```

## Documentation

| | |
|---|---|
| [Hardware](docs/hardware.md) | parts, wiring for both boards, how to feed 350 lights, cable cross-sections, fuses |
| [Setting up the lights](docs/lights.md) | number, colors, chip, current, finding a dead one, more than 350 |
| [Winding the tree](docs/winding.md) | from the top down or from the foot up, how many turns, where the cables, the board and the supply go |
| [Calibration](docs/calibration.md) | test pictures after winding: strings, levels, sides, a video of every light |
| [Getting started](docs/getting-started.md) | choose the board, flash it, join the Wi-Fi, show the garland where the front of the tree is |
| [Update over Wi-Fi](docs/getting-started.md#6-update-over-wi-fi) | new firmware without taking the board off the tree |
| [User guide](docs/user-guide.md) | every screen of the page and what each setting does |
| [Effects](docs/effects.md) | the full catalogue with pictures, and the builder for your own |
| [Music](docs/music.md) | the tree dances to what plays in the room, with the microphone of a computer |
| [Architecture](docs/architecture.md) | how a frame is made, how the garland knows where each light hangs, storage, network, updates |
| [HTTP API](docs/api.md) | every request, field and limit, with examples |
| [Development](docs/development.md) | the simulator, adding effects, countries and languages |
| [Troubleshooting](docs/troubleshooting.md) | symptom, reason, fix |

---

## What it does

<table>
<tr>
<td width="33%"><img src="docs/images/home.webp" alt="Home screen: the tree, quick buttons and favorite effects"></td>
<td width="33%"><img src="docs/images/builder.webp" alt="Effect builder: layers, patterns and colors"></td>
<td width="33%"><img src="docs/images/settings.webp" alt="Settings: eight sections with their current values"></td>
</tr>
<tr>
<td><b>Pick.</b> 57 built-in effects and 28 for the flags of Ukraine and Latvia, in groups that can be moved and groups of your own, with favorites, autoplay, speed and brightness.</td>
<td><b>Build.</b> Fourteen patterns, up to three layers and six colors each. The tree shows every change at once. 32 effects of your own are kept.</td>
<td><b>Set up.</b> The front of the tree, sparkles, schedule, New Year countdown, current limit, backup and updates.</td>
</tr>
</table>

- **It knows the tree.** A two-minute wizard finds the front, the back and the number of turns.
  Snow then falls down the branches, not along the wire, and the side facing the wall can be dimmed
  or used to light the wall.
- **It dances.** A computer in the room listens to the music, and the tree shows the [spectrum, the beat or the bass](docs/music.md).
  The board needs no microphone.
- **It keeps time.** On at sunset, off at night, a sleep timer, and a countdown on the tree in the
  last ten seconds of the year.
- **It survives.** Settings live in flash and are replaced only by a complete copy. Without Wi-Fi the
  lights go on, and the garland rejoins the network by itself.
- **It respects the power supply.** You enter a limit, and the firmware estimates every frame and
  dims it to stay below.
- **It [updates over Wi-Fi](docs/getting-started.md#6-update-over-wi-fi)**, behind a password, and refuses firmware built for the other board.

## The whole thing in one picture

```mermaid
flowchart LR
    phone["Phone or computer<br/>any browser"]
    ntp["Time servers"]
    ears["Computer with a microphone<br/>optional"]
    button["Push button<br/>optional"]

    subgraph board["ESP8266 or ESP32"]
        api["Web page and JSON API"]
        state["Current state<br/>and schedule"]
        engine["Effects<br/>+ tree geometry"]
        flash[("Flash<br/>settings, own effects")]
    end

    strip["350 × WS2812B<br/>on the tree"]
    psu["5 V supply"]

    phone <-->|"home Wi-Fi, HTTP"| api
    ntp -.->|"date and time"| state
    ears -.->|"loudness of 16 bands, UDP"| engine
    button --> state
    api --> state
    state <--> flash
    state --> engine
    engine -->|"one data wire"| strip
    psu ==> strip
    psu --> board
```

## Quick start

1. Wire it up: [Hardware](docs/hardware.md).
2. Pick the board in the first lines of `platformio.ini`:

   ```ini
   default_envs = esp8266   ; or esp32
   ```

3. Connect the board by USB, with the 5 V supply **disconnected**, and flash it:

   ```bash
   pio run -t upload
   ```

4. Join the Wi-Fi network `Girlyanda-Setup` (password `girlyanda`) and choose your home network.
5. Open **http://girlyanda.local**, or **http://girlyanda32.local** on an ESP32.

The long version, with pictures: [Getting started](docs/getting-started.md).

USB is needed only this once. Later versions go [over Wi-Fi](docs/getting-started.md#6-update-over-wi-fi): set a password on the page, then

```bash
tools/update.sh
```

**No board at hand?** Use the [demo](https://nathantaco.github.io/christmas-lights-esp8266/web/), or open
`web/index.html` in a browser.

## Status

| | |
|---|---|
| Version | 2.9 |
| ESP8266 | runs on a real tree with 350 lights at 30–32 frames a second |
| ESP32 | runs with 350 lights at about 60 frames a second |
| Languages of the page | English, Russian |
| Lights | WS2812B and other chips that FastLED drives over one wire, 10 to 350 |
