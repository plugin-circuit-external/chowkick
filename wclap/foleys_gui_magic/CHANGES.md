# Where this copy comes from

https://github.com/ffAudio/foleys_gui_magic, commit 7703def6bb276b23033d7d1168ea1ad5c5a4fbf0 (2023-07-31),
by Daniel Walz, Foleys Finest Audio, under the BSD 3-clause licence in LICENSE.md. `Editor`, the module's own GUI editor, is left out.

ChowKick 1.2.0 uses https://github.com/Chowdhury-DSP/foleys_gui_magic, commit 90ecb1128646cb377137985fb8608b826ae8befd, whose
code from 2020 is free for non-commercial projects only. None of it is here that isn't in the commit above as well. The fork's
own changes were carried over, its LICENSE.md is the one from 2020 and says nothing else about them:

By Jatin Chowdhury, 2020-2022:

- keyboard focus and accessibility: tab bars, groups, names, the arrow and other keys of a slider
- sliders: size of the text box, no second finger or mouse
- text buttons: a second text, no clicks with modifier keys
- `enabled`, `default-height`, `group`, `setIdsToIgnore`, bold captions, the parameter under the mouse for the host

By Kai Mikkelsen, 2022:

- captions that grow with the editor (`default-height`)
- only the plots are drawn again when they change, not all of the view

Changed here for WebAssembly and JUCE 8:

- constructors with the processor's AudioProcessorValueTreeState and with the XML, as the fork's users call them. The editor's
  size stays in the processor's state
- a container paints its background once and takes neither clicks nor the keyboard's focus
- a button with a parameter that is no radio button doesn't set it to 0
- without juce_cryptography the application settings are not in a file; FOLEYS_ENABLE_TOOLTIP_WINDOW
- captions have a space of 3 pixels at the sides, the web page's font is wider
