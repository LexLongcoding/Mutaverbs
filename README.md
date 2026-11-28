# Mutaverbs

A stereo reverb plugin (VST3 / AU / Standalone) with the reverbs from three
Mutable Instruments modules: **Beads**, **Clouds** and **Elements**. An endless
**Morph** knob blends between them, and every control supports MIDI learn.

![UI](docs/mutaverbs_ui.png)

**[Download the latest release](../../releases/latest)** (Windows & macOS), then read the
**[User Manual](MANUAL.md)** for installation, controls, MIDI learn and patch ideas.

## The three reverbs

All three use the Griesinger/Dattorro topology Emilie Gillet wrote for the
modules. Each engine keeps its module's own constants:

| | Beads | Clouds | Elements |
|---|---|---|---|
| Delay lengths | 150 … 6312 | 113 … 4782 (smallest room) | 150 … 6312 |
| Native rate | 48 kHz | 32 kHz | 32 kHz |
| Tank modulation | both long delays modulated (6261/50, 4460/40) | one delay modulated (4680/100) | one delay modulated (6211/100) |
| Tank storage (Vintage on) | 16-bit | **12-bit** (grainier, slightly shorter tail) | 16-bit |
| Gain staging | input 0.2·(1−0.333·t), output 0.4/input | input 0.2, tank write ×2 | input 0.2, tank write ×2 |

Delay lengths, offsets and LFO depths are scaled from each module's native rate to
your session's sample rate. Decay times and tone stay the same at 44.1, 48 and
96 kHz; `tests/dsp_test.cpp` checks this.

## Controls

| Control | What it does |
|---|---|
| **Morph** (big moon) | Endless encoder. Beads at 12 o'clock, Clouds at 4, Elements at 8. Turning blends the two nearest engines with an equal-power crossfade and wraps all the way round. All three tanks run all the time, so tails carry through while you morph. Drag up/right = clockwise, Shift = fine, mouse wheel works, double-click jumps to the next engine. |
| Decay | Reverb time, mapped onto each module's firmware range |
| Damping | Tank low-pass (each module's own range; 50 % ≈ the module's default) |
| Diffusion | Allpass coefficient; 50 % = the module's own value (0.625, or 0.7 for Clouds) |
| Shimmer | LFO modulation depth: 0 % = static, 50 % = the module's depth, 100 % = 3× |
| Drive | Gain into the reverb only, through the modules' `SoftLimit` saturator |
| Mix | Dry/wet, using Beads' constant-ish-power law |
| Output | Output level |
| Freeze | Infinite hold, the way Elements does it (time = 1, input = 0, no damping) |
| Vintage | On: emulates each module's tank bit depth. Off: clean float |

## MIDI learn

* **Right-click** any control → *MIDI Learn*, then move a knob or fader on your
  controller. Or click **MIDI LEARN** in the header, click a control, move a controller,
  and repeat for as many controls as you like. Esc or clicking the button again leaves learn mode.
* Right-click → **CC mode** sets how that CC is read:
  * *Absolute (0-127)*, for normal knobs and faders
  * *Relative (64 = 0)* or *Relative (2's comp)*, for **endless encoders**. On
    Morph this spins it all the way round, past Beads and back again.
* Mappings are channel-specific, each CC drives one control, and the mappings
  are saved with your session/preset.
* Your DAW needs to send MIDI to the plugin. In Ableton, put Mutaverbs on an
  audio track and route a MIDI track's output to it. In Logic, load it as a MIDI-controlled effect.
  In Reaper/Bitwig/Cubase, route a MIDI track to it.

## Building

You need CMake ≥ 3.22 and a C++17 compiler (Xcode on macOS, Visual Studio 2022 on Windows).
JUCE 8 downloads automatically.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The plugins end up in `build/Mutaverbs_artefacts/Release/` (VST3, AU on macOS,
and a Standalone app). Copy them to your plugin folder:

* macOS: `~/Library/Audio/Plug-Ins/VST3/` and `~/Library/Audio/Plug-Ins/Components/`
* Windows: `C:\Program Files\Common Files\VST3\`
* Linux: `~/.vst3/`

Already have JUCE? Use `-DJUCE_PATH=/path/to/JUCE`. Want the plugin copied
automatically? Set `COPY_PLUGIN_AFTER_BUILD TRUE` in `CMakeLists.txt`.

**Linux** needs the usual JUCE packages:
`libasound2-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libfreetype6-dev libfontconfig1-dev`.

### Tests

```bash
g++ -O2 -std=c++17 -ISource tests/dsp_test.cpp -o dsp_test && ./dsp_test
cmake -B build -DMUTAVERBS_BUILD_HOST_TEST=ON && cmake --build build --target mutaverbs_host_test
```

`dsp_test` renders impulse responses and checks decay times, sample-rate
invariance, freeze stability and the morph's wrap/equal-power law.
`host_test` runs MIDI learn through `processBlock`, checks relative-encoder wrap and
state save/restore, and renders the UI to PNG.

## Notes on accuracy

* The reverb **cores** (topology, delay lengths, modulation, gain staging, storage
  format, Elements' freeze) come straight from the firmware sources.
* The **knob ranges** come from how each module's firmware drives its reverb
  (Clouds `granular_processor.cc`, Elements `part.cc`). The Beads ranges
  for decay and damping are an estimate, because I couldn't read the Beads
  processor file that sets them. The Beads core itself is exact.
* On the hardware, one REVERB knob moves several of these together. Here they
  are separate controls, with the module's own value at the centre where that makes sense.
* The modules ran their converters at 32/48 kHz. Mutaverbs scales the design to
  your rate instead of resampling, so very high sample rates keep content above 16 kHz
  that the modules never had.

## License

Mutaverbs is MIT licensed. The reverb algorithms are ports of Mutable
Instruments code, © Emilie Gillet, MIT licensed. See `THIRD_PARTY_NOTICES.md`.
Mutaverbs is an independent project, not affiliated with or endorsed by Mutable Instruments.
