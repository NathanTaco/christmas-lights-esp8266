# Setting up the lights

Everything that depends on the lights themselves: how many there are, which chip is inside, in what order it takes the
colors, how much current it needs. Most of it is set on the page; the chip and the color order are two lines of code.

- [At a glance](#at-a-glance)
- [Number and place](#number-and-place)
- [Check every color](#check-every-color)
- [Find one light](#find-one-light)
- [Another chip](#another-chip)
- [Current](#current)
- [How the light looks](#how-the-light-looks)
- [More than 350 lights](#more-than-350-lights)

---

## At a glance

| What | Where | From the factory |
|---|---|---|
| Number of lights | page: *Tree: front and back → Lights* | 350 |
| Hidden ones at either end | page: *Tree: front and back* | 0 |
| Where the first light is | page: *Start of the garland*, or the wizard | at the top |
| Current limit | page: *Power and color* | 2000 mA |
| Brightness, warmth | page: the bar at the bottom, *Power and color* | 60 %, 0 % |
| Color order | `LED_COLOR_ORDER` in `src/config.h` | `RGB` |
| Chip | `LED_CHIPSET` in `src/config.h` | `WS2812B` |
| Most lights possible | `MAX_LEDS` in `src/config.h` | 350 |

What is on the page works at once. What is in `src/config.h` needs a build and an
[update](getting-started.md#6-update-over-wi-fi).

**A new garland, in this order:** number → colors → current → [winding](winding.md) →
[wizard](getting-started.md#5-show-it-the-front-of-the-tree).

## Number and place

<img src="images/panel-sides.webp" alt="Tree: front and back, with the fields Lights, Hidden at the start and Hidden at the end" width="300" align="right">

- **Lights** is everything on the wire, from the board to the very end, hidden ones included. Too few, and the end stays dark; too many,
  and effects run on past the end of the garland.
- **Several garlands in a row** count as one, if the DOUT of each goes to the DIN of the next.
- **Hidden at the start** and **at the end** are lights next to the board, inside the tree or left over. They stay dark, and
  effects are laid out over the others.
- **Start of the garland** says whether the light next to the board is at the top or at the foot.

Not sure how many there are? Enter 350 and use [One light](#find-one-light): the last number that lights up is the answer.

> [!NOTE]
> Changing any of these drops the front that the wizard found, because the lights have moved. Set them first, then run it.

<br clear="right">

## Check every color

*Settings → Calibration → Cycle all colors* shows red, green, blue and white, a second and a half each.

![The tree in red, green, blue and white](images/light-colors.webp)

White tells where the round begins: the color right after it should be red. If the colors come in another order, the chip
expects them differently. **Write down the first letters of what you see after white; that is the setting:**

| You see after white | `LED_COLOR_ORDER` |
|---|---|
| red, green, blue | `RGB`, nothing to change |
| green, red, blue | `GRB`, usual for strips |
| red, blue, green | `RBG` |
| green, blue, red | `GBR` |
| blue, red, green | `BRG` |
| blue, green, red | `BGR` |

```cpp
constexpr EOrder LED_COLOR_ORDER = GRB;   // src/config.h
```

This works while the firmware is still set to `RGB`. After a change look again: now it has to be red, green, blue.

**White that is yellow or pink at the far end** is not a matter of settings. The end gets too little voltage: bring
[power](hardware.md#feeding-the-garland) closer.

## Find one light

<img src="images/light-one.webp" alt="One lit lamp on a dark tree" width="200" align="right">

*Settings → Calibration → One light.* Type a number or walk with the arrows; hold one to run. Number 1 is the light next to the board. It works even when the
garland is off, and always at full light.

- **Dead from some light on?** The last working one, the one after it, or the joint between them is at fault: each light passes the
  data on to the next.
- **A single dark one, the rest fine?** That light is broken inside but still passes the data on. It can stay.
- **Where does a power cable go?** Light 51, 101, 151, and so on. *Strings* on the same screen shows [all of them at once](calibration.md#strings).

<br clear="right">

## Another chip

```cpp
#define LED_CHIPSET WS2812B   // src/config.h
```

| | |
|---|---|
| **Works with no other changes** | chips with one data wire that FastLED knows: `WS2812B`, `WS2812`, `WS2811`, `WS2813`, `SK6812`, `SM16703`, `UCS1903`, `TM1809`, `PL9823` and others |
| **Does not work** | chips with a separate clock wire (APA102, SK9822, WS2801): only one data pin is wired in the code |
| **Does not work** | lights with a fourth, white LED (RGBW): the colors shift from light to light |
| **12 V garlands** | not tried. The data is the same, but the 12 V must never reach the board, and the current estimate below is made for 5 V |

If several lights change together, one chip drives a group of them, often three. Enter the number of **chips** as *Lights*.

Tried on a tree: WS2812B. WS2811, SK6812 and SM16703 have only been compiled. The [simulator](development.md#the-simulator) knows
`WS2812B` alone.

## Current

The firmware does not measure the current, it estimates it from the colors: **43 mA for a light at full white**, 1 mA for a dark one.
Real lights differ, and a WS2812B may take up to 60 mA. Then the garland draws up to 1.4 times what is written in the limit.

So the limit depends on the lights as well as on the supply. 15 % of the supply is kept in reserve here:

| Your lights at full white | 10 A supply | 15 A supply | 20 A supply |
|---|---:|---:|---:|
| up to 43 mA, about 2 A per 50 | 8500 | 12700 | 17000 |
| 50 mA, 2.5 A per 50 | 7300 | 11000 | 14600 |
| 60 mA, 3 A per 50, **or unknown** | **6100** | **9100** | **12200** |

> limit = supply × 0.85 × 43 ÷ (current of one light), and never more than supply × 0.85

By the same estimate 350 lights never pass 15 A, so for them any limit from 15000 mA up is no limit at all.

**To find out what yours take**, put an ammeter for 10 A of direct current into the plus wire and:

1. Set *Lights* to 50, *Current limit* to 3000, brightness to 100 % and *Warmer white* to 0.
2. Switch the garland off and note the current. That is the board and the lights at rest.
3. *Power and color → Show white on the tree*, and note it again.
4. The difference divided by 50 is the current of one light.
5. Put *Lights* and the limit back.

Do it before the wizard, or run the wizard again: step 1 drops the front.

## How the light looks

| | |
|---|---|
| **Brightness** | in even steps for the eye: 50 % is a quarter of the light, and of the current |
| **Warmer white** | takes blue and some green out of every color. All the way up, white is about the color of a candle |
| **Brightness of the back** | dims what faces the wall and leaves more current for the front |
| **The faint blue between the lights** | built-in effects never go quite dark, unlit lights glow like a night sky. For real black set `NIGHT_BLUE_BACKGROUND` to `false` in `src/config.h` |

## More than 350 lights

350 is the size of this garland, not the end of what the chip can do. To raise it to 500, for example:

1. `MAX_LEDS = 500` in `src/config.h`.
2. In `web/index.html`: `const MAX_LEDS = 500`, `max="350"` in two fields, `max="340"` in two more, and the words *10 to 350*, in the
   Russian dictionary too.
3. `tools/wasm/build.sh`, so that the tree on the page has them as well. Then build and update.

Every light costs 15 bytes of memory, and time: they all get their colors one after another.

| Lights | Frames a second, ESP8266 | ESP32 |
|---:|---:|---:|
| up to 170 | about 60 | about 60 |
| 350 | 32 | about 60 |
| 500 | 22 | 50 |
| 700 | 16 | 35 |
| 1000 | 11 | 25 |

Below about 20 frames fast effects look choppy. All effects have been run with 500 lights in the simulator; a real board has not been
tried with more than 350, so the rows below that are calculated.
