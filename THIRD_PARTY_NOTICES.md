# Third-party components and licensing

**Parallax64 // Op4Flix source code** (everything in `Source/`, `Tests/`, `CMakeLists.txt`):
MIT License, (c) 2026 Flix / Parallax64 - see [LICENSE](LICENSE).

**Binaries (VST3 / Standalone) built from this repository are a combined work with JUCE and are
therefore distributed under the GNU Affero General Public License v3 (AGPLv3).**
MIT code may be combined with AGPLv3 code; the combined binary must follow the AGPLv3, which includes
offering the complete corresponding source (this repository) to every recipient of the binary.
Anyone who wants to ship binaries without the AGPLv3 obligations needs a commercial JUCE licence
from the JUCE vendor.

| Component | Used for | Licence | Included in repo |
|---|---|---|---|
| [JUCE](https://juce.com) | framework (audio, GUI, plugin wrappers) | AGPLv3 or commercial JUCE licence | no (external, `-DP64_JUCE_DIR`) |
| VST3 SDK (bundled with JUCE) | VST3 plugin format | see JUCE's licence notes (Steinberg VST3 licence / GPLv3) | no |
| Steinberg ASIO SDK | optional ASIO audio driver support, Windows standalone | Steinberg ASIO licence (GPLv3 option in recent SDKs) | no (external, `-DP64_ASIO_SDK_DIR`); a binary built with ASIO must also meet the ASIO SDK terms |
| IBM Plex Mono (Regular, Bold) | user interface font | SIL Open Font License 1.1 | yes, `Resources/fonts/` (text: `Resources/fonts/OFL.txt`) |

"VST" is a trademark of Steinberg Media Technologies GmbH.

This file is a good-faith summary, not legal advice. Check the licence terms of each component yourself
before distributing binaries.
