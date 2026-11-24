# SoftSpoken — vocal de-esser and de-plosive by Humble Bexar Audio (AU / VST3 / AUv3 for macOS, Windows and iOS)

An original plug-in that cleans two problems out of a vocal: harsh **S sounds** (sibilance: s, sh, ch, z, t) and **pops** (plosives: the bursts of low-end air from p and b). Press **Learn**, play the vocal, and it measures the singer's S sounds and pops and sets itself up. Both processes only act at the moment a problem happens, so everything else passes through untouched.

![SoftSpoken, Silver finish](docs/images/silver.png)

## How it works
- **Learn (analysis):** while Learn is lit, SoftSpoken cuts the vocal into 5 ms frames and sorts them into S sounds, voiced singing and pops. A bank of filters finds the frequency where this singer's S sounds peak. Level statistics set the thresholds just under the S sounds and just above the singing's normal low end. It also sets how deep to cut, based on how loud the S sounds are compared with the vowels. When you press Stop, the settings are written to the knobs. Learn stops on its own after 60 s of singing.
- **De-ess:** cuts only when the high band is both above Threshold *and* dominates the sound, so bright vowels aren't dulled. The cut is a dynamic EQ: a bell at Freq (Band) or a high shelf (Wide). When nothing is being cut, the signal passes through bit for bit.
- **De-plosive:** on a low-end burst much stronger than the voice's body (300 Hz – 3 kHz), a steep 4-pole high-pass sweeps up to Cutoff and back down over about 70 ms. Between pops it rests at 10 Hz, which is inaudible.
- **Lookahead:** the audio is delayed by 5 ms so the detectors react before each S or pop arrives. The DAW compensates for this latency automatically.

## Controls
| Control | Range | What it does |
|---|---|---|
| **LEARN / STOP** | button | Press, play a verse or two, press again. Sets Freq, Threshold and Range for sibilance, and Threshold and Cutoff for plosives. The green LED blinks while listening. |
| **Sibilance: ON** | on/off | Turns the de-esser on (red LED) or off, with a click-free fade. |
| **Sibilance: THRESHOLD** | −60 to 0 dB | High-band level where de-essing starts. Lower catches more. |
| **Sibilance: RANGE** | 0 to 24 dB | The most an S is turned down. |
| **Sibilance: FREQ** | 2 to 12 kHz | Centre of the sibilance band. Around 4–5 kHz for "sh", 6–9 kHz for "s". |
| **WIDE** | on/off | Off (Band): cuts only around Freq, the most transparent setting. On (amber LED): turns down everything above it, which is stronger and a bit darker. |
| **Sibilance: LISTEN** | button | Hear only what the de-esser is removing: S sounds only, no vowels. |
| **REDUCTION meter** | 0–18 dB | S reduction, 16 LED segments. |
| **Plosives: ON** | on/off | Turns the de-plosive on (blue LED) or off. |
| **Plosives: THRESHOLD** | −60 to 0 dB | Low-end level where de-popping starts. Lower is more sensitive. |
| **Plosives: CUTOFF** | 60 to 400 Hz | How high the filter sweeps on a pop. Higher removes more thump. |
| **Plosives: LISTEN** | button | Hear only what the de-plosive is removing: pops only. |
| **POP FILTER meter** | 0–100 % | How far the filter has swept, 16 LED segments. |
| **OUTPUT** | −24 to +24 dB | Output trim. |
| **FINISH** | 8 small circles, bottom left | Faceplate finish (see below). |
| **? INSTRUCTIONS** | button | Opens the built-in instructions. |

## The panel
The window is the SoftSpoken faceplate, drawn live in code, with **Humble Bexar Audio** at the top right. It's brushed metal, except for the two Polished Enamel finishes, which are smooth glossy paint. On it are:
- four Phillips screws
- machined aluminium knob caps on black knurled skirts, turning over a printed scale, with readouts under each knob
- metal push buttons, each with a built-in LED (red = de-esser on, blue = de-plosive on, amber = WIDE or LISTEN, blinking green = Learn)
- two 16-segment LED meters
- a black glass screen showing the last 8 s of the vocal: grey is the vocal, coral is S reduction, blue is pops removed, and a green status line shows Learn's progress and results

### Faceplate finishes
Choose a finish with the small round **FINISH** swatches at the **bottom left of the faceplate**. The selected one has a green ring, and its name is shown next to them. Right-clicking the faceplate or clicking the SoftSpoken logo gives the same choices. "Humble Bexar Audio" is on every finish:

| Finish | Look | Lettering |
|---|---|---|
| **Silver** (default) | Brushed aluminium | Black |
| **Gunmetal Blue** | Brushed dark blued steel | White |
| **Burnt Orange** | Brushed burnt-orange metal | White |
| **Vintage** | Aged champagne brass with darker worn edges and a light patina | Dark brown |
| **Glacier Blue** | Brushed icy pale-blue metal | Dark slate |
| **Pecan** | Brushed warm-brown metal | Cream |
| **Polished Enamel Cream** | Smooth, glossy cream paint (no brushing) | Dark brown |
| **Polished Enamel Black** | Smooth, glossy black paint (no brushing) | Ivory |

| Silver | Gunmetal Blue |
|---|---|
| ![](docs/images/silver.png) | ![](docs/images/gunmetal-blue.png) |
| **Burnt Orange** | **Vintage** |
| ![](docs/images/burnt-orange.png) | ![](docs/images/vintage.png) |
| **Glacier Blue** | **Pecan** |
| ![](docs/images/glacier-blue.png) | ![](docs/images/pecan.png) |
| **Polished Enamel Cream** | **Polished Enamel Black** |
| ![](docs/images/enamel-cream.png) | ![](docs/images/enamel-black.png) |

The finish only changes the look. It's saved with your session, and the last finish you pick becomes the default for new instances. That default is stored in `~/Library/Application Support/Humble Bexar Audio/SoftSpoken.settings` (on Windows, `%APPDATA%\Humble Bexar Audio\SoftSpoken.settings`).

- **Knobs:** drag up or down. Double-click resets to the default. Click the number to type a value.
- **Resizing:** drag the corner. The panel scales from half to double size (900 × 600 at 100 %) and keeps its proportions.
- **Changing the look:** the colours of each finish are in `ui::palette()` in `PluginEditor.cpp`. The brushed texture comes from `ui::makeBrushedMetal()` and the enamel from `ui::makePolishedEnamel()`; the control positions are in `layoutContent()`. Add new finishes at the end of the `Finish` list, because sessions store the finish by number.

## User guide
`docs/SoftSpoken User Guide.pdf` is the guide for people using the plug-in. It covers installing on macOS, Windows and iOS, getting started with Learn, every control, the finishes, starting settings, troubleshooting and uninstalling. Both installers include it:
- **macOS:** `/Applications/Humble Bexar Audio/SoftSpoken User Guide.pdf`
- **Windows:** `C:\Program Files\Humble Bexar Audio\SoftSpoken\`, plus a Start menu shortcut

To change it, edit `docs/make_user_guide.py` and run `python3 docs/make_user_guide.py` (needs `pip install reportlab`). Its screenshots are in `docs/images`.

The plug-in also has short instructions built in (**? INSTRUCTIONS** on the faceplate). The installers show setup notes too: welcome, readme and conclusion pages on macOS, and before/after pages on Windows.

## Build (macOS)
Requirements: Xcode (with its command-line tools), CMake 3.22 or newer (`brew install cmake`), and internet access the first time, because JUCE 8 is downloaded automatically.

```bash
cd SoftSpoken
cmake -B build -G Xcode
cmake --build build --config Release
```

The build copies the plug-in here automatically:
- `~/Library/Audio/Plug-Ins/Components/SoftSpoken.component` (AU, used by Logic)
- `~/Library/Audio/Plug-Ins/VST3/SoftSpoken.vst3` (Ableton, Cubase, Reaper, Studio One, FL Studio, Bitwig…)
- The standalone app is in `build/SoftSpoken_artefacts/Release/Standalone/`

The binary is universal (Apple Silicon and Intel) and runs on older Macs too: **macOS 10.13 High Sierra or later**, through Monterey, Ventura, Sonoma, Sequoia and Tahoe. 10.13 is the oldest version current Xcode can build for. The installer runs on the same versions.

**Windows:** the same CMake project builds a VST3 and a standalone app with Visual Studio 2022 (`cmake -B build` then `cmake --build build --config Release`). AU is skipped automatically. To pick formats yourself, pass `-DSOFTSPOKEN_FORMATS="VST3;Standalone"`.

### Validate and load in Logic
```bash
auval -v aufx Sfsp Hmbx
```
1. Restart Logic. If it doesn't show up, go to **Logic Pro → Settings → Plug-in Manager**, select it and click **Reset & Rescan Selection**.
2. On any channel strip, open **Audio FX → Audio Units → Humble Bexar Audio → SoftSpoken**.

## Building for iPhone and iPad (AUv3)
Requirements: a Mac with Xcode, and an Apple account signed in to Xcode (**Xcode › Settings › Accounts**). A free account works for your own devices; TestFlight and the App Store need a paid Apple Developer Program membership. It runs on **iOS / iPadOS 12 or later**.

```bash
cd SoftSpoken
cmake -B build-ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS
open build-ios/SoftSpoken.xcodeproj
```

1. In Xcode, select the **SoftSpoken_Standalone** target, then under **Signing & Capabilities** choose your team. Do the same for **SoftSpoken_AUv3**. If Xcode says the bundle ID is taken, add a suffix to `BUNDLE_ID` in `CMakeLists.txt` and run the cmake command again.
2. Plug in your iPhone or iPad, pick it as the run destination, choose the **SoftSpoken_Standalone** scheme and press **Run**.
3. Open SoftSpoken once on the device. Then add it as an effect in GarageBand, Logic Pro for iPad, AUM, Cubasis or any AUv3 host (**Audio Units › Humble Bexar Audio › SoftSpoken**).

Or from the command line: `TEAM_ID=ABCDE12345 ./installer/ios/build_ios.sh` makes a development `.ipa` for your devices. Add `METHOD=app-store` to make one for TestFlight or the App Store.

Apps installed with a free account expire after 7 days. For longer, or to share with others, archive it (**Product › Archive**) and upload to TestFlight or the App Store with a paid account. iOS has no installer files like the Mac and Windows ones; apps reach other people only through TestFlight or the App Store.

The GitHub build compiles the iOS version too (unsigned) to check that it builds.

## Starting points
- **Any vocal:** press Learn, play a verse and a chorus, press Stop, then check both LISTEN buttons.
- **Male pop vocal:** Freq 5.5–6.5 kHz, Range 6–8, Band. Plosive Cutoff 120–150 Hz.
- **Female pop vocal:** Freq 7–8.5 kHz, Range 6–8, Band. Plosive Cutoff 100–130 Hz.
- **Spoken word / podcast:** Freq 5–6 kHz, Range 8–10, Wide. Plosive Cutoff 150–200 Hz.
- **Very bright, spitty take:** Wide, Range 10–12, then add a little high shelf after it if it gets dull.

## Tests
The DSP core (`Source/SoftSpokenDSP.h`) is plain C++ and has its own tests on synthetic vocals (male, deep male and female). They check that Learn finds the S peak within 15 % at 4.5, 7 and 9 kHz and counts pops without false ones. They check that learned settings cut S sounds (about 4.6 dB on average) and pops (about 18 dB below 100 Hz) while vowels change by less than 0.05 dB. They also cover Range, Wide, Listen nulling exactly, exact 5 ms latency, a bit-exact idle path, and stability at extreme settings from 22.05 to 192 kHz.

```bash
cmake -B build-tests -DSOFTSPOKEN_TESTS_ONLY=ON
cmake --build build-tests
./build-tests/softspoken_tests
```

## Making an installer to share
After a Release build, run `./installer/macos/make_installer.sh`. It creates `dist/SoftSpoken-1.0.0-macOS.pkg`, which installs the AU and VST3 for all users, plus the user guide in `/Applications/Humble Bexar Audio`. **Customize** in the installer lets people pick which of the three to install. The script works with the bash that ships with macOS (3.2), and the installer it makes runs on macOS 10.13 and later.

- **Unsigned** (free): works, but macOS blocks it the first time. The other person has to Control-click it and choose Open, or go to **System Settings → Privacy & Security** (**System Preferences → Security & Privacy** on macOS 10.13–12) and click **Open Anyway**.
- **Signed and notarized** (needs a paid Apple Developer account): opens with no warnings. Create "Developer ID Application" and "Developer ID Installer" certificates, run `xcrun notarytool store-credentials softspoken-notary` once, then set `APP_CERT`, `INST_CERT` and `NOTARY_PROFILE` (see the top of the script) before running it.

**Windows:** after a Release build, run `iscc installer\windows\SoftSpoken.iss` ([Inno Setup 6](https://jrsoftware.org/isinfo.php)). It creates `dist\SoftSpoken-1.0.0-Windows-Setup.exe`, which installs the VST3, the standalone app, the user guide and Start menu shortcuts, and adds an uninstaller.

## Building installers on GitHub (no Mac or PC needed)
Push this folder to a GitHub repository. The workflow in `.github/workflows/build.yml` runs on every push. It runs the DSP tests, publishes the user guide, then builds:
- **SoftSpoken-1.0.0-macOS.pkg** for macOS (AU + VST3, universal, checked with auval), on GitHub's Mac machines
- **SoftSpoken-1.0.0-Windows-Setup.exe** for Windows (VST3 + standalone, made with Inno Setup from `installer/windows/SoftSpoken.iss`)
- the iOS AUv3 and app, unsigned, to check that it compiles

Both installers include the user guide.

When the run finishes, download them from the run's **Artifacts** section on the **Actions** tab. To run it by hand, open **Actions → Build installers → Run workflow**.

The Mac installer is unsigned unless you add your Apple Developer ID certificates and notarization login as repository secrets. The top of the workflow's macOS job lists the secret names. The Windows installer is unsigned, so Windows SmartScreen will warn the first time: click **More info → Run anyway**.

## Customizing
The company is **Humble Bexar Audio** (manufacturer code `Hmbx`) and the plug-in code is `Sfsp`; both are set in `CMakeLists.txt`. Keep these codes the same in every future version, or hosts treat it as a different plug-in and old sessions lose their settings. To distribute to other Macs without warnings, sign and notarize it (see above).

Sound tuning lives at the top of `Source/SoftSpokenDSP.h`:
- `kLookaheadMs`: lookahead and latency
- `kSibRatioLo`, `kSibRatioHi`: how much the high band must dominate before it counts as an S
- `kSibSlope`, `kSibAttackMs`, `kSibReleaseMs`: how hard and how fast the de-esser cuts
- `kPlosRatioLo`, `kPlosRatioHi`, `kPlosSpanDb`, `kPlosReleaseMs`: what counts as a pop and how the filter sweeps
- `kBellQ`, `kWideCornerRatio`: the shape of the Band and Wide cuts
- `Learner::finalize()`: how Learn turns its measurements into settings

## Source layout
| File | Purpose |
|---|---|
| `Source/SoftSpokenDSP.h` | Detectors, Learn analysis, dynamic bell and shelf, sweeping high-pass, lookahead (no JUCE dependency) |
| `Source/PluginProcessor.*` | Parameters, Learn start/stop and applying its results, latency, bypass, state save/restore |
| `Source/PluginEditor.*` | The faceplate: brushed metal, four finishes, knobs, LED buttons and meters, screws, screen, built-in instructions |
| `docs/make_user_guide.py` | Builds `docs/SoftSpoken User Guide.pdf` |
| `docs/images/` | Faceplate screenshots used by the guide and this README |
| `installer/macos/` | `make_installer.sh`, `distribution.xml` and the installer's pages |
| `installer/windows/` | Inno Setup script and the installer's pages |
| `installer/ios/` | `build_ios.sh` and `ExportOptions.plist` |
| `tests/core_test.cpp` | DSP tests |

## A note on naming
De-essers and de-plosive tools exist from several companies (for example iZotope's RX De-plosive and FabFilter's Pro-DS). SoftSpoken is an independent design. It doesn't use their names, artwork or code, and it isn't affiliated with any of them. Keep it that way if you release it publicly.
