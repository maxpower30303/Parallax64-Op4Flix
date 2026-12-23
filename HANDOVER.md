# Übergabe: Parallax64 // Op4Flix

Stand: Version **0.3.99**, Repo https://github.com/maxpower30303/Parallax64-Op4Flix (öffentlich, Branch `main`).
Lizenz: GNU AGPLv3 oder neuer (siehe `LICENSE`, `NOTICE`, `THIRD_PARTY_NOTICES.md`).

## 1. Was das ist
4-Operator-FM-Synthesizer als VST3 und Standalone (JUCE, C++20, Windows). 8 Stimmen.
Besonderheit: freie 4x4-Modulationsmatrix mit Feedback und eine "Sonnensystem"-Oberfläche (Planeten = Operatoren).

## 2. Bauen
Voraussetzungen: CMake 3.24+, MSVC, JUCE-Checkout. Siehe `README.md`.
```
cmake -S . -B build -DP64_JUCE_DIR=D:/AUDIO/JUCE            # optional: -DP64_ASIO_SDK_DIR=C:/ASIO/ASIOSDK
cmake --build build --config Release --target Parallax64Op4Flix_Standalone Parallax64Op4Flix_VST3
```
Ergebnis: `build/Parallax64Op4Flix_artefacts/Release/{Standalone,VST3}`. Die VST3 wird nicht automatisch kopiert
(`COPY_PLUGIN_AFTER_BUILD FALSE`). Das Test-Target `P64Test` ist nicht Teil des Standard-Builds.
Versionsnummer: `project(... VERSION x.y.z)` in `CMakeLists.txt` (zeigt auch das ABOUT-Fenster). Änderungen in `CHANGELOG.md`.

## 3. Aufbau des Codes
| Pfad | Inhalt |
|---|---|
| `Source/DSP/FmOperator.h` | Operator: Phase, Wellenform-Tabelle, Hüllkurve. Letzter Ausgang wird fürs Matrix-Feedback gemerkt (1 Sample Verzögerung für alle Routen). |
| `Source/DSP/SinLookup.h` | `SinTable`/`WaveBank` (6 Wellenformen, Saw/Square/Tri in 4 bandbegrenzten Stufen), `softClip`, `softKnee`, `fastTanh`, `fastExpNeg`, `Adsr` (Release aus jedem Zustand), `DcBlocker`. |
| `Source/DSP/FMVoice.*` | Eine Stimme: 4 Operatoren, Matrix, SVF-Filter (LP12/LP24/BP/HP/Notch, Koeffizienten alle 8 Samples), Performance-Mod, Glide, Pan. Weiches Stimmen-Stehlen. |
| `Source/DSP/FMSynthEngine.*` | Stimmenverwaltung, 2 globale LFOs, Arpeggiator, Mono-Logik (Last-Note), Legato-Erkennung, Master-Stufe. |
| `Source/DSP/Effects/EffectChain.*` | Dist, Crush, Phaser, Chorus, EQ, Delay, Reverb, Tubes, Master-Limiter; Bypass mit Crossfade. |
| `Source/PluginProcessor.*` | Audio-Callback, MIDI-CC-Mapping (MIDI Learn), Idle-Skip der Effektkette, State. |
| `Source/Parameters/` | `ParameterIDs.h` (IDs sind eingefroren, nie umbenennen) und `ParameterLayout.h`. |
| `Source/GUI/` | Panels, Matrix, `CoreOrb` (Sonnensystem), Look-and-Feel. `Source/PluginEditor.*` = Hauptfenster. |
| `Source/Presets.h`, `PresetsExtra.h`, `PresetLevels.h` | Werks-Presets (146), Kategorien, Pegel-Trims pro Preset. |
| `Tests/P64Test.cpp` | Headless-Test (siehe 6). |

## 4. Funktionsumfang (Stand 0.3.99)
- 4 Operatoren: Ratio/Fixed, 6 Wellenformen (Sine, Half, Abs, Saw, Square, Tri), Level, eigene ADSR.
- Matrix 4x4 (Zeile = Quelle, Spalte = Ziel, inkl. Feedback). `kDeviation` in `FMVoice.cpp` legt die Modulationsstärke fest.
- Filter pro Stimme mit Hüllkurve und Keytracking; 2 LFOs (Pitch/Cutoff/Tremolo, mit Hüllkurve, Tempo-Sync).
- POLY / MONO, GLIDE, LEG (Glide nur bei überlappenden Tönen), WIDTH (Pan pro Stimme), Pitch-Bend-Bereich 1..24.
- 4 Performance-Mod-Slots: Quelle Velocity/Modwheel/Aftertouch/Key, Ziel Cutoff/Op-Level/Pitch/Volume.
- Arpeggiator (8 Steps, Modi, Oktaven, Gate, Host-Sync), FX-Rack, Tubes, Master-Limiter mit echter Gain-Reduction-LED.
- MIDI Learn per Rechtsklick auf einen Regler; Preset-Box mit `<` `>`; User-Presets unter `Dokumente/Parallax64Op4Flix/Patches`.
- Logo-Klick zeigt die Lizenzinfo.

## 5. Wichtige Entwurfsentscheidungen
- **Audio-Thread:** keine Allokationen, keine String-Zugriffe. Puffer werden in `prepare()` reserviert. Parameter nur über `getRawParameterValue`-Pointer.
- **Gain-Staging:** Voice: `softClip(sum*0.5)*0.6`; Master-Gain vor `softKnee` (linear bis 0,7). Danach Effektkette und Limiter.
- **Idle-Skip:** Effektkette wird übersprungen, wenn Ein- und Ausgang länger als die maximale Delay-Länge stumm waren.
- **Presets:** `Presets::apply` setzt erst alle Parameter auf Default, dann die Werte des Presets. Neue Parameter bekommen so automatisch ihren Standard; alte Projekte laden mit Defaults. Pegel-Trims stehen in `PresetLevels.h` und werden mit `P64Test --trims` erzeugt.
- **Zeilenenden:** Die Dateien sind gemischt (CRLF/LF). Beim Bearbeiten das jeweilige Format beibehalten, sonst entstehen riesige Diffs.

## 6. Tests
```
cmake --build build --config Release --target P64Test
build/P64Test_artefacts/Release/P64Test.exe          # --trims gibt eine neue Trim-Tabelle aus
```
Prüft alle Presets (NaN/Inf, Stille, Pegelstreuung, Klicks), Mono/Glide/Legato, Stimmenklau, Live-Änderungen, Extremeinstellungen,
Idle-Skip, 44,1/96 kHz mit 64..1024 Samples und Speichern/Laden. Letzter Lauf: 0 Fehler, 0 Warnungen.
Nach neuen Presets `--trims` laufen lassen und `PresetLevels.h` aktualisieren.

## 7. Bekannte Einschränkungen / offene Punkte
- **Nichts davon wurde von einem Menschen gehört/geprüft außer dem, was der Besitzer selbst getestet hat.** Der Test misst, bewertet aber keinen Klang. Besonders die 79 neuen Presets (0.3.93) brauchen Ohren: Favoriten markieren, schwache nachschärfen.
- `PD Vintage Pad` und `FX Wind` liegen ca. 5 dB unter dem Median (Trim-Grenze +15 dB erreicht) - Operator-Pegel im Preset anheben.
- Master-Limiter ist kein Lookahead-Brickwall; Spitzen können kurz über -1 dB gehen.
- MIDI Learn wurde in 0.3.96 repariert (Abschluss lief nie); mit echtem Controller nur vom Besitzer geprüft.
- Header-/Bottom-Bar-Layout ist eng (Preset-Pfeile, POLY/MONO/LEG/GLIDE-Spalte).
- Keine CPU-Messung pro Preset; kein Lookahead-Limiter; kein Sustain-Pedal, keine einstellbare Stimmenzahl.
- Ideen: Randomize, Pitch-Envelope (echte Kicks), Preset-Browser mit Suche/Favoriten, Unison/Detune, A/B-Vergleich, UI-Skalierung.
- Rechtliches: AGPLv3 (JUCE). Für ASIO-/VST3-Binaries gelten zusätzlich die Bedingungen von Steinberg. Keine Rechtsberatung.

## 8. Arbeitsweise im Projekt
Git-Verlauf: `bb502c5` = Stand vor den Änderungen dieser Arbeitsphase (v0.3.90), danach ein Commit pro Version.
Der ursprüngliche Pfad der Arbeitskopie war `D:\PROGRAMS\Prallax64Op4Flix\Parallax64Op4Flix_v0.3.90_Claude` (JUCE: `D:/AUDIO/JUCE`).
