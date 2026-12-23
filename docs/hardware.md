# Hardware

What to buy, how to connect it, and how to bring enough current to 350 lights without dim ends or
hot wires.

- [Parts](#parts)
- [Wiring](#wiring)
- [Feeding the garland](#feeding-the-garland)
- [Safety](#safety)

---

## Parts

| Part | Notes |
|---|---|
| Board | ESP8266 (NodeMCU, D1 with an ESP-12F, Wemos D1 mini) or ESP32 (NodeMCU ESP32, DevKit) |
| Lights | WS2812B, 5 V, up to 350 on one wire |
| Power supply | 5 V. For full white on 350 lights 21 A; with the limit in the settings much less will do, see below |
| Resistor | 220–470 Ω, in the data wire next to the first light |
| Cable | two-core, 0.75–1.5 mm², one piece per 50 lights |
| Fuses | 5 A, one per cable |
| Button | any push button, optional |

**ESP8266 or ESP32?** The firmware is the same. The ESP32 has more room to grow: a second core, four
times the memory, and hardware that feeds the strip on its own. That makes about 60 frames a second with
350 lights, where the ESP8266 makes 32. Both have been run with this garland.

## Wiring

| Garland and supply | ESP8266 | ESP32 |
|---|---|---|
| DIN of the first light, through the resistor | **D5** (GPIO14) | **D13** (GPIO13) |
| GND of the supply and of the garland | GND | GND |
| +5 V of the supply | **5V** on D1 boards, VIN on a NodeMCU | **VIN** |
| Button to GND, optional | D6 (GPIO12) | D27 (GPIO27) |

The numbers are set at the top of `src/config.h`. None of these pins affects how the chip boots.

### ESP8266

![Wiring of the ESP8266: supply to the 5V and GND pins and to the garland, D5 through a resistor to DIN, D6 to a button](images/wiring-esp8266.svg)

> [!WARNING]
> On boards shaped like an Arduino Uno (D1), feed 5 V into the pin marked **5V**, not into VIN or the
> round socket. Those two lead to a step-down converter that needs 9–12 V. A narrow NodeMCU has no 5V
> pin; there the supply goes to VIN.

On a D1 board the blue LED shares its pin with the garland (D5 is also D13) and flickers while it
runs. That is normal.

### ESP32

![Wiring of the ESP32: supply to VIN and GND and to the garland, D13 through a resistor to DIN, D27 to a button](images/wiring-esp32.svg)

> [!WARNING]
> Opposite VIN, at the other corner, is **3V3**. 5 V there destroys the chip.

**What the manual of your board says about VIN.** Some makers allow only 6–12 V there and 5 V only through the USB
socket; the [Joy-IT NodeMCU ESP32 USB-C](https://www.joy-it.net) is one of them. Such boards usually have a 1117 regulator
that makes 3.3 V out of about 4.5 V and more, so 5 V on VIN normally works too, but the maker does not promise it. If the
board restarts when the garland is bright, measure between VIN and GND: below 4.8 V the wires lose too much. Or
feed 5 V from the supply into the USB socket instead, and leave VIN empty.

### The data wire

- The first light is the one wired to the board. It may hang at the top or at the foot; the page asks. At the foot is
  easier, [even when you wind from the top](winding.md#from-the-top-down).
- Keep the wire short. The board sends 3.3 V, and the lights expect nearly 5 V. If the first light
  flashes or the colors are random, shorten the wire or add a **74AHCT125** level shifter.
- The ground of the board and the ground of the garland must be connected, even when the board has a
  supply of its own. Data is measured against ground.

---

## Feeding the garland

A WS2812B takes up to 60 mA at full white, so 50 lights take up to **3 A** and 350 take up to **21 A**.
The thin wires inside the garland cannot carry that: the voltage drops along the way, blue goes first,
then green, and the far end turns yellow and red.

So bring power to every 50 lights. Where those points end up on the tree: [Winding the tree](winding.md#where-the-power-goes).

![Power diagram: a 5 V 20 A supply, two buses, and seven pairs of wires with 5 A fuses, one for each section of 50 lights](images/power.svg)

### Cross-section of the cables

Heat is not the problem at these currents, the voltage drop is. Up to about **0.3 V** nobody notices.
The table is for the worst case, 3 A in one cable; plus and ground are both counted.

| Length from the supply | 0.5 mm² | 0.75 mm² | 1.0 mm² | 1.5 mm² |
|---|---:|---:|---:|---:|
| 1 m | 0.21 V | 0.14 V | 0.11 V | 0.07 V |
| 2 m | 0.42 V | **0.28 V** | 0.21 V | 0.14 V |
| 3 m | 0.63 V | 0.42 V | **0.32 V** | 0.21 V |
| 4 m | 0.84 V | 0.56 V | 0.42 V | **0.28 V** |
| 5 m | 1.05 V | 0.70 V | 0.53 V | 0.35 V |

In short: 0.75 mm² up to 2 m, 1.0 mm² up to 3 m, 1.5 mm² up to 4 m. At 2 A per section, a more usual
load, every number is a third lower and 0.75 mm² is enough for 3 m.

> Drop = 2 × 0.0175 × length × current ÷ cross-section, in volts, metres, amperes and mm².

**One thick bus along the tree** instead of seven cables also works, but it carries the whole current.
Take at least 2.5 mm², with 0.75 mm² branches, and keep the supply within a metre: at 14 A every metre
before the tree costs 0.2 V.

**Several supplies.** Connect all grounds. Cut the plus wire between the parts that belong to
different supplies; with a single supply leave it whole.

### The current limit

The firmware adds up what each frame would take and dims it when the sum would pass the limit in
*Settings → Power and color*. A new garland starts at **2 A**, which suits almost any supply and looks dim.

It is an estimate with 43 mA for a light at full white, and some lights take 60. If you do not know yours, enter **60 % of
what the supply gives**: 12000 mA for a 20 A one. The full table, and how to measure your lights:
[Setting up the lights](lights.md#current).

The limit covers the garland as a whole. A single bright section may still draw its 3 A while the rest
is dark, which is why the cables above are chosen for 3 A.

---

## Safety

- **Never connect USB and the 5 V supply at the same time.** The garland could draw its current
  through the port of the computer.
- **Do not feed the garland through the board.** Plus and ground go to the lights straight from the
  supply.
- **Put a fuse into the plus of every cable, at the supply.** A 20 A supply does not notice a short
  circuit in a thin wire; the wire does, and it lies on a tree.
- Switch the supply off before touching the wires.
