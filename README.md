# Annunciator

Home-cockpit panels for MSFS on a cheap all-in-one ESP32 display board, driven from
[MobiFlight Connector](https://www.mobiflight.com/) as a custom device: annunciators,
glareshield units and readouts, each drawn to the pixel from the real panel, lit by the sim
and pressed by touch.

| Aircraft | Sim add-on | Panels |
|---|---|---|
| [Boeing 737-800](docs/pmdg-737-800.md) | PMDG 737-800 | twelve: doors, IRS, electrical metering, air conditioning, flight controls, IRS display unit, master caution |
| [Airbus A320](docs/fenix-a320.md) | Fenix A320 (beta) | five: both glareshield warning panels, the ECAM control panel, the exterior and interior lighting switches |

<!-- markdownlint-disable MD033 -->

<p align="center"><img src="docs/photos/b737/cockpit.jpg" width="600" alt="The five boards in a home cockpit"></p>

*In a 737 home cockpit: three boards on the [overhead mount](docs/pmdg-737-800.md#3d-printed-mounts)
above a Rowsfire B107, and one at each end of a WinCtrl MCP/EFIS for the master caution panels.*

## What you need

- **A display board** — one of the two below, all-in-one, with no wiring. The 3.5″ board is
  the one to buy.
- **MobiFlight Connector 11.2** or newer, on the PC running the sim.
- **MSFS 2024 with the aircraft's add-on**, and whatever that add-on needs for its data:
  for the PMDG 737-800, **FSUIPC7**; for the Fenix A320, nothing more. Each aircraft's page
  says.
- Chrome or Edge, to flash the firmware from the browser. Nothing has to be built.

| | LCDWIKI E32R32P | Caturda C3248W535 — **recommended** |
|---|---|---|
| Price | about €18 | under €25 with shipping ([AliExpress](https://www.aliexpress.com/item/1005013400967470.html)) |
| Screen | 3.2" 240×320 IPS, drawn as **320×240** | 3.5" 320×480 IPS, drawn as **480×320** |
| Touch | resistive, needs a one-off calibration | capacitive, factory-calibrated |
| MCU | ESP32-WROOM-32E, 4 MB flash | ESP32-S3-WROOM-1, 16 MB flash, 8 MB PSRAM |
| USB | CH340C — needs the [launcher](#setup) | native USB, nothing to work around |
| Build env | `annunciator_e32r32p` | `annunciator_c3248w535` |

**Buy the 3.5″ board.** For a few euros more it is substantially better on both counts that matter
in a cockpit. The picture has much more contrast and brightness, so lit lamps stand out
from unlit ones the way real annunciators do. And its capacitive touch is a different
experience from the 3.2″ board's resistive panel: a light tap registers first time, where
the resistive one wants a firm, deliberate press. It also needs neither a touch calibration
nor the launcher. The 3.2″ board works, and every panel runs on it — but it is the one to
use only if you already have it.

Both screens are the same physical size, so the 3.5" board is not a bigger panel — it is
the same panel drawn with 1.8× the pixels. Text is noticeably sharper and the lamps are
about 7% larger. Here is one panel on each, scaled so a millimetre is a millimetre:

![The same panel on each screen](docs/previews/screens-compared.png)

On Cyber Monday 2026 the listing above was €19.59 + €4.98 shipping, so under €25 a board. Shipping
on five, as in the cockpit above, was only €10.69 in all: €108.64, under €22 each.
It is one of many, and listings come and go: the Caturda is also sold as the Guition or JCZN
**JC3248W535EN**, so search for that name if this one has gone. Take the capacitive version, and don't confuse it with the 4.3"
JC4827W543 — different display controller entirely.

## The panels

Every panel of every aircraft ships in **one firmware image per board type** — every board of
a type gets the same `.bin`. Which panel a board shows is chosen in the Connector, by which
custom device you add to it, so a board becomes a different panel, even another aircraft's,
without reflashing.

### Boeing 737-800

[![The 737 panels](docs/previews/b737/all-panels.png)](docs/pmdg-737-800.md)

The doors panel, the IRS mode select unit, AC & DC metering, air conditioning, flight
controls (with or without the FLT CONTROL switches), the IRS display unit, and the
glareshield master caution in five arrangements. Profiles for the **PMDG 737-800**.
→ **[The 737 page](docs/pmdg-737-800.md)**: every panel, the sim setup, board names and
profiles, and the 3D-printed mounts.

Touch is not something the real aircraft does. It is there because pressing a door
annunciator is quicker than breaking out of FMS mode on the CDU or digging for the EFB.

### Airbus A320

[![The A320 panels](docs/previews/a320/all-panels.png)](docs/fenix-a320.md)

The captain's and first officer's glareshield warning panels, the ECAM control panel, and
the overhead's EXT LT and INT LT switches. Each button and switch works by touch, as it
does on the aircraft. Profiles for the **Fenix A320**, as a **beta**: they are not yet
checked against Fenix V3.
→ **[The A320 page](docs/fenix-a320.md)**: every panel, board names and profiles, and the
beta checklist.

## How it works

This is a [MobiFlight CommunityTemplate](https://github.com/MobiFlight/CommunityTemplate)
project. The MobiFlight core firmware is not vendored here — the build clones it into
`./src` and compiles it alongside the sources in `Annunciator/`. The core owns the serial
protocol, the handshake, config storage in EEPROM and power saving; this repo implements
the four custom-device functions and the panel renderers.

The board appears in the Connector as a controller with one custom device on it. Lamps are
outputs, touch buttons are inputs, and both are bound in an ordinary MobiFlight profile.
Ready-made profiles are generated by `tools/make_profiles.py` and live in
[`profiles/`](profiles/), one folder per sim add-on.

Only two files know which board they are on: `Annunciator/Board.h`, which holds the pins
and the screen size, and `Annunciator/Gfx.h`, which picks the display library. The panel
layouts are written once and carry a set of dimensions for each screen, checked at compile
time — a legend that no longer fits its lamp fails the build rather than the flight.

The core comes from `elral/MobiFlight-FirmwareSource` branch `ESP32_support`, because
upstream MobiFlight has no ESP32 target at any released version. The handbook explains
that choice, the version it reports, and the one patch applied to it on every fetch.

## Setup

**You need:** MSFS 2024 with the aircraft's add-on, [MobiFlight Connector](https://www.mobiflight.com/)
11.2+, and Chrome or Edge.

1. **Download** `Annunciator_<version>.zip` from the [latest release](../../releases/latest)
   and extract it.
2. **Flash the firmware.** Close the Connector, plug in the board, open the
   [firmware installer](https://chriscarde.github.io/mobiflight-737-annunciators/) and click
   **Install firmware**. Tick **Erase device** on the first install only, so updates keep the
   panel setup and touch calibration. Replug the board when it's done.
   - **3.2″:** use a USB-A to USB-C cable; C-to-C doesn't work.
   - **3.5″:** if it isn't listed, hold **BOOT** while plugging it in.
3. **Prepare the sim** for your aircraft, once. **PMDG 737-800:** turn on PMDG's data
   broadcast and run [FSUIPC7](https://fsuipc.com/) 7.5.6+ whenever you fly — see
   [Setting up the sim](docs/pmdg-737-800.md#setting-up-the-sim). **Fenix A320:** nothing
   to do; the Connector's WASM module is all it needs.
4. **Install the package.** With the Connector closed, copy `Community\Annunciator` from the zip to
   `%LOCALAPPDATA%\MobiFlight\MobiFlight Connector\Community\`.
   - **3.2″:** set your COM port on the `set PORTS=` line of `Start-MobiFlight-E32R32P.bat` and
     always start the Connector with it. Otherwise the Connector resets the board, lists it as a
     *compatible module* and offers to flash it — never accept
     ([why](docs/handbook.md#installing-into-mobiflight-connector)).
5. **Choose the panel.** In the Connector: **Extras → Settings → MobiFlight Modules** → select the
   board → **Add device → Custom Devices** → your panel (keep the offered pin). Then set the
   board's **Name** exactly as your aircraft's page lists it under *Board names and profiles*,
   and click **Upload config**.
6. **Add the profile.** In your project: **+** (after the last tab) **→ From existing project** →
   the panel's profile from `Source\profiles\<add-on>\` in the zip. Save. (*File → Open* would
   replace your project instead.)
7. **Test.** Press **Run**, power the aircraft, and set the annunciator lights switch (ANN LT
   on the A320) to **TEST**: every lamp should light.

The profiles find their board by name. For two boards with the same panel, or your own names,
generate profiles with `py tools\make_profiles.py --scan` (needs Python 3 and
`py -m pip install pyserial`; see the [handbook](docs/handbook.md#mobiflight-profiles)).

On power-up the board shows a splash; tap **DEMO** to preview every panel without the sim. The
screen then stays dark until MobiFlight talks to it.

![The splash, its credits page, and a board with no panel configured](docs/previews/boot-screens.png)

**Panel stays dark?** Check that **Run** is pressed, the board name matches your aircraft's
page, and the aircraft's data is reaching the Connector (PMDG: FSUIPC7 running, the data
broadcast on; Fenix: step 2 of the A320 page's checklist). Flashing by hand, changing
panels and everything else: see the [handbook](docs/handbook.md).

## Building from source

```bash
git clone https://github.com/ChrisCarde/mobiflight-737-annunciators.git && cd mobiflight-737-annunciators
pio run -e annunciator_e32r32p   -t upload     # the 3.2in board
pio run -e annunciator_c3248w535 -t upload     # the 3.5in board
pio run -t annunciator_package                 # the release zip, in _dist/
```

The first build clones the MobiFlight core firmware into `./src`. `annunciator_package`
writes the release zip into `_dist/` — the file a release carries, and the only one: the
Connector's `Community` folder, a full flash image for each board, the launcher, the licences
and this source tree — and the browser installer into `_site/`. To
try the installer before a release, serve it locally (`python3 -m http.server -d _site`) and
open `http://localhost:8000` in Chrome or Edge. Set `VERSION` (e.g. `VERSION=1.0.0`) to stamp
a release number into all of them; without it they are `0.0.1`, which the Connector treats
as development firmware and never offers to update.

Releases are built by GitHub Actions from a clean checkout
([release.yml](.github/workflows/release.yml)): pushing a tag such as `v0.1.0` builds both
boards as that version, runs the definition checks, attaches the zip in `_dist/` to the release and
publishes `_site/` as the installer on GitHub Pages. The platform and every library are
pinned to exact versions in `Annunciator_platformio.ini`, so that build is the same as the
one tested on the boards.

→ **[The handbook](docs/handbook.md)** has everything in detail: the pinout for each board,
the full message reference, how the profiles are generated and bound, touch calibration,
the hardware findings for the 3.5″ panel, and bring-up for new hardware.

## Previewing without hardware

The panels are laid out by hand in code, to the pixel, and iterating on that by
flashing a board is slow. So the renderer builds for the desktop too:

```bash
python3 tools/preview/build.py          # compiles the real panel sources, both screen sizes
python3 tools/preview/render_all.py     # every panel, every state, as PNGs
python3 tools/preview/contact_sheet.py  # one sheet of every panel
python3 tools/preview/contact_sheet.py --docs  # refresh every image in docs/previews
python3 tools/preview/render_demo.py    # the DEMO's scenes, as a GIF and keyframes per panel
```

The previews come from the firmware's own layout tables, its own glyph metrics and the
same embedded font, so positions, sizes and text are the board's; only anti-aliased edges
differ. `render_all.py --check` compares a render against a blessed set and says how many
pixels moved, which is how a layout change gets reviewed. Building both sizes is also the
layout gate: every `static_assert` in the panels is evaluated for each screen.

## Repo layout

```
Annunciator/            the firmware
  Board.h                 the only file that names a pin or a screen size
  Gfx.h                   the only file that names a graphics library
  Layout.h                the design language: margins, lens size, gutters, touch minimums
  MFCustomDevice.{h,cpp}  MobiFlight integration: custom device type -> panel
  Panels.{h,cpp}          every panel the firmware can be
  PanelGfx.{h,cpp}        display bring-up, lamp and text rendering
  LampPanel.{h,cpp}       the engine for panels that are just lamps, run from a table
  Touch*.{h,cpp}          touch polling, calibration, and zones -> button events
  Splash/                 the boot splash, and the logo bitmaps generated for it
  Demo/                   the splash's DEMO: the player and the scenes
  B737/<Name>Panel/       the Boeing 737-800's panels, one directory each
  A320/<Name>Panel/       the Airbus A320's, likewise
  fonts/                  DM Sans Bold, embedded, with the metrics the renderer measures by
  Community/              the board and device definitions the Connector reads
profiles/<add-on>/      ready-made MobiFlight projects, a folder per sim add-on: PMDG-737-800,
                        Fenix-A320
windows/                the Connector launcher for the 3.2in board
release/                the README.txt at the top of the release zip
web/                    the browser installer page (its manifest is written by the build)
tools/                  profile generator, definition checks, a bench tool, the host preview
  panels.py               the one list of panels every tool reads
  profiles/               the profiles' tables, one module per sim add-on
art/                    the splash logo's source image and its licence
hardware/b737/          3D-printed mounts for the 737 cockpit: STEP and STL, and renders
docs/handbook.md        everything in detail, for any aircraft
docs/pmdg-737-800.md    the 737 panels and their PMDG profiles
docs/fenix-a320.md      the A320 panels, their Fenix profiles and the beta checklist
docs/previews/<aircraft>/  each aircraft's panel previews; docs/photos/, docs/hardware/ likewise
.github/workflows/       the release build
```

Known gaps are listed at the end of each aircraft's page.

## Credits

- [MobiFlight](https://www.mobiflight.com/) for the Connector and the core firmware, and
  for the CommunityTemplate this is built on.
- [elral](https://github.com/elral/MobiFlight-FirmwareSource) for the ESP32 support the
  core firmware needs.
- [Bodmer/TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) and
  [lovyan03/LovyanGFX](https://github.com/lovyan03/LovyanGFX) for the display libraries,
  and [moononournation/Arduino_GFX](https://github.com/moononournation/Arduino_GFX) for the
  QSPI transport the 3.5" panel needs.
- [DM Sans](https://fonts.google.com/specimen/DM+Sans) by the DM Sans Project Authors,
  under the SIL Open Font License 1.1 — see [`fonts/OFL.txt`](fonts/OFL.txt). The embedded
  font headers are generated from it by `tools/make_vlw.py`.
- The 737 boards' splash logo is
  [Boeing 737-800 silhouette](https://commons.wikimedia.org/wiki/File:Boeing_737-800_silhouette.svg)
  by Peter James Lowden, under
  [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/). `tools/make_logo.py`
  crops it, scales it, and converts it into the firmware's bitmaps, which are CC BY-SA 4.0 too.
  The A320's was drawn for this repository. See [`art/README.md`](art/README.md).

## Licence

This repository's own code and definitions are [MIT](LICENSE).

The firmware images in each release also contain other people's work — the MobiFlight core
firmware, the display libraries, the Arduino core for the ESP32 and the ESP-IDF, FreeRTOS and
C library it is built on, the font and the splash logo — under MIT, BSD, Apache 2.0, LGPL,
OFL and CC BY-SA 4.0 licences. Every component, its licence and its notices are in
[THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md), and each release zip carries that file and the
licence texts alongside the binaries.
