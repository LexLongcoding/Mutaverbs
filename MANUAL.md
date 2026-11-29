# Mutaverbs: User Manual

**Version 1.0**: three Mutable Instruments reverbs, one endless morph knob.

---

## Contents

1. [What Mutaverbs is](#1-what-mutaverbs-is)
2. [Installing](#2-installing)
3. [Quick start](#3-quick-start)
4. [The interface](#4-the-interface)
5. [The three reverbs](#5-the-three-reverbs)
6. [Morph: the endless knob](#6-morph-the-endless-knob)
7. [Controls reference](#7-controls-reference)
8. [MIDI learn](#8-midi-learn)
9. [Getting MIDI into the plugin (by DAW)](#9-getting-midi-into-the-plugin-by-daw)
10. [Patch ideas](#10-patch-ideas)
11. [Tips](#11-tips)
12. [Troubleshooting](#12-troubleshooting)
13. [Specifications](#13-specifications)
14. [Credits & license](#14-credits--license)

---

## 1. What Mutaverbs is

Mutaverbs is a stereo reverb with three engines, each ported from the open-source
firmware of a Mutable Instruments Eurorack module:

* **Beads**: the texture synthesizer's reverb
* **Clouds**: the granular processor's reverb
* **Elements**: the modal voice's reverb

The three share a family design (the Griesinger/Dattorro "figure-eight" tank). Each one
keeps its module's own delay lengths, modulation, gain staging and even the bit depth its
memory stored audio at, so they sound different.

Instead of a mode switch, Mutaverbs has a **Morph** knob that turns endlessly. Each
engine owns a third of the circle, and anywhere in between you hear a blend of two of them.
All three engines run all the time, so you can morph *while a tail is ringing*.

Every control can be assigned to a MIDI controller with **MIDI learn**, including
endless encoders for the Morph knob.

---

## 2. Installing

Download the zip for your system from the **Releases** page of the GitHub repository.

### Windows

1. Unzip `Mutaverbs-Windows.zip`.
2. Copy the **`VST3\Mutaverbs.vst3`** folder (the whole folder) into
   `C:\Program Files\Common Files\VST3\`
   Windows will ask for administrator permission.
3. Open your DAW and rescan plugins. Mutaverbs appears under the manufacturer **Mutaverbs**.

There's also **`Standalone\Mutaverbs.exe`**, which runs without a DAW. It's handy for a quick test:
open it, click **Options**, pick your audio device, and play audio through it.

> Windows SmartScreen may warn that the app is from an unknown publisher, because the build is
> not code-signed. Click **More info → Run anyway**. This only affects the standalone `.exe`.

### macOS

1. Unzip `Mutaverbs-macOS.zip`.
2. Copy the plugins:
   * `VST3/Mutaverbs.vst3` → `~/Library/Audio/Plug-Ins/VST3/`
   * `AU/Mutaverbs.component` → `~/Library/Audio/Plug-Ins/Components/`
   (In Finder: **Go → Go to Folder…** and paste the path. `~` is your home folder.)
3. The builds are not notarized by Apple, so macOS will block them. Open **Terminal** and run:
   ```
   xattr -cr ~/Library/Audio/Plug-Ins/VST3/Mutaverbs.vst3
   xattr -cr ~/Library/Audio/Plug-Ins/Components/Mutaverbs.component
   ```
4. Restart your DAW. In Logic, Mutaverbs is in **Audio Units → Mutaverbs**. Load it as a
   **MIDI-controlled effect** if you want MIDI learn (see §9).

---

## 3. Quick start

1. Put Mutaverbs on a track or an effects/return bus.
   * **On a track (insert):** use the **Mix** knob to set how much reverb you hear.
   * **On a return/aux bus:** turn **Mix** to 100 % and control the amount with your sends.
2. Play something. You're hearing the default: **Clouds**, medium decay, 35 % mix.
3. **Drag the big moon** up or to the right. The reverb morphs Clouds → Elements → Beads →
   Clouds… and keeps going round.
4. Shape it with **Decay** (length), **Damping** (darkness) and **Shimmer** (movement).
5. Hit **Freeze** to hold the current tail forever. Play over it, then release.

---

## 4. The interface

![Mutaverbs](docs/mutaverbs_ui.png)

| Area | What's there |
|---|---|
| **Header** | **VINTAGE** switch and **MIDI LEARN** button |
| **Left panel** | The **Morph** knob. The coloured outer ring shows the three engines (pink = Beads, cyan = Clouds, violet = Elements). Underneath, the readout shows the current blend (e.g. `CLOUDS 74 \| ELEMENTS 26`) and any MIDI assignment. |
| **Right panel** | **Decay, Damping, Diffusion, Shimmer** (top row); **Drive, Mix, Output** and **Freeze** (bottom row) |
| **Status bar** | Hints, learn prompts, and the last MIDI CC received (useful for checking your controller is getting through) |

**Knob basics** (all knobs except Morph):

* Drag **up/down** to turn.
* **Double-click** to reset to the default.
* The moon in each knob shows its position: the lit side faces the pointer.
* The value appears under the knob. A small `CC21` badge means it's MIDI-mapped.

---

## 5. The three reverbs

| | **Beads** | **Clouds** | **Elements** |
|---|---|---|---|
| Position on Morph | 12 o'clock | 4 o'clock | 8 o'clock |
| Colour | pink | cyan | violet |
| Space | Tighter tank | Medium tank | Largest tank, longest tails |
| Movement | **Both** tank delays modulated, so it's lush and chorused | One tank delay modulated (deep), more of a gentle drift | One tank delay modulated, smooth and stable |
| Grain (Vintage on) | 16-bit, clean | **12-bit**, slightly gritty, and tails fade a touch sooner | 16-bit, clean |
| Character | Shimmery, wide, animated | Dense and dark, a little lo-fi | Big, open, cathedral-like |

**Beads.** The most "alive" of the three. Both halves of the tank wobble independently,
which gives a chorused width that suits pads, plucks and anything you want to
sound like it's floating. Its tank is the tightest, so it stays clear even at long decays.

**Clouds.** The classic. Its memory stored audio at 12 bits, and with **Vintage** on
you hear that faint grain and a tail that fades out a little early instead of hanging
on. It suits drums, textures, and making things sound like they live inside a module.

**Elements.** The biggest space. The longest delay lines and the longest decay range make
it the one for washes, drones and huge ambient tails. It's also where the **Freeze** behaviour
comes from.

---

## 6. Morph: the endless knob

The Morph knob has **no start or end**. Keep turning and it comes back round.

```
                 BEADS (12 o'clock)
                /                  \
   ELEMENTS (8) ——————————————————— CLOUDS (4)
```

* At an engine's marker you hear **only that engine**.
* Between two markers you hear an **equal-power crossfade** of those two. Halfway
  between Clouds and Elements is 50/50, and so on. The overall level stays steady as you turn.
* **Going round is seamless:** past Elements you're blending into Beads, then Clouds…

### Using it

| Action | Result |
|---|---|
| Drag **up** or **right** | Clockwise (Beads → Clouds → Elements → Beads…) |
| Drag **down** or **left** | Anticlockwise |
| Hold **Shift** while dragging | Fine adjustment |
| **Mouse wheel** | Step round the circle |
| **Double-click** | Jump to the next engine |

One full revolution is roughly 420 pixels of drag.

### Why morphing sounds good here

All three reverbs always run in the background with the same input. When you
turn Morph you aren't switching reverbs and cutting off a tail. You fade between three
tails that are all already ringing. That means you can play a chord, then sweep the knob, and
hear the *same* tail change character.

### Automation

In your DAW, Morph is a normal 0–100 % parameter: 0 % = Beads, 33 % = Clouds, 67 % = Elements,
100 % = Beads again. A ramp from 0 to 100 % goes all the way round once. Mutaverbs smooths
the jump when automation wraps from 100 % back to 0 %, so you don't hear a sweep backwards
through every engine.

---

## 7. Controls reference

Each engine gets these controls *translated into its own firmware's range*, so the same knob
setting gives each engine its own natural version of "medium decay".

| Control | Range | Default | What it does |
|---|---|---|---|
| **Morph** | endless | Clouds | Blends between the engines (§6). |
| **Decay** | 0–100 % | 50 % | Reverb length. Low = a short room, high = very long ambient tails (well over 10 seconds on Elements at 100 %). |
| **Damping** | 0–100 % | 50 % | How fast highs die away. 0 % = bright, 100 % = dark. 50 % is close to each module's default tone. |
| **Diffusion** | 0–100 % | 50 % | How smeared the reverb is. Low = you hear more distinct early echoes (grainy, "pingy"). High = smoother and denser. 50 % = the module's own setting. |
| **Shimmer** | 0–100 % | 50 % | Depth of the slow internal modulation. 0 % = static and metallic, 50 % = the module's own amount, 100 % = 3× deeper (seasick, chorused, pitch-wobbly). |
| **Drive** | −12 to +18 dB | 0 dB | Level going *into* the reverb only (your dry signal is untouched). Above 0 dB it pushes the modules' soft-saturation stage, so the reverb gets thicker and more compressed. |
| **Mix** | 0–100 % | 35 % | Dry/wet balance. 0 % = dry only, 100 % = reverb only. Use 100 % on a return bus. |
| **Output** | −24 to +12 dB | 0 dB | Final level. |
| **Freeze** | on/off | off | Holds the tank forever: no new input goes in, nothing decays. Play over the frozen pad and turn it off to let the tail die away naturally. Morph still works while frozen. |
| **Vintage** | on/off | on | On: emulates each module's memory bit depth (Clouds 12-bit, Beads/Elements 16-bit). Off: clean floating-point. Mostly audible on Clouds. |

---

## 8. MIDI learn

Any control (all knobs, Morph, Freeze and Vintage) can follow a MIDI CC.

### Method 1: right-click

1. **Right-click** the control → **MIDI Learn**. The control pulses pink and the status bar says
   *"Move a knob or fader on your controller…"*
2. Move a knob, fader or button on your controller. Done. A `CC` badge appears under the control.

### Method 2: learn mode (for mapping lots of controls)

1. Click **MIDI LEARN** in the header. Every learnable control gets a faint outline.
2. Click a control, then move a controller knob. Repeat for as many controls as you want.
3. Click **MIDI LEARN** again (or press **Esc**) to leave learn mode.

### The right-click menu

| Item | What it does |
|---|---|
| **MIDI Learn / Cancel MIDI Learn** | Start or stop learning for this control |
| **Clear mapping** | Remove this control's CC |
| **CC mode →** | How the CC is read (see below) |
| **Clear all MIDI mappings** | Remove every mapping |

### CC modes: knobs, faders and endless encoders

| Mode | Use it for | Behaviour |
|---|---|---|
| **Absolute (0-127)** *(default)* | Normal knobs and faders | CC value = position. On Morph, 0→127 sweeps one full circle. |
| **Relative (64 = 0)** | Endless encoders that send 65, 66… for clockwise and 63, 62… for anticlockwise. Also called "binary offset" or "relative 2". | Each click nudges the control. **On Morph it spins forever in either direction.** |
| **Relative (2's comp)** | Endless encoders that send 1, 2… for clockwise and 127, 126… for anticlockwise. Also called "relative 1" or "signed bit 2". | Same as above. |

**How to tell which relative mode your encoder needs:** map it, set *Relative (64 = 0)*, and
turn it. If the control moves smoothly the right way, you're done. If it jumps or only moves one way,
switch to *Relative (2's comp)*. The status bar's "last CC" readout helps here too.

> **Tip:** the best match for Morph is an endless encoder in a relative mode, which gives
> you the same never-ending turn as the on-screen knob.

### Good to know

* Mappings are **per MIDI channel**. A CC on channel 2 won't move a control learned on channel 1.
* Each CC drives **one** control. Learning a CC that's already in use moves it to the new control.
* **Buttons** (Freeze, Vintage): CC value 64 or above = on, below 64 = off. Momentary buttons on your
  controller give momentary freeze. Toggle buttons latch it.
* Mappings are **saved with your project and presets** and come back when you reopen.
* MIDI moves the parameter just like your mouse does, so your DAW can record it as automation.

---

## 9. Getting MIDI into the plugin (by DAW)

Mutaverbs is an audio effect that also *listens* to MIDI. Most DAWs need you to route MIDI to
it explicitly. If the status bar never shows "last CC …" when you move your controller,
MIDI isn't reaching the plugin.

**Ableton Live**
1. Put Mutaverbs on an audio track (or return).
2. Create a MIDI track. Set its input to your controller and **Monitor → In**.
3. Set the MIDI track's **MIDI To** to the audio track, then choose **Mutaverbs** in the
   second dropdown.

**Bitwig Studio**
Put Mutaverbs on a track and add a **Note Receiver** or a MIDI track routed to it. Or use a
**MIDI** device in the chain that sends your controller's CCs to Mutaverbs.

**Reaper**
Insert Mutaverbs on a track and **arm the track with MIDI input** from your controller
(record-arm + monitoring on, input = your MIDI device). Or send MIDI from another track via
the routing window.

**FL Studio**
In the Mutaverbs wrapper window, open **settings (gear icon)** and set **MIDI → Input port**
to a port number. In **Options → MIDI Settings**, give your controller the **same port number**.

**Cubase / Nuendo**
Cubase sends an instrument track's MIDI only to the instrument, never to its insert effects,
so Mutaverbs needs its own MIDI track, even when it's an insert on a synth track:
1. **Project → Add Track → MIDI**.
2. In the new track's Inspector set **Input Routing** to your controller (or All MIDI Inputs)
   and **Output Routing** to **Mutaverbs** (listed as e.g. `Mutaverbs - Spire - Insert 1`).
3. Turn on **monitoring** (speaker icon) on that MIDI track, or record-enable it.
4. Move a knob: the status bar should show "last CC …".
If Mutaverbs isn't in the Output Routing list, remove and re-insert it.

**Logic Pro**
Insert Mutaverbs as an **Audio FX** for normal use. For MIDI learn, load it on a software-instrument
track as a **MIDI-controlled Effect** (Audio Units → Mutaverbs) and use the side-chain menu
for the audio you want to process.

**Studio One**
Route an Instrument track (input = your controller) to Mutaverbs as its output.

**Standalone app**
Click **Options** and enable your MIDI controller under MIDI inputs.

> **Alternative:** your DAW's own MIDI mapping or automation (e.g. Ableton's MIDI Map mode) also
> works, because every Mutaverbs control is a normal plugin parameter. The built-in MIDI learn is
> mainly for relative encoders and for keeping mappings inside the plugin.

---

## 10. Patch ideas

Settings are listed as *Morph / Decay / Damping / Diffusion / Shimmer / Mix*.

| Name | Settings | Notes |
|---|---|---|
| **Module room** | Clouds / 20 % / 60 % / 50 % / 30 % / 25 % | Short, dark, a little grainy. Glues drums and percussion. |
| **Floating pad** | Beads / 70 % / 35 % / 65 % / 70 % / 45 % | Wide and chorused. Put it on synth pads and keys. |
| **Cathedral** | Elements / 90 % / 45 % / 75 % / 40 % / 100 % (return bus) | Enormous, slow tail. |
| **Grain cloud** | Clouds / 75 % / 70 % / 15 % / 50 % / 50 %, Drive +9 dB | Low diffusion and drive give a gritty, echoey texture. |
| **Seasick** | Beads / 60 % / 40 % / 50 % / 100 % / 50 % | Deep modulation, pitch-wobbly tails. |
| **Infinite drone** | Elements / 100 % / 30 % / 80 % / 50 % / 100 % → **Freeze** | Play a chord, freeze it, then slowly turn Morph to recolour the frozen pad. |
| **Spinning tail** | Any / 80 % / 40 % / 60 % / 60 % / 50 % | Map Morph to a relative encoder and spin it during the tail. |

---

## 11. Tips

* **Morph during tails.** Since all three engines are always running, the most distinctive thing
  Mutaverbs does is change a reverb's *character* mid-tail. Automate Morph slowly across a
  section, or ride it live on an encoder.
* **Freeze + Morph.** Freeze stops new sound and decay in all three tanks at once. Turning Morph
  while frozen crossfades between three frozen versions of the same moment.
* **Drive for density.** A few dB of Drive into a long Elements reverb fills it out without
  touching your dry sound.
* **Damping vs. EQ.** Damping darkens the tail *as it decays* (highs die faster), which sounds
  more natural than EQing the output.
* **Vintage off** if you want Clouds' room shape without the grain.
* **Mono sources** are fine: the reverbs sum the input to mono (like the modules) and
  return a wide stereo tail.

---

## 12. Troubleshooting

| Problem | Fix |
|---|---|
| Plugin doesn't show up | Make sure you copied the whole `Mutaverbs.vst3` *folder* (Windows) / bundle (Mac) into the right folder, then rescan. Mac: run the `xattr` commands in §2. |
| MIDI learn does nothing | Check the status bar: if "last CC" never appears, MIDI isn't reaching the plugin. See §9 for your DAW. |
| Controller moves the wrong control | Right-click → *Clear all MIDI mappings* and re-learn. Remember each CC only drives one control. |
| Encoder jumps or only goes one way | Change **CC mode** to the other relative mode (§8). |
| Encoder moves Morph in big jumps | It's set to *Absolute*. Switch to a *Relative* mode. |
| Reverb is too quiet | Raise **Mix**, or **Drive**. On a return bus set Mix to 100 %. |
| Distortion | Lower **Drive**. Very hot input plus high Drive saturates on purpose. |
| Tail cuts off early on Clouds | That's the 12-bit Vintage emulation. Turn **Vintage** off for full-length tails. |
| Frozen sound won't stop | Turn **Freeze** off. The tail then decays at the current Decay setting. |
| Mac: "can't be opened" / "damaged" | Run the `xattr -cr` commands in §2. |

Found a bug? Open an issue on the GitHub repository with your DAW, OS and steps to reproduce.

---

## 13. Specifications

* **Formats:** VST3 (Windows, macOS), AU (macOS), Standalone (Windows, macOS)
* **Channels:** stereo in / stereo out (mono in → stereo out supported)
* **Sample rates:** any (44.1–192 kHz). Delay lengths, modulation and damping are
  rescaled from each module's native rate so the sound doesn't change with sample rate.
* **Latency:** zero
* **Tail length reported to host:** 20 s
* **MIDI:** CC learn on all 10 parameters, per channel, absolute and two relative modes
* **CPU:** three reverb tanks always running (light: comparable to one typical algorithmic reverb)

---

## 14. Credits & license

The reverb algorithms are ports of the **Mutable Instruments** eurorack firmware by
**Emilie Gillet** (https://github.com/pichenettes/eurorack), released under the MIT license.
"Mutable Instruments", "Beads", "Clouds" and "Elements" are used only to say where each
algorithm comes from. Mutaverbs is an independent project, not affiliated with or
endorsed by Mutable Instruments.

Built with **JUCE** (https://juce.com).

Mutaverbs is released under the MIT license. See `LICENSE` and `THIRD_PARTY_NOTICES.md`.
