# Artwork

The boot splash's logos, one per aircraft: the splash shows the one for the aircraft the
board's panel is for.

## `boeing-737-800-silhouette.png`

A top view of a Boeing 737-800.

- **Work:** "Boeing 737-800 silhouette", by Peter James Lowden, 2016
- **Source:** <https://commons.wikimedia.org/wiki/File:Boeing_737-800_silhouette.svg>. This
  file is Wikimedia Commons' 960 px rendering of that SVG, saved as PNG.
- **Licence:** [Creative Commons Attribution-ShareAlike 4.0 International (CC BY-SA 4.0)](https://creativecommons.org/licenses/by-sa/4.0/)

The firmware carries an adaptation of it. `tools/make_logo.py` crops the image to the
aircraft, scales it to each screen, flattens it onto the panel background and reduces it to
RGB565. The result is in `Annunciator/Splash/Logo737_320.h` and `Logo737_480.h`, and those
headers are licensed CC BY-SA 4.0 as well. The splash credits the author and the licence on
screen, under the logo.

The share-alike condition covers the image and the adaptations of it, not the firmware
around it. The rest of this repository is under its own [MIT licence](../LICENSE).

## `airbus-a320-silhouette.svg`

A top view of an Airbus A320, drawn for this repository, in the style of the 737's: one
outline, nose down, filled and stroked in the same colours. It was laid out from the
A320ceo's published dimensions (37.57 m long, 34.10 m span, a 3.95 m fuselage, a 12.45 m
tailplane) rather than traced from any drawing, because Wikimedia Commons has no freely
licensed top view of the A320 to use as the 737's comes.

- **Licence:** the repository's [MIT licence](../LICENSE), like the code.

`tools/make_logo.py` reads it directly (it is a single SVG polygon) and writes
`Annunciator/Splash/LogoA320_320.h` and `LogoA320_480.h`.
