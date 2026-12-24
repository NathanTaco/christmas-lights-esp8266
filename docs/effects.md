# Effects

45 built-in effects, 14 for each country, and a builder for your own. The pictures are taken from the page,
which draws them with the code that runs on the board. See them move, without a garland, in the
[demo](https://nathantaco.github.io/christmas-lights-esp8266/web/).

- [Catalogue](#catalogue): [Music](#music) · [Rainbow](#rainbow) · [Fire](#fire) · [Lights in motion](#lights-in-motion) · [Shimmer](#shimmer) · [Waves](#waves) · [Running stripes](#running-stripes) · [Countries](#countries)
- [The builder](#the-builder)
- [Ten samples](#ten-samples)
- [Sharing an effect](#sharing-an-effect)

The number in brackets is the effect id, used by the [HTTP API](api.md).

---

## Catalogue

### Music

![Spectrum, Equalizer, Bass rings, Pulse, Loudness](images/effects-music.webp)

Spectrum (90) · Equalizer (91) · Bass rings (92) · Pulse (93) · Loudness (94)

They dance to the music in the room when a computer listens: [Music](music.md). Without one they have a beat of their own.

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

The garland holds 16 effects of your own.

## Ten samples

A new garland comes with these in *My effects*. They are ordinary effects: change or delete them.

![Snowfall, Icicles, New Year fireworks, Candy cane stripes, Carousel, Rings, Golden twinkle, Lights in turns, Warm breathing, Frost sparks](images/effects-my-effects.webp)

## Sharing an effect

*Effect code* at the bottom of the builder holds the whole effect as text. Copy it into a message, and the other
person pastes it into the same field. What the numbers mean: [API → Layer format](api.md#layer-format).
