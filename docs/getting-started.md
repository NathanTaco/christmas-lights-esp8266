# Getting started

From an empty board to a tree that knows where its front is. About half an hour, most of it waiting for
the first build.

1. [Choose the board](#1-choose-the-board)
2. [Flash it](#2-flash-it)
3. [Join the Wi-Fi](#3-join-the-wi-fi)
4. [Tell it about the garland](#4-tell-it-about-the-garland)
5. [Show it the front of the tree](#5-show-it-the-front-of-the-tree)
6. [Update over Wi-Fi](#6-update-over-wi-fi)
7. [Move to another board](#7-move-to-another-board)

---

## 1. Choose the board

One line at the top of `platformio.ini`:

```ini
default_envs = esp8266   ; NodeMCU, D1 and other boards with an ESP-12F
default_envs = esp32     ; NodeMCU ESP32, ESP32 DevKit
```

Keep only one of them. For a Wemos D1 mini also change `board = nodemcuv2` to `board = d1_mini`.

It has to be decided at build time: the two chips run different machine code, so there is no switch for
it on the page.

## 2. Flash it

**In VS Code.** Install the extension **PlatformIO IDE**, open this folder, connect the board by USB and
press **→** (Upload) at the bottom of the window.

**In a terminal.**

```bash
pio run -t upload            # the board from default_envs
pio run -e esp32 -t upload   # or name it
pio device monitor           # what the board says, 115200 baud
```

> [!CAUTION]
> While the USB cable is in, the 5 V supply must be disconnected, and the other way round. The board
> alone runs from USB; the garland does not need to be connected for the first flash.

The first build downloads the compiler and the libraries and takes a few minutes, later ones take
seconds. The page needs no separate upload: every build packs `web/index.html` into the firmware.

## 3. Join the Wi-Fi

1. On the phone, join the network **Girlyanda-Setup**, password `girlyanda`.
2. A setup page opens. If it does not, go to `http://192.168.4.1`. Choose the home network and enter
   its password. Only 2.4 GHz networks work; both chips lack 5 GHz.
3. Put the phone back on the home network and open the garland:

| Board | Address |
|---|---|
| ESP8266 | **http://girlyanda.local** |
| ESP32 | **http://girlyanda32.local** |

If the name does not open, find the IP address in the router's list of devices, where the garland goes by the
same name. Reserve that address in the router, so that it does not change.

What the board does about the network, and when the setup page comes back:

```mermaid
flowchart LR
    start(("power on")) -->|"network saved"| C["<b>Connecting</b><br/>up to 30 s"]
    start -->|"nothing saved"| S["<b>Setup page</b><br/>Girlyanda-Setup"]
    C -->|"joined"| O["<b>Online</b><br/>the page works"]
    C -->|"no success"| S
    S -->|"network chosen"| O
    S -.->|"every 2 min, if nobody<br/>is on the setup page"| C
    O -.->|"Change Wi-Fi network"| S
```

The lights never wait for any of this. After a power cut the garland boots long before the router does,
so it keeps going back to the saved network by itself.

## 4. Tell it about the garland

Not on the tree yet? [Winding the tree](winding.md) helps with the number of turns and the cables.

Open *Settings*, the button with two sliders at the bottom right.

| Where | What |
|---|---|
| **Power and color → Current limit** | 60 % of what the supply gives, or more once you [know your lights](lights.md#current). It starts at 2000 mA, which looks dim |
| **Tree: front and back → Lights** | how many lights are on the wire, if fewer than 350 |

Then run *Settings → Calibration → Cycle all colors*. It has to show red, green, blue and white in turn. If the order is
different, or the lights have another chip: [Setting up the lights](lights.md#check-every-color).

## 5. Show it the front of the tree

Press **Set up the sides** in *Tree: front and back*, or **Set up** in the hint on the home screen, and stand
where people usually look at the tree from. It takes about two minutes.

<table>
<tr>
<td width="20%"><img src="images/wizard-1.webp" alt="Step 1: where is the white light, at the top or at the foot"></td>
<td width="20%"><img src="images/wizard-2.webp" alt="Step 2: catch the light in front"></td>
<td width="20%"><img src="images/wizard-3.webp" alt="Step 3: which way does the light run"></td>
<td width="20%"><img src="images/wizard-4.webp" alt="Step 4: move the light until it faces you"></td>
<td width="20%"><img src="images/wizard-5.webp" alt="Step 5: which part of the tree is visible"></td>
</tr>
<tr>
<td><b>1.</b> Is the first light at the top or at the foot? Hidden ones can be skipped, they stay dark.</td>
<td><b>2.</b> A light walks along the lowest turn. Stop it when it faces you, then fine-tune.</td>
<td><b>3.</b> Say which way it runs, left or right.</td>
<td><b>4.</b> The light climbs. Bring it back to face you, on about five turns.</td>
<td><b>5.</b> Stretch the white part to the edges of what guests can see.</td>
</tr>
</table>

From these few lights the garland works out the number of turns and the place of every other light. How:
[Architecture → Where every light hangs](architecture.md#where-every-light-hangs).

Run the wizard again after rewinding the garland or turning the tree. Changing the number of lights or
the end the wire starts from drops the old marks, because they no longer fit.

## 6. Update over Wi-Fi

The first firmware goes over USB. After that the board can stay on the tree. The phone or computer has to be in the
same home network.

### Once: set a password

Open *Settings → Backup, updates and Wi-Fi*. Until a password is set, updates over Wi-Fi are closed for everybody.

<img src="images/settings.webp" alt="Settings, with Backup, updates and Wi-Fi as the last but one row" width="240"> <img src="images/update-1.webp" alt="New firmware over Wi-Fi: a field for the new password and the button Set password" width="380">

> [!IMPORTANT]
> The password crosses the home network unencrypted. Do not reuse one from anywhere else.

### Every time, from the terminal

One command builds the firmware and sends it:

```bash
tools/update.sh                      # girlyanda.local
tools/update.sh girlyanda32.local    # any other address
```

It asks the garland which board it is, builds that version, and then asks for the password, which is not shown while
you type. On a Mac it asks only the first time and then keeps the password in the Keychain:

```
Building for esp8266
...
Flash: [=====     ]  52.3% (used 546155 bytes from 1044464 bytes)
========================= [SUCCESS] Took 1.55 seconds =========================
Password for updates (set on the garland page):
Done, the garland is restarting.
The password is in the Keychain now, next time nobody will ask.
```

Programs you run yourself can read it there. To have the Mac forget it:

```bash
security delete-generic-password -s garland-update
```

### Every time, from the page

Build with `pio run`. The file is `.pio/build/esp8266/firmware.bin` or `.pio/build/esp32/firmware.bin`. The folder `.pio`
is hidden: on a Mac press **⌘ ⇧ .** in the file dialog to see it.

<table>
<tr>
<td width="33%"><img src="images/update-2.webp" alt="The file firmware.bin is chosen and the password typed"></td>
<td width="33%"><img src="images/update-3.webp" alt="Sending: 45 %. Keep the garland on."></td>
<td width="33%"><img src="images/update-4.webp" alt="Done, the garland is restarting. This page will reload by itself."></td>
</tr>
<tr>
<td><b>1.</b> Choose the file, type the password, press <b>Update</b>.</td>
<td><b>2.</b> Wait. The picture on the tree stands still meanwhile.</td>
<td><b>3.</b> The garland goes dark, restarts, and the page reloads after 15 seconds.</td>
</tr>
</table>

The line *Version … is installed* above the form then shows the new number. Do not cut the power while the garland restarts.

### If it is refused

<img src="images/update-wrong.webp" alt="This file does not fit. It has to be firmware.bin built for ESP8266." width="380">

The old version stays in place until the new one has arrived completely. A file that is cut short, is not firmware, or
is built for the other board is not accepted, and nothing changes. After a wrong password wait 3 seconds. More in
[Troubleshooting](troubleshooting.md#updates).

> [!NOTE]
> Garlands with version 2.3 or older do not check the board yet. Send them files for the ESP8266 only; `tools/update.sh`
> does so by itself.

### Forgot the password?

Erase everything over USB and start again, Wi-Fi and own effects included:

```bash
pio run -t erase
pio run -t upload
```

## 7. Move to another board

1. On the old one: *Backup, updates and Wi-Fi → Save to a file*.
2. Change `default_envs`, move the wires as in [Hardware](hardware.md#wiring), flash the new board over USB.
3. On the new one: *Restore from a file*.

All settings, favorites and own effects come along. The Wi-Fi network and the update password do not;
set them again. The two boards have different names on the network, so both can be online at once.
