# Troubleshooting

Two quick checks tell most problems apart:

1. **Does the page open?** Then the board, its power and the Wi-Fi are fine, and the question is between the board and
   the lights.
2. ***Settings → Calibration → Cycle all colors.*** Red, green, blue and white in turn show whether data and power reach
   every light.

## Lights

| What you see | Reason | What to do |
|---|---|---|
| Nothing is lit, the page works | the lights have no 5 V, the grounds are not connected, or data goes to the wrong end | check plus and ground at the first light, then that the data wire goes to **DIN**, not DOUT. On USB alone the garland has no power, and that is as it should be |
| The first light flashes, colors are random | 3.3 V is not enough for the data wire | shorten it; add the resistor; add a 74AHCT125 level shifter |
| Red and green are swapped | the lights expect another order | `LED_COLOR_ORDER` in `src/config.h`, [how to find the right one](lights.md#check-every-color) |
| The far end is yellow or red on white | voltage drop | bring power to more points, [every 50 lights](hardware.md#feeding-the-garland) |
| Everything is dim | the current limit | *Power and color* says whether it is cutting the light. Raise it, if the supply allows |
| Part of the garland is dark | fewer lights set than there are, hidden ones, or a dead light | check *Lights* and *Hidden* in *Tree: front and back*; find the last working light with *Calibration*. The one after it, or the joint between them, is at fault |
| The picture runs the wrong way or looks torn | the sides changed: the garland was rewound or the tree turned | run [Set up the sides](getting-started.md#5-show-it-the-front-of-the-tree) again |
| The board restarts at bright effects | the supply sags | lower the limit, use thicker cables or a stronger supply |
| The blue LED on a D1 board flickers | it shares the pin with the garland | nothing, this is normal |

## Network and page

| What you see | Reason | What to do |
|---|---|---|
| No network *Girlyanda-Setup* | the garland is on the home network already, or is still trying to join it | wait half a minute after switching on; look for it in the router's list |
| The home network is not on the setup page | it is a 5 GHz one | switch on 2.4 GHz in the router |
| `girlyanda.local` does not open | some phones and routers do not pass such names on | use the IP address from the router's list, or from `pio device monitor` |
| *No connection, trying again…* | the phone left the network, or the garland lost power | the page recovers by itself |
| The page stands still for seconds, taps are lost | an ESP32 with version 2.5 or older: a silent connection of the browser blocked it for five seconds | update to 2.6 or newer |
| The tree does not dance to the music | the microphone is muted, or no music effect is on | [When it does not dance well](music.md#when-it-does-not-dance-well) |
| *The garland does not know the time yet* | no internet | schedule, sunset and countdown wait for it; the rest works |

## Updates

| What you see | Reason | What to do |
|---|---|---|
| *Password not accepted*, though it is right | less than 3 seconds since a wrong one | wait and try again |
| *This file does not fit* | built for the other board, or not `firmware.bin` | the page says which board it needs; `tools/update.sh` picks the right one |
| Forgotten password | | [erase over USB](getting-started.md#6-update-over-wi-fi). It takes all settings along, so save a backup first |
| The new version does not come online | | flash a working one over USB, with the 5 V supply disconnected |
| *No room left* when saving an effect | 32 are the most | delete one; its *Effect code* can be kept as text |
