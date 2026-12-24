# Dancing to music

The garland dances to whatever plays in the room. A computer listens with its microphone and tells the garland over
Wi-Fi how loud each of 16 bands of sound is, from the deepest bass to the hiss of the cymbals. The board needs no
microphone, no wire to the amplifier and no other part.

- [Start it](#start-it)
- [The five effects](#the-five-effects)
- [When it does not dance well](#when-it-does-not-dance-well)
- [How it works](#how-it-works)
- [Send your own sound](#send-your-own-sound)

---

## Start it

You need a computer with a microphone in the same network, Python 3.8 or newer, which a Mac and most Linux systems have
already, and version 2.7 on the garland.

```bash
python3 tools/music/music.py                  # girlyanda32.local or girlyanda.local
python3 tools/music/music.py 192.168.0.50     # any other address
```

A page opens in the browser:

<img src="images/music.webp" alt="The music page: 16 colored columns, buttons for five effects, sensitivity and microphone" width="560">

1. Turn on some music and put the computer near the speakers.
2. Press **Listen** and allow the microphone. The columns start to jump.
3. Choose an effect under *On the tree*, or on the phone in *Built-in effects → Music*.

The page may stay in the background. If it is open in several tabs, the one where *Listen* was pressed last is heard.
**Ctrl+C** in the terminal ends the program; until then the computer does not go to sleep.

> [!NOTE]
> The sound is neither recorded nor sent anywhere. The browser turns it into 16 numbers on the spot, and only those
> leave the computer, only to the garland. Close the tab or press *Stop*, and the microphone is off.

## The five effects

![Spectrum, Equalizer, Bass rings, Pulse, Loudness](images/effects-music.webp)

| Effect | Id | What you see |
|---|---:|---|
| **Spectrum** | 90 | bass at the foot, high notes at the top. Every light is as bright as its own band is loud |
| **Equalizer** | 91 | eight columns side by side, bass on your left, with a dot that marks the last peak |
| **Bass rings** | 92 | every beat sends a ring up the tree, each in another color |
| **Pulse** | 93 | the whole tree breathes with the bass and changes color on the beat, high notes glitter |
| **Loudness** | 94 | the tree fills from the foot up, the louder the higher |

*Equalizer* needs to know where the front is, so [set up the sides](getting-started.md#5-show-it-the-front-of-the-tree) first.

Without a computer the effects dance to a beat of their own, two beats a second. The line under the name on the phone says which it
is: *Dancing to the music* or *No sound yet, a beat of its own*. The small pictures on the page always show the beat of
their own.

Autoplay passes these effects by. To see all five in turn, press *Play this group one by one*. Brightness,
the current limit, the dimmed back and sparkles work as with any other effect; the speed has no influence.

## When it does not dance well

| What you see | What to do |
|---|---|
| *The microphone is switched off in the system* | on a Mac *System Settings → Sound → Input*: choose the microphone and turn the input volume up to about three quarters. A program or a key for video calls may have muted it |
| *The microphone is not allowed* | allow it in the address bar of the browser, on a Mac also in *System Settings → Privacy & Security → Microphone* |
| The columns hardly move | bring the computer closer to a speaker, raise the input volume, then *Sensitivity* |
| All columns stay high | lower *Sensitivity* or move away from the speaker |
| Columns jump, the tree does not | look at the line at the top of the page: is the garland connected, and is one of the five effects on? |
| The tree is late | Wi-Fi: move the router or the board, or put the computer on a cable |

The page finds the right scale by itself: the loudest of the last seconds is full light, and a hum that never changes, like
a fan, slowly counts as silence. After a change of volume give it ten seconds.

## How it works

```mermaid
flowchart LR
    room["Music<br/>in the room"] -.-> mic
    subgraph computer["Computer"]
        mic["Microphone"] --> page["Browser page<br/>spectrum → 16 bands,<br/>beats, scale"]
        page -->|"localhost"| program["music.py"]
    end
    program -->|"21 bytes, UDP,<br/>about 45 a second"| board["Board<br/>music.cpp"]
    board --> tree["350 lights"]
```

**Two parts, because neither can do it alone.** Only a browser gets the microphone with nothing to install, and it hands it
out to pages from `localhost` alone. But a browser cannot send UDP. So `music.py` serves the page and passes its numbers on.

**The board draws, the computer only listens.** Sending ready colors would take a thousand bytes for every frame, and a
lost one would show. This way a packet is 21 bytes, the picture stays smooth between packets, and everything the
garland knows about the tree still applies.

**A lost packet does no harm.** Levels are simply replaced by the next ones, and a beat is sent as a running count, so it
arrives with the following packet.

**A beat** is bass that is clearly louder than in the last half second and has risen fast, at most one in 270 ms. On test
recordings of 120 and 128 beats a minute the page counted 120 and 127.

| | |
|---|---|
| Bands | 16, equally wide to the ear, from 45 Hz to 13 kHz |
| Window of the spectrum | 2048 samples, 43 ms at 48 kHz |
| Range from dark to bright | 26 dB |
| Port on the board | UDP 2812 |
| Page on the computer | http://localhost:8290, `--port` changes it |

## Send your own sound

Anything that can send UDP can play the garland: a script, a music player, a mixing desk. One packet is 21 bytes to port
**2812**:

| Bytes | |
|---|---|
| 0–2 | `G`, `M`, and the version `1` |
| 3 | number of beats so far, wraps around after 255 |
| 4 | loudness of the whole, 0–255 |
| 5–20 | loudness of the 16 bands, lowest first, 0–255 |

Send 20 to 60 a second. Three seconds without any, and the effects return to a beat of their own.

```python
import socket, time
garland = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
for beat in range(20):                                    # a light that climbs through the bands
    levels = [255 if band == beat % 16 else 0 for band in range(16)]
    garland.sendto(b"GM\x01" + bytes([beat, 128, *levels]), ("girlyanda32.local", 2812))
    time.sleep(0.3)
```
