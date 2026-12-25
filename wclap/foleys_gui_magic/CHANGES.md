# Where this copy comes from

https://github.com/ffAudio/foleys_gui_magic, commit 7703def6bb276b23033d7d1168ea1ad5c5a4fbf0 (2023-07-31),
by Daniel Walz, Foleys Finest Audio, under the BSD 3-clause licence in LICENSE.md. `Editor`, the module's own GUI editor, is left out.

ChowKick 1.2.0 itself uses a fork of the version from 2020, which is free for non-commercial projects only. Nothing of it is here.

Changed for ChowKick, WebAssembly and JUCE 8:

- constructors with the processor's AudioProcessorValueTreeState and with the XML. The editor's size stays in the processor's state
- bold captions, with a space of 3 pixels at the sides, as the web page's font is wider
- `name` in the XML is the component's name
- FOLEYS_ENABLE_TOOLTIP_WINDOW, 0 for a plugin that shows the tooltips in a place of its own
- a container paints its background once and takes neither clicks nor the keyboard's focus
- a button with a parameter that is no radio button doesn't set it to 0
- items stay accessible if the XML doesn't say otherwise
- the editor's largest size doesn't depend on the screen
- without juce_cryptography the application settings are not in a file
