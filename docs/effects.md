# Effects

45 built-in effects, 14 for each country, 12 strobes, and a builder for your own. The pictures are taken from the page,
which draws them with the code that runs on the board. See them move, without a garland, in the
[demo](https://nathantaco.github.io/christmas-lights-esp8266/web/).

- [Catalogue](#catalogue): [Music](#music) · [Strobe](#strobe) · [Rainbow](#rainbow) · [Fire](#fire) · [Lights in motion](#lights-in-motion) · [Shimmer](#shimmer) · [Waves](#waves) · [Running stripes](#running-stripes) · [Countries](#countries)
- [The builder](#the-builder)
- [Every setting of a strobe](#every-setting-of-a-strobe)
- [Ten samples](#ten-samples)
- [Sharing an effect](#sharing-an-effect)

The number in brackets is the effect id, used by the [HTTP API](api.md).

---

## Catalogue

### Music

![Spectrum, Equalizer, Bass rings, Pulse, Loudness](images/effects-music.webp)

Spectrum (90) · Equalizer (91) · Bass rings (92) · Pulse (93) · Loudness (94)

They dance to the music in the room when a computer listens: [Music](music.md). Without one they have a beat of their own.

### Strobe

![White flashes, Double flash, Color flashes, Police lights, Paparazzi, Lightning, Flashing levels, Flashing whirl, Blackouts, Frozen snow, Build-up, Fast strobe](images/effects-strobe.webp)

White flashes (140) · Double flash (141) · Color flashes (142) · Police lights (143) · Paparazzi (144) ·
Lightning (145) · Flashing levels (146) · Flashing whirl (147) · Blackouts (148) · Frozen snow (149) · Build-up (150) ·
Fast strobe (151)

> [!WARNING]
> Fast flashes can cause seizures in people with photosensitive epilepsy. Up to three a second over the whole tree is
> considered safe. *Lightning*, *Build-up* and *Fast strobe* are faster, and so is anything at a higher speed.

They are made of layers: *Customize* opens a copy in the builder, where [every setting](#every-setting-of-a-strobe) can be
changed. The small pictures on the page do not flash.

### Rainbow

![Swaying rainbow, Running rainbow, Fast rainbow, Slow rainbow, Color tide](images/effects-rainbow.webp)

Swaying rainbow (1) · Running rainbow (34) · Fast rainbow (21) · Slow rainbow (19) · Color tide (0)

### Fire

![Bonfire, Candles](images/effects-fire.webp)

Bonfire (39) · Candles (40)

### Lights in motion

![Confetti, Fast confetti, Dense confetti, Stardust, Two lights, Four lights, Rain, Color rain, Fast rain](images/effects-lights-in-motion.webp)

Confetti (25) · Fast confetti (29) · Dense confetti (36) · Stardust (12) · Two lights (7) · Four lights (31) ·
Rain (8) · Color rain (15) · Fast rain (27)

### Shimmer

![Northern lights, Color ripples, New every time, Lava lamp, Big drops, Fast lava, Silk ribbon, Plasma, Large plasma, Dense plasma, Fast plasma](images/effects-shimmer.webp)

Northern lights (4) · Color ripples (37) · New every time (22) · Lava lamp (11) · Big drops (33) · Fast lava (20) ·
Silk ribbon (41) · Plasma (17) · Large plasma (30) · Dense plasma (24) · Fast plasma (35)

*New every time* picks its parameters at random on every start.

### Waves

![Quiet waves, Lone wave, Fast waves, Crossing waves, Weave, Flares](images/effects-waves.webp)

Quiet waves (2) · Lone wave (5) · Fast waves (9) · Crossing waves (18) · Weave (14) · Flares (26)

### Running stripes

![Huge, Large, Medium, Small, Fine and Dense stripes, Long trail](images/effects-running-stripes.webp)

Huge stripes (3) · Large stripes (23) · Medium stripes (13) · Small stripes (6) · Fine stripes (10) ·
Dense stripes (28) · Long trail (32)

Many of the built-in effects take their colors from a palette that changes every 30 seconds, so the same effect looks
different a minute later.

### Countries

The same fourteen effects in the colors of each flag. *Customize* opens a copy of any of them in the builder.

**Ukraine (42–55)**

![Fourteen effects in blue and yellow](images/effects-ukraine.webp)

**Latvia (56–69)**

![Fourteen effects in carmine and white](images/effects-latvia.webp)

In this order: Flag in the wind · Flag in a storm · Calm flag · Sparkling flag · Fireworks over the flag ·
Snow over the flag · Running stripes · Ribbons · Carousel · Curtain · Lights in turns · Wire run · Icicles ·
Breathing

To add a country: [Development](development.md#add-a-country).

---

## The builder

<img src="images/builder.webp" alt="Builder: layers, patterns, colors" width="260"> <img src="images/builder-more.webp" alt="Builder: colors, time, size, amount, brightness, direction" width="260">

*My effects → Create effect* starts a new one, *Edit* next to the tree changes the current one. The garland shows
every change at once, and nothing is stored until **Save**.

**An effect is one to three layers**, drawn on top of each other. On every light the brightest value of each
color wins, so snow over a dark blue background stays white, and black is transparent.

**A layer is a pattern with one to six colors.** Moving patterns pick a color for every flake or burst; striped ones
go through the colors in order.

| Pattern | Time | Size | Amount | Blending | Direction |
|---|---|---|---|---|---|
| **Snowfall** | falls for | flake size | flakes, up to 40 | | down · up |
| **Icicles** | runs down in | tail length | icicles at once, up to 24 | | down · up |
| **Fireworks** | a burst takes | burst size | bursts at once, up to 12 | | |
| **Twinkle** | lights up every | how long it stays lit | share of the lights | | |
| **Rings** | cross the tree in | width | repeats, up to 12 | yes | down · up |
| **Carousel** | one turn in | width | repeats, up to 8 | yes | clockwise · counterclockwise |
| **Candy** | one turn in | width | repeats, up to 8 | yes | clockwise · counterclockwise |
| **Along the wire** | from top to foot in | length | repeats, up to 20 | yes | down · up |
| **Fill** | all colors in | | | yes | |
| **Taking turns** | stay lit for | light up in | share of the lights | go out in | one after another · overlapping |
| **Curtain** | opens in | width | repeats, up to 8 | yes | from the center · to the center |
| **Flag** | a wave passes in | wave height | waves around the tree, up to 8 | softness of the borders | wind to the right · to the left |
| **Rainbow** | a wave takes | width of the shift | waves on the tree, up to 8 | color the white too | down · up |
| **Strobe** | pause between series | length of a flash | parts of the tree, up to 20 | dies away | [and more](#every-setting-of-a-strobe) |

Every layer also has a **brightness** of its own; a background at 30–40 % leaves room for what moves over it.

- **Snowfall, icicles, fireworks, carousel, candy, curtain and flag use the shape of the tree.** They look right once
  [the sides are set up](getting-started.md#5-show-it-the-front-of-the-tree).
- **Width below 100 %** leaves dark gaps between the stripes.
- **Rainbow recolors.** It draws nothing itself but moves the colors of the layers before it along the rainbow, so put it last. At 100 %
  the colors run all the way round, below that they swing to both sides of what they are: 10 % is a slight shimmer. White has
  no place in the rainbow, *Color the white too* decides how much of it takes part. As the first layer it plays with its own colors,
  and later layers are drawn over it unchanged: white snow in front of a rainbow.
- **In a flag the colors are stripes from the top down.** Add a color again to make its stripe wider: the flag of
  Latvia, 2 : 1 : 2, is carmine, carmine, white, carmine, carmine.
- **Taking turns** deals the lights out like cards: every light has its turn before any comes up again.

**Save** keeps the changes in the effect. **As new**, next to it, asks for another name and saves a copy; the effect you started from stays as it was.
The garland holds 32 effects of your own.

## Every setting of a strobe

Only the settings that change something at the moment are on the screen: the order, for example, appears once the tree is divided into
parts.

| Setting | | |
|---|---|---|
| **A flash** | shines · shows the other layers · darkens the other layers | The last two work on the layers before it and need no colors of their own. As the first layer a strobe can shine or go dark |
| **Flashes a second** | 1–25 | multiplied by the speed of the garland, but never more than 25 |
| **Length of a flash** | from one frame, 17 ms | short ones freeze the picture |
| **Dies away** | at once – 100 % | how much of the time until the next flash the light takes to go out |
| **Light between the flashes** | 0–100 % | with *darkens*: how much is left during a flash |
| **What flashes** | whole tree · random lights · levels · sectors · pieces of the wire · spots | |
| **How many** | 2–20 parts, 1–20 spots, 3–100 % of the lights | |
| **Order** | all together · one by one, either way · every other one · a random one · each in its own rhythm | random lights and spots have the first and the last |
| **Flashes in a series** | without pauses, 1–20 | |
| **Pause between series** | 0.2–60 s | |
| **A series speeds up** | 0–100 % | at 100 % it begins four times slower than it ends |
| **The place changes** | with every flash · with every series | the next part, or other lights and spots |
| **Uneven rhythm** | 0–100 % | flashes and series come a little late, some not at all |
| **The color changes** | with every flash · with every series · each part its own · at random | with two colors or more |
| **Layer brightness** | 5–100 % | |

- **Two sectors, one by one, three flashes in a series, place and color with every series** is a police car.
- **Snowfall first, then a strobe that shows the other layers** makes snow hang in the air.
- **An ESP8266 with 350 lights draws 32 frames a second** and gets to about 14 flashes; faster ones would melt into steady light.
- **White flashes over the whole tree need the most current.** The [limit](lights.md) dims them if the power supply is small.

## Ten samples

A new garland comes with these in *My effects*. They are ordinary effects: change or delete them.

![Snowfall, Icicles, New Year fireworks, Candy cane stripes, Carousel, Rings, Golden twinkle, Lights in turns, Warm breathing, Frost sparks](images/effects-my-effects.webp)

## Sharing an effect

*Effect code* at the bottom of the builder holds the whole effect as text. Copy it into a message, and the other
person pastes it into the same field. What the numbers mean: [API → Layer format](api.md#layer-format).
