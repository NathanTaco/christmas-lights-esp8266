# HTTP API

The page uses nothing but this API, so anything that can send a web request can control the garland: a shortcut on the
phone, a home automation system, a shell script.

- [Conventions](#conventions)
- [State](#state)
- [Effects](#effects)
- [Groups](#groups)
- [Layer format](#layer-format)
- [Setup pictures](#setup-pictures)
- [Sound](#sound)
- [Service](#service)
- [Recipes for the shell](#recipes-for-the-shell)

---

## Conventions

- Base address: `http://girlyanda.local`, on an ESP32 `http://girlyanda32.local`, or the IP address.
- **Requests** are ordinary form fields (`application/x-www-form-urlencoded`). **Answers** are JSON.
- Yes and no are `1` and `0` in requests.
- A request is checked in full first. If one field is wrong, nothing changes and the answer is **400** with the name of
  that field:

  ```json
  {"error":"brightness"}
  ```

- There is no login. Only new firmware needs a password. See
  [What is protected](architecture.md#what-is-protected-and-what-is-not).
- The board serves one client at a time. Wait for an answer before sending the next request.

| Request | What it does |
|---|---|
| `GET /` | the page |
| `GET /api/state` | current state |
| `POST /api/state` | change any part of it; answers with the new state |
| `GET /api/effects` | built-in and country effects |
| `GET /api/recipes` | own effects |
| `POST /api/recipes` | save an own effect and play it |
| `POST /api/recipes/remove` | delete one |
| `GET /api/groups` | own groups and the order of all groups |
| `POST /api/groups` | save an own group |
| `POST /api/groups/remove` | delete one |
| `POST /api/groups/order` | arrange the groups on the page |
| `POST /api/draft` | show layers on the tree without saving |
| `POST /api/show` | setup pictures |
| `POST /api/password` | set the update password |
| `POST /api/update` | new firmware |
| `POST /api/wifi/forget` | forget the Wi-Fi network and restart into the setup page |

---

## State

`GET /api/state` returns everything below. `POST /api/state` takes any of the fields that have a range.

### What is on

| Field | Range | Meaning |
|---|---|---|
| `on` | 0, 1 | power |
| `mode` | id | effect; choosing one stops autoplay |
| `auto` | 0, 1 | autoplay |
| `group` | 0–112 | autoplay stays in this [group](#groups) |
| `speed` | 20–500 | percent |
| `brightness` | 1–100 | percent, as the eye sees it |
| `sparkles` | 0, 1 | |
| `sleep` | 0–720 | minutes until it goes out, 0 cancels |

### Show

| Field | Range | Meaning |
|---|---|---|
| `motion` | 0–2 | built-in effects move down, up, both in turns |
| `wipe` | 0–3 | transition: top to bottom, around the tree, dissolve, curtain |
| `wipeTime` | 0–150 | its length in autoplay, tenths of a second |
| `seconds` | 5–3600 | time for one effect in autoplay |
| `favorites` | `25,39,100` | effect ids; an empty value clears the list |
| `sparkleColors` | `ffffff,9fd8ff` | one to six colors |
| `sparkleTime` | 30–3000 | milliseconds |
| `sparkleAmount` | 1–100 | lights at once, in steps of 0.2 % |
| `sparkleLevel` | 5–100 | percent |

### Garland and tree

| Field | Range | Meaning |
|---|---|---|
| `count` | 10–350 | lights on the wire |
| `skipStart`, `skipEnd` | 0–350 | hidden ones; at least 10 must remain |
| `start` | 0, 1 | the wire begins at the top, at the foot |
| `turns` | 3–40 | used while there are fewer than two marks |
| `marks` | `39:0,126:4` | lights facing the viewers, `light:turn`, both growing, counted from the top; up to 16 |
| `mirror` | 0, 1 | going down, the wire runs to the left in front |
| `left`, `right` | 0–128 | how far the visible part reaches from the front, 256 is a full turn |
| `back` | 0–100 | brightness behind the tree, percent |
| `wall`, `wallColor` | 0, 1 · `ff8c28` | a steady color behind the tree instead of the effect |

A change of `count`, `skipStart`, `skipEnd` or `start` drops the marks unless new ones come in the same request.

### Power and time

| Field | Range | Meaning |
|---|---|---|
| `current` | 300–20000 | current limit, mA |
| `warmth` | 0–100 | warmer white, percent |
| `powerUp` | 0–2 | when power returns: as before, on, off |
| `schedule` | 0, 1 | on and off by the clock |
| `sunset` | 0, 1 | switch on at sunset instead of `onAt` |
| `onAt`, `offAt` | 0–1439 | minute of the day |
| `lat`, `lon` | −900…900, −1800…1800 | tenths of a degree |
| `tz` | up to 47 characters | time zone in POSIX form, `EET-2EEST,M3.5.0/3,M10.5.0/4` |
| `newYear` | 0, 1 | countdown |

### Reported only

| Field | Meaning |
|---|---|
| `windings` | turns the garland counts with right now |
| `now` | its time, minute of the day; −1 while unknown |
| `onToday` | minute it comes on today; −1 while unknown |
| `allowed` | percent of the wanted light that the current limit lets through |
| `music` | whether somebody is sending [sound](#sound) right now |
| `password` | whether an update password is set |
| `version`, `board` | `"2.9"`, `"esp8266"` or `"esp32"` |
| `heap`, `fps` | free memory in bytes, frames per second |

---

## Effects

`GET /api/effects`, in the order of the page. Those made of layers also have `layers`:

```json
[
  {"id": 1, "group": "Rainbow", "name": "Swaying rainbow"},
  {"id": 42, "group": "Countries/Ukraine", "name": "Flag in the wind",
   "layers": ["11,0,15,50,2,100,45,0040ff,ffaa00"]}
]
```

`GET /api/recipes` returns own effects in the same form, without `group`.

`POST /api/recipes` saves one and plays it:

| Field | |
|---|---|
| `name` | up to 48 bytes, that is 48 Latin or 24 Cyrillic letters |
| `l0`, `l1`, `l2` | the layers; at least `l0` |
| `id` | the effect to replace; leave out for a new one |

It answers with the state, where `mode` is the id of the saved effect. Errors: `layers`, `name`, and `full` when all 32
places are taken.

`POST /api/recipes/remove` takes `id`. `POST /api/draft` takes `l0`…`l2` and shows them under id 99 until something else
is chosen.

## Groups

Every group has a number:

| Number | Group |
|---|---|
| 0 | favorites; as `group` in the state it means none |
| 1… | ready-made ones, in the order of `/api/effects` |
| 100 | own effects |
| 101–112 | groups of your own |

`GET /api/groups`:

```json
{"order": [100, 101, 0, 5], "own": [{"id": 101, "name": "Party", "effects": [39, 100, 90]}]}
```

`order` is how the page shows the groups. It may be empty or leave groups out: those stand next to their usual neighbors.
`effects` is also the order in which autoplay goes through the group.

| Request | Fields |
|---|---|
| `POST /api/groups` | `name`, up to 48 bytes; `effects`, up to 40 ids separated by commas; `id` to replace a group, leave out for a new one |
| `POST /api/groups/remove` | `id` |
| `POST /api/groups/order` | `order`, numbers separated by commas; empty for the usual one |

All three answer like `GET /api/groups`. Errors: `name`, `effects`, `order`, and `full` when there are 12 groups already. Deleting an effect takes it out of all
groups, deleting the group that is playing stops autoplay.

## Layer format

Seven numbers and one to six colors, separated by commas:

```
pattern,reverse,smooth,size,amount,level,period,RRGGBB[,RRGGBB…]
0,0,50,35,26,100,70,ffffff,cfe4ff
13,0,20,45,2,100,4,0030ff,ff0010;6,2,3,1,1,1
```

| Number | Range | Meaning |
|---|---|---|
| `pattern` | 0–13 | see below |
| `reverse` | 0, 1 | the other direction |
| `smooth` | 0–100 | blending between colors: 0 sharp, 100 all the way |
| `size` | 0–100 | flake, tail, burst or stripe |
| `amount` | 1–40 | flakes, icicles, bursts, stripes |
| `level` | 1–100 | brightness of the layer |
| `period` | 2–600 | time of one pass, tenths of a second |

| | | | |
|---|---|---|---|
| 0 Snowfall | 3 Twinkle | 6 Candy | 9 Taking turns |
| 1 Icicles | 4 Rings | 7 Along the wire | 10 Curtain |
| 2 Fireworks | 5 Carousel | 8 Fill | 11 Flag |
| | | | 12 Rainbow, from version 2.8 |
| | | | 13 Strobe, from version 2.9 |

Four patterns read some numbers their own way:

- **Taking turns (9):** `size` and `smooth` are the times to light up and to go out, in tenths of a second, `period` the
  time in between, `amount` the share of the lights in steps of 5 %, `reverse` lets the next share start while
  this one goes out.
- **Flag (11):** colors are the stripes from the top down, `size` is the height of the waves, `amount` their
  number around the tree, `smooth` the softness of the borders.
- **Rainbow (12):** `size` is how far the colors of the layers before it move, 100 all the way round, `period` the time of one wave,
  `amount` the number of waves on the tree, `smooth` how much of the white takes part. Its colors and `level` count only when it is
  the first layer.
- **Strobe (13):** `size` is the length of a flash in percent of the time between two of them, `smooth` how long it dies away,
  `amount` the number of parts, or the share of the lights in steps of 2.5 %, `period` the pause between two series, `reverse` the way the parts
  take turns.

After the colors of a strobe, and only there, may come `;` and up to ten more numbers. Those left out keep their usual value.

| Number | Range | Usual | Meaning |
|---|---|---|---|
| rate | 1–25 | 3 | flashes a second |
| flashes | 0–20 | 0 | in a series, 0 without pauses |
| place | 0–5 | 0 | whole tree, random lights, levels, sectors, pieces of the wire, spots |
| order | 0–4 | 0 | all together, one by one, every other, a random one, each in its own rhythm |
| by series | 0, 1 | 0 | the place changes with every flash, with every series |
| paint | 0–3 | 0 | the next color with every flash, with every series, for each part, at random |
| action | 0–2 | 0 | shines, shows the layers before it only in the flash, darkens them in the flash |
| uneven | 0–100 | 0 | how irregular the rhythm is |
| speeds up | 0–100 | 0 | how much slower a series begins than it ends |
| glow | 0–100 | 0 | light left between the flashes |

---

## Setup pictures

`POST /api/show` puts a picture on the tree, even when the garland is off. It gives way to the effect after 90 seconds without
a new request; the pictures of the [calibration](calibration.md) stay for 10 minutes.

| Fields | Picture |
|---|---|
| `lamp=57` | one light by its number along the wire, from 0 |
| `lamp=57&hints=10,20` | the same, with others in faint green, up to 16 |
| `what=part` | the visible part white, the back red |
| `what=colors` | red, green, blue and white in turn |
| `what=white` | full white |
| `what=countdown` | rehearsal of the New Year countdown |
| `what=solid&color=ff0000` | the whole garland in one color |
| `what=strings&size=50` | every string of `size` lights, 5–350, in its own color |
| `what=string&size=50&number=2` | one string alone, `number` from 0 |
| `what=film&size=50&step=200` | 10 s dim, 1 s dark, 1 s white, 1 s dark, every light alone for `step` ms, 100–1000; then dark, white, dark, 1 s each |
| `what=levels`, `what=sides` | the height and the side of every light according to the settings |
| `what=off` | back to the effect |

## Sound

The only thing that does not go over HTTP: the loudness of 16 bands of sound for the [music effects](music.md), 21 bytes to UDP port 2812. The format and an
example are in [Send your own sound](music.md#send-your-own-sound).

## Service

**`POST /api/password`** — `old`, `new`. The first password needs no old one. At least 8 characters.

**`POST /api/update`** — the file as `multipart/form-data`, plus two headers: `X-Password`, and `X-Size` with its exact size in bytes.

| Answer | |
|---|---|
| 200 | accepted, the garland restarts |
| 400 `size` | no size given, or the file does not fit |
| 400 `file` | cut short, damaged, not firmware, or for the other board |
| 403 `password` | wrong, or less than 3 seconds after a wrong one, or none is set yet |

[`tools/update.sh`](../tools/update.sh) does all this and keeps the password out of the list of running commands. After a wrong password it waits those 3 seconds
before it asks again.

**`POST /api/wifi/forget`** — takes effect at once, without a question.

## Recipes for the shell

```bash
G=http://girlyanda.local

curl $G/api/state                                  # everything it knows
curl -d on=0 $G/api/state                          # off
curl -d 'mode=39&brightness=40' $G/api/state       # a quiet bonfire
curl -d 'auto=1&group=2' $G/api/state              # autoplay of the second group, Fire
curl -d sleep=60 $G/api/state                      # off in an hour
curl -d 'name=Evening&effects=39,40,4' $G/api/groups   # a group of three; the answer tells its id

# try an effect without saving it: snow over dark blue
curl -d 'l0=8,0,100,100,1,45,200,0a2a6b,123f8c&l1=0,0,50,35,26,100,70,ffffff,cfe4ff' $G/api/draft
```
