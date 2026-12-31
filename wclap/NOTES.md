# ChowKick

A WCLAP port of [ChowKick](https://github.com/Chowdhury-DSP/ChowKick) by Jatin Chowdhury (BSD 3-clause, release v1.2.0). It is
not an official build.

Build: `scripts/build-port.sh ../chowkick` in `circuit-forge`. It needs the submodules `modules/chowdsp_utils`,
`modules/chowdsp_wdf` and `modules/tuning-library`.

## What works

Tried by script in the kit's test page, in Chromium, WebKit and Firefox:

- every knob, button and menu, and the keyboard: its keys play, and notes from the host are shown
- the scope, which gets the module's output
- presets: the arrows and the menu, saving, saving again, deleting, copying and pasting, loading from a file and saving
  to one, also after reopening the editor
- tuning with SCL and KBM files, which are part of the state
- resizing, and loading a state with the editor open
- menus, presets, tuning, states and the size while the host has stopped the audio or never started it

The editor was compared with a picture that the unchanged original drew natively. The one in the manual is of version 1.1.0.

## Sound

The sound was compared natively with the unchanged original: 161 renders, the parameters and the states are identical to the bit.

The built module against the native original for x86-64, 158 renders of 1.9 s with the noise generator's seed fixed in both: 157
are identical to the bit, one differs by -82 dB.

With parameters that move while it plays, 413 renders against the original with the same maths functions as the module: at most
-113 dB, and -43 dB for changes near the last digit of a value. Against the original with macOS's maths functions a few renders
differ more, up to -5 dB: a last digit decides there whether a ramp starts again.

## What doesn't

- MTS-ESP is left out, as a sandbox can't reach the MTS-ESP library. The parameter "Use MTS" stays and does nothing, as in the
  original without a master.
- Presets are kept in a folder of the plugin's own. They are only kept between sessions if the host gives the plugin such a
  folder (not tested). "Go to Preset Folder" and "Choose Preset Folder" are left out, "Save Current Preset To File" is new.
- "Load Preset From File" also stores the preset in that folder, where the original only loads it. It replaces none: if there is
  another preset of that name, it becomes "MyPreset 2".
- The original's installers bring a library of tunings. It is not in the bundle, as many of its files name no licence, and the
  menu entry for a folder of tunings is left out. SCL and KBM files can be loaded one by one.
- The Tab key goes through the editor in another order than in the original, and a click on "Velocity" with Shift or another
  modifier key switches it, where the original ignores the click. Both came from the original's own version of foleys_gui_magic.
- There is no switch for OpenGL, the original shows it only where OpenGL is available. The log file is not written.
- "View Source Code", "View User Manual" and the link in the title open a new tab. A native host may ignore it.

Not tested: the page in a native host, long sessions.

## What was changed

- `CHOWKICK_HEADLESS` leaves out the editor, the log and the settings: `module.wasm` plays and has no editor, `ui.wasm` holds a
  second processor that is only edited and shown. For the module, `shim/headless` has a small stand-in for foleys_gui_magic.
- `PresetManager` has a folder of its own in the web editor, as on iOS. Files with any case of the extension are found, broken
  ones are left out, and a preset gets a legal file name while the menu shows its real one.
- `WebPresetsComp.h` is the preset menu without dialogs that block.
- A value in a preset that is no finite number becomes the parameter's default. The original takes it as it is.
- A scale without a description keeps its file's name (`Trigger.cpp`). In the original it is ignored after the state is loaded
  again. Here every tuning reaches the module as a state.
- Keyboard mappings whose reference note isn't within the first repetition of the map, such as 7 keys from 60 on and 69 = 440 Hz, had
  wrong pitches or silenced the synth for good, as the 2021 version of tuning-library reads outside of the mapping. `CMakeLists.txt`
  changes this in its copy. Mappings with numbers above 10000 are refused.
- A key without a positive, finite frequency keeps the last one of its voice. Keys above half the sample rate have the
  original's pitch, but the filter's damping no longer turns negative there, which could silence the synth for good.
- The menus of the bottom bar open above it, a page has no room below.
- The editor is built with a newer foleys_gui_magic, in `foleys_gui_magic`. Its `CHANGES.md` says what was changed there.
- `CMakeLists.txt` changes a few lines of chowdsp_utils in copies, for JUCE 8 and WebAssembly. xsimd uses its SSE4.1 code, with
  Emscripten's headers for it.

## Licences in the source tree

- The plugin is under the BSD 3-clause licence. Some of the chowdsp modules it uses are under GPL-3.0, and JUCE is under
  AGPL-3.0, so the bundle as a whole is too.
- tuning-library reads the lines of tuning files with a function from a gist without a licence. It isn't in the bundle:
  `shim/getline.h` is written anew, and `CMakeLists.txt` puts it into a copy of the library.
- chowdsp_utils reads the numbers of a version with a function from an answer on Stack Overflow, and joins strings with another,
  which nothing uses. Neither is in the bundle: `shim/version_number.h` is written anew from a specification, and `CMakeLists.txt`
  leaves both out of its copies.
- The submodule `modules/foleys_gui_magic` is free for non-commercial projects only and isn't used. The build has ffAudio's
  version of July 2023, which is under the BSD 3-clause licence, and nothing of the fork that ChowKick uses.
- One commit in this branch's history, `8cef61e`, has 268 lines from that fork, whose licence is only for non-commercial projects. They were
  taken out in `6340b00`, before the first release. Please don't reuse them from there.
