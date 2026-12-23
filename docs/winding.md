# Winding the tree

How many turns to make, how to wind from the top down or from the foot up, and where the board, the supply and the cables
go. The numbers are for a tree of **2.10 m** with 350 lights every 10 cm; other sizes are in the table.

- [How many turns](#how-many-turns)
- [Before you start](#before-you-start)
- [From the top down](#from-the-top-down), the usual way
- [A real example](#a-real-example)
- [From the foot up](#from-the-foot-up)
- [Which one to choose](#which-one-to-choose)
- [Where the power goes](#where-the-power-goes)
- [The board and the supply](#the-board-and-the-supply)
- [When it is up](#when-it-is-up)

---

## How many turns

**2.10 m tall, 1.64 m wide at the foot: 13 turns, 15 cm apart.**

For another tree measure two things: the length of the garland (lights × distance between them) and the width of the tree at the
foot.

> turns ≈ 2 × length ÷ (3.14 × width)

350 lights on a tree about 0.8 as wide as it is tall:

| Height of the tree | lights every 5 cm | every 7.5 cm | every 10 cm | every 15 cm |
|---|---:|---:|---:|---:|
| 1.2 m | 12 turns, 10 cm apart | 18, 6 cm | 24, 5 cm | 35, 3 cm |
| 1.5 m | 9, 15 cm | 14, 10 cm | 19, 8 cm | 28, 5 cm |
| 1.8 m | 8, 22 cm | 12, 14 cm | 16, 11 cm | 24, 7 cm |
| **2.1 m** | 7, 30 cm | 10, 20 cm | **13, 15 cm** | 20, 10 cm |
| 2.4 m | 6, 39 cm | 9, 26 cm | 12, 19 cm | 18, 13 cm |

The table takes the tree for an even cone. A real one bulges here and there: [how to count for yours](#a-real-example).

- **The closer the gap is to the distance between lights, the better.** The lights then form an even grid, and flags, snow and rings look
  like pictures instead of stripes.
- **From about ten turns** the numbers of the New Year countdown can be read: every digit is five dots tall, and each row of dots
  needs a turn of its own.
- The firmware accepts 3 to 40 turns.

## Before you start

1. **Test the garland on the floor**: *Settings → Calibration → Cycle all colors*. A dead light is easy to replace now. Keep the starting
   limit of 2 A while it lies in a heap: at full white it gets hot.
2. **Find light 1**, the one wired to the board. Its contact says **DIN**; arrows, where they are printed, point away from the board. The other end is
   the far end, light 350.
3. **Mark every 50th light** with tape. The marks show where the [power](#where-the-power-goes) goes in, and on the way whether the gap is right.
4. **Prepare the coil** so that the end you begin with comes off first.

---

## From the top down

This is how nearly everybody does it, and for a good reason: **the top is where mistakes show, and here it is done first.**

![From the top down: start at the top with the far end, light 350, go down in 13 turns, finish with light 1 at the foot next to the board](images/winding-down.svg)

**Begin at the top with the far end, light 350.** Then light 1 arrives at the foot by itself, next to the board, and the data wire stays short.

1. Tie the far end to the tip.
2. Go around the tree, always the same way, each turn **15 cm** below the last. Every turn rests on the branches under it.
3. Hang the lights near the ends of the branches. The firmware thinks of the tree as a cone, and lights deep inside fall out of the picture.
4. Compare with the marks:

   | Lights used | You should be |
   |---:|---|
   | 50 | 0.7 m below the tip |
   | 100 | 1.0 m |
   | 150 | 1.25 m |
   | 200 | 1.45 m |
   | 250 | 1.65 m |
   | 300 | 1.8 m |
   | 350 | at the foot |

   Lower than that? Make the gap smaller. Higher? Make it wider.
5. At the foot light 1 meets the board.

**On the page:** *Tree: front and back → Start of the garland* → **At the foot**. The start is where the board is, not where your hands
began.

**Lights left over** are at the foot, next to the board: hide them behind the trunk and enter their number in *Hidden at the start*.
**Ran out early?** The lowest 50 lights cover only 15 cm of height, so a small gap above the floor is hardly seen.

### If light 1 has to be at the top

![From the top down with light 1 at the tip: the data wire runs up the trunk for about 2.5 m](images/winding-down-light-1.svg)

Sometimes the garland is already wired that way. Wind it just the same; what changes is this:

- **The data wire runs up along the trunk**, about 2.5 m. That is long for the 3.3 V of the board. Put a
  [74AHCT125 level shifter](hardware.md#the-data-wire) next to the board, and lead a ground wire along with the data.
- *Start of the garland* → **At the top**.
- Lights left over are at the far end: *Hidden at the end*.
- The power goes in at the same heights, only the numbers are counted from the top.

## A real example

![Real example, a photo of a fir with the turns drawn over it: 350 lights in 15 turns from the top down, the height above the floor after every 50 lights and seven places where 5 V goes in](images/winding-example.webp)

*A photo of a real tree, with the room cut out. The turns are drawn over it to scale.*

This fir is 2.10 m tall too, but slimmer than the cone in the table, and it keeps its width for a long way up. It takes **15 turns,
about 11 cm apart**. The turns were calculated from a photo, so expect to be off by a few centimetres; the marks put that right.

| Lights used | Height above the floor | 5 V goes in at | Cable from a supply at the foot |
|---:|---:|---:|---:|
| 50 | 1.56 m | light 301 | 2.7 m |
| 100 | 1.29 m | light 251 | 2.4 m |
| 150 | 1.05 m | light 201 | 2.3 m |
| 200 | 0.86 m | light 151 | 2.2 m |
| 250 | 0.69 m | light 101 | 2.0 m |
| 300 | 0.51 m | light 51 | 1.8 m |
| 350 | 0.32 m | light 1 | 1.6 m |

**For your own tree** measure the width at five heights, evenly spaced from the lowest turn to the top, and take the average:

> turns ≈ length ÷ (3.14 × 0.85 × average width)

The 0.85 is there because the lights hang a little inside the tips of the branches. Here the five widths are 1.07, 1.17, 0.89, 0.78 and
0.49 m, 0.88 m on average: 35 ÷ (3.14 × 0.85 × 0.88) ≈ 15. With lights every 7.5 cm the same tree takes 11 turns, 15 cm apart, and the
heights in the table stay the same.

**In a corner?** Pull the tree out by half a metre while you wind, so that the garland can be handed around the back. Test it before you push
the tree back.

---

## From the foot up

![From the foot up: start with light 1 at the foot next to the board, go up in 13 turns, finish with light 350 at the top](images/winding-up.svg)

**Begin at the foot with light 1**, next to the board.

1. Tie light 1 to the lowest branch near the board.
2. Go around the tree, always the same way, each turn **15 cm** above the last.
3. Hang the lights near the ends of the branches.
4. Compare with the marks. Here it matters more, because the mistake ends up at the top:

   | Lights used | You should be |
   |---:|---|
   | 50 | 0.15 m above the lowest turn |
   | 100 | 0.3 m |
   | 150 | 0.5 m |
   | 200 | 0.7 m |
   | 250 | 0.95 m |
   | 300 | 1.3 m |
   | 350 | at the tip |

   Higher than that? Make the gap smaller. Lower? Make it wider.
5. The far end finishes at the tip.

**On the page:** *Start of the garland* → **At the foot**.

**Lights left over** are at the top: lead them down along the trunk and enter their number in *Hidden at the end*. **Ran out early?** The
last 50 lights cover 70 cm, so ten missing ones already leave the tip bare. Take the lower turns apart a little and move
everything up.

## Which one to choose

| | From the top down | From the foot up |
|---|---|---|
| Begin with | the far end, light 350 | light 1, at the board |
| A mistake in the gap shows | at the foot, 50 lights are 15 cm | at the top, 50 lights are 70 cm |
| Data wire | short | short |
| *Start of the garland* | At the foot | At the foot |
| Lights left over | *Hidden at the start* | *Hidden at the end* |

**From the top down, beginning with the far end**, unless something speaks against it. In the end both look the same to the
firmware: light 1 is at the foot.

Left or right does not matter either, as long as it is the same way all along. A gap that is not quite even is fine too: the
[wizard](getting-started.md#5-show-it-the-front-of-the-tree) measures the real turns.

---

## Where the power goes

A turn at the foot is much longer than one at the top, so most lights hang low. The seven places are the same for every way of winding:

| Height above the lowest turn | Light 1 at the foot | Light 1 at the top |
|---:|---:|---:|
| 0 | 1 | 350 |
| 0.15 m | 51 | 300 |
| 0.32 m | 101 | 250 |
| 0.50 m | 151 | 200 |
| 0.71 m | 201 | 150 |
| 0.96 m | 251 | 100 |
| 1.28 m | 301 | 50 |

Run the cables up along the trunk and out along a branch. With the supply at the foot every one of them stays under 2 m, so
**0.75 mm²** is enough: [Cross-section of the cables](hardware.md#cross-section-of-the-cables). For a tree of another height
multiply the heights by its height ÷ 2.1.

Connect the cables first, then the board, and only then the supply.

## The board and the supply

- **Within reach of a USB cable.** Updates go over Wi-Fi, but the first firmware, and a rescue after a failed one, need USB.
- **The board not inside a metal box**, and not behind a radiator: it has to hear the Wi-Fi.
- **The supply in the open.** It warms up; do not wrap it into the tree skirt or put presents on it.
- **Away from water.** A living tree stands in it and gets watered. Raise the supply and all joints above the floor.
- **The supply switched off** whenever a wire is being connected.

## When it is up

1. Set *Start of the garland* and the hidden lights, as above.
2. Enter the [current limit](lights.md#current).
3. Run the [wizard](getting-started.md#5-show-it-the-front-of-the-tree). It finds the front and counts the turns.
4. Go through the [calibration](calibration.md): are the strings at the right heights, are the levels level?
5. *Power and color → Show white on the tree*. If a part looks yellow, it needs power closer by.
6. *Schedule and New Year → Show the countdown now*. If the numbers are readable, everything is in its place.
