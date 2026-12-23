# Calibration

Is every light where the garland thinks it is? After winding, look at a few test pictures and compare the tree with the drawn one on the
page. It takes about ten minutes.

*Settings → Calibration*

- [In which order](#in-which-order)
- [The whole garland in one color](#the-whole-garland-in-one-color)
- [Strings](#strings)
- [A video of every light](#a-video-of-every-light)
- [Levels and sides](#levels-and-sides)
- [What is wrong, and what to do](#what-is-wrong-and-what-to-do)

![Four test pictures: every string in its own color, the third string alone, levels, sides](images/calibration.webp)

*All strings, string 3, levels, sides: this is how a garland that hangs right looks from the front.*

---

## In which order

```mermaid
flowchart LR
    A["One color<br/>does everything work?"] --> B["Strings<br/>is the order right?"] --> C["Set up the sides<br/>where is the front?"] --> D["Levels, Sides<br/>do the settings fit?"] --> E["Video<br/>where is every light?"]
```

The pictures work even when the garland is off. Each stays for ten minutes, long enough to walk around the tree; leaving the screen ends
it. They follow the brightness slider at the top of the screen. If the lights run into one another, turn it down.

There are two kinds, and the difference matters when something looks wrong:

| | Drawn from | A crooked picture means |
|---|---|---|
| One color, strings, one light, video | the wire alone | the garland hangs differently than you think |
| Levels, sides | the settings of the tree | a setting is wrong |

## The whole garland in one color

Red, green, blue, white, or any color you pick. **Red** shows dark lights best. **White** shows where the power is short: that part turns
yellow or pink. How to deal with it: [Setting up the lights](lights.md#check-every-color).

## Strings

<img src="images/panel-check.webp" alt="Calibration: all strings in different colors, with buttons for each string" width="260" align="right">

A long garland is made of strings, usually of 50 lights. Enter how many lights yours have, then:

- **All strings** gives every one its own color. The borders are where one string ends and the next begins, and also where
  [power](winding.md#where-the-power-goes) goes in.
- **1, 2, 3…** lights one string alone. String 1 is next to the board.

**The first light of every string blinks.** Walk from it along the wire: the numbers grow that way.

Compare the borders with the heights you were aiming for, for example with [this table](winding.md#a-real-example). Colors in the order of
the buttons, from the board on: red, green, blue, yellow, pink, cyan, white, and red again from the eighth on.

<br clear="right">

## A video of every light

<img src="images/calibration-video.webp" alt="Calibration: the video is running, light 56 of 350" width="260" align="right">

The garland lights up one light after another. In a video of that you can see where each one hangs, and somebody who was not in the room
can see it too.

1. Put the phone on something firm, 2 to 3 m from the tree, with the whole tree in the frame. Darken the room.
2. Press **Start**. For 10 seconds the garland glows dimly: start the camera now, and do not touch it again.
3. A white flash. Then the lights one by one, from light 1 at the board.
4. A second flash, and the video is done. 350 lights take 1 minute 26 seconds.

If you control the garland with the phone that also films, switch to the camera after pressing Start: the garland goes on by itself.

**To find a light in the video** measure from the flash. The first light comes on 2 seconds after the flash begins:

> number of the light = (seconds since the flash began − 2) ÷ 0.2 + 1, rounded down

Every tenth light is white, the others have the color of their string. A light that is missing in the video is behind the tree. Film a second
time from the other side to see those too.

<br clear="right">

## Levels and sides

**Levels** are five bands of the same height: red at the top, then yellow, green, cyan, and blue at the foot. The borders have to be level.

**Sides** are four quarters: green faces you, blue is on your right, yellow on your left, red behind the tree. This one needs the
[sides set up](getting-started.md#5-show-it-the-front-of-the-tree); before that it may be turned any way.

## What is wrong, and what to do

| You see | Why | What to do |
|---|---|---|
| A string lights up in the wrong place | the strings are connected in another order | join them in the order of the numbers, or leave it: effects will jump there |
| The blinking light is at the far end of its string | that string is the wrong way round | turn it around, DIN towards the board. Data does not run backwards, so usually it and everything after it stays dark |
| Everything after some light is dark | a broken light or joint | [find it](lights.md#find-one-light) |
| Levels upside down, blue at the top | the start is set wrong | *Tree: front and back → Start of the garland* |
| Levels end too early, or a color is missing | the number of lights or the hidden ones are wrong | *Lights*, *Hidden at the start*, *Hidden at the end* |
| Borders between levels slope a little | a spiral always does, by one turn | nothing |
| Borders between levels are not where they should be | turns close together in one place, far apart in another | up to about 10 cm nobody will notice; otherwise move a few turns |
| Sides turned as a whole | the front was marked from another place | run the wizard again from where people look |
| Sides slant or wind around the tree | the number of turns is wrong | run the wizard again, and mark more turns |
