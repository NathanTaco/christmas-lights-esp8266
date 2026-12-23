# Winding the tree

How many turns to make, which end to start from, and where the board, the supply and the cables go. Ten minutes of
planning here save taking the garland off again.

- [How many turns](#how-many-turns)
- [Which end first](#which-end-first)
- [Step by step](#step-by-step)
- [Where the power goes](#where-the-power-goes)
- [The board and the supply](#the-board-and-the-supply)
- [When it is up](#when-it-is-up)

![A tree of 1.8 m with 350 lights in 16 turns, colored by sections of 50. The sections begin at the foot and at 0.1, 0.3, 0.4, 0.6, 0.8 and 1.1 m above it](images/winding.svg)

---

## How many turns

Measure two things: the length of the garland (lights × distance between them) and the width of the tree at the foot.

> turns ≈ 2 × length ÷ (3.14 × width)

For 350 lights on a tree that is about 0.8 as wide as it is tall:

| Height of the tree | lights every 5 cm | every 7.5 cm | every 10 cm | every 15 cm |
|---|---:|---:|---:|---:|
| 1.2 m | 12 turns, 10 cm apart | 18, 6 cm | 24, 5 cm | 35, 3 cm |
| 1.5 m | 9, 15 cm | 14, 10 cm | 19, 8 cm | 28, 5 cm |
| 1.8 m | 8, 22 cm | 12, 14 cm | **16, 11 cm** | 24, 7 cm |
| 2.1 m | 7, 30 cm | 10, 20 cm | 13, 15 cm | 20, 10 cm |
| 2.4 m | 6, 39 cm | 9, 26 cm | 12, 19 cm | 18, 13 cm |

- **Best is a gap between turns close to the distance between lights.** The lights then form an even grid, and flags, snow and
  rings look like pictures instead of stripes.
- **From about ten turns** the numbers of the New Year countdown can be read: every digit is five dots tall, and each row
  of dots needs a turn of its own.
- The firmware accepts 3 to 40 turns.

## Which end first

**Start with the first light at the foot**, unless something speaks against it. The board stands on the floor, so the data
wire stays short, and [a short data wire](hardware.md#the-data-wire) is what a 3.3 V board needs. Then set *Start of the
garland* to *At the foot*; the [wizard](getting-started.md#5-show-it-the-front-of-the-tree) asks for it as well.

The first light is the one whose **DIN** faces the board. Arrows, where they are printed next to the lights, point away from the board.

Left or right does not matter, as long as it is the same way all along.

## Step by step

1. **Test it on the floor.** Connect the board and the supply and run *Settings → Light check → Cycle all colors*. A dead light
   is easy to replace now. Keep the starting limit of 2 A while the garland lies in a heap: at full white it gets hot.
2. **Mark every 50th light** with a piece of tape. That is where the power goes in.
3. **Work out the gap** from the table and keep it by eye. There is no need to be exact: the wizard measures the
   real turns, and an uneven winding is taken into account.
4. **Hang the lights near the ends of the branches.** The firmware thinks of the tree as a cone, and lights deep inside fall out of
   the picture.
5. **Some lights left over?** Hide them behind the trunk and enter their number in *Hidden at the end*. They stay dark, and the
   effect is spread over the rest.
6. **Connect the power cables**, then the board, and only then the supply.

## Where the power goes

A turn at the foot is much longer than one at the top, so the lights are not spread evenly over the height. **The first 300 of 350
sit in the lower two thirds**, and only one cable has to climb above the first metre:

| Section, from the foot | Begins, on a 1.8 m tree |
|---|---:|
| 1–50 | at the foot |
| 51–100 | 0.1 m up |
| 101–150 | 0.3 m |
| 151–200 | 0.4 m |
| 201–250 | 0.6 m |
| 251–300 | 0.8 m |
| 301–350 | 1.1 m |

Run the cables up along the trunk and out along a branch. With the supply at the foot every one of them stays under 2 m, so
**0.75 mm²** is enough: [Cross-section of the cables](hardware.md#cross-section-of-the-cables).

For a tree of another height multiply these numbers by its height ÷ 1.8.

## The board and the supply

- **Within reach of a USB cable.** Updates go over Wi-Fi, but the first firmware, and a rescue after a failed one, need USB.
- **The board not inside a metal box**, and not behind a radiator: it has to hear the Wi-Fi.
- **The supply in the open.** It warms up; do not wrap it into the tree skirt or put presents on it.
- **Away from water.** A living tree stands in it and gets watered. Raise the supply and all joints above the floor.
- **The supply switched off** whenever a wire is being connected.

## When it is up

1. Enter the [current limit](hardware.md#the-current-limit).
2. Run the [wizard](getting-started.md#5-show-it-the-front-of-the-tree). It finds the front and counts the turns.
3. *Power and color → Show white on the tree*. If a part looks yellow, it needs power closer by.
4. *Schedule and New Year → Show the countdown now*. If the numbers are readable, everything is in its place.
