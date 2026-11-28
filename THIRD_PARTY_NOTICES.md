# Third-party notices

## Mutable Instruments eurorack firmware

The reverb algorithms in `Source/dsp/FxCore.h` and `Source/dsp/MIReverbs.h` are
ports of:

* `beads/dsp/fx/reverb.h`, `beads/dsp/fx/fx_engine.h`
* `clouds/dsp/fx/reverb.h`, `clouds/dsp/fx/fx_engine.h`
* `elements/dsp/fx/reverb.h`, `elements/dsp/fx/fx_engine.h`
* `stmlib` (SoftLimit, CosineOscillator behaviour)

from https://github.com/pichenettes/eurorack

```
Copyright 2014 Emilie Gillet.

Author: Emilie Gillet (emilie.o.gillet@gmail.com)

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
```

"Mutable Instruments", "Beads", "Clouds" and "Elements" are names used by
Mutable Instruments. Mutaverbs uses them only to say which module each reverb comes from.

## JUCE

Mutaverbs uses the JUCE framework (https://juce.com), which is downloaded at
build time. JUCE is available under the AGPLv3 or a commercial JUCE licence.
You can build it for personal use under JUCE's terms. If you distribute
the plugin, check that you meet JUCE's licensing (AGPLv3 means open-sourcing
your plugin, or get a JUCE licence; the free Personal tier covers small revenue).
