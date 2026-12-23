# Third-party components and licensing

**Parallax64 // Op4Flix** (source code and binaries): GNU Affero General Public License v3 or later,
(c) 2026 Flix / Parallax64 - see [LICENSE](LICENSE) and [NOTICE](NOTICE). Releases before 0.3.99 stated MIT
for the source; from 0.3.99 on the whole project is AGPLv3, which is also what JUCE's open-source
licence requires for the combined plugin. Recipients of a binary must be offered the complete corresponding
source (this repository).

| Component | Used for | Licence | Included in repo |
|---|---|---|---|
| [JUCE](https://juce.com) | framework (audio, GUI, plugin wrappers) | AGPLv3 or commercial JUCE licence | no (external, `-DP64_JUCE_DIR`) |
| VST3 SDK (bundled with JUCE) | VST3 plugin format | see JUCE's licence notes (Steinberg VST3 licence / GPLv3) | no |
| Steinberg ASIO SDK | optional ASIO audio driver support, Windows standalone | Steinberg ASIO licence (GPLv3 option in recent SDKs) | no (external, `-DP64_ASIO_SDK_DIR`); a binary built with ASIO must also meet the ASIO SDK terms |
| IBM Plex Mono (Regular, Bold) | user interface font | SIL Open Font License 1.1 | yes, `Resources/fonts/` (text: `Resources/fonts/OFL.txt`) |

"VST" is a trademark of Steinberg Media Technologies GmbH.

This file is a good-faith summary, not legal advice. Check the licence terms of each component yourself
before distributing binaries.
