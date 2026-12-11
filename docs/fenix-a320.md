# Fenix A320 (beta)

*The Airbus A320 panels, and their profiles for the Fenix A320 in MSFS 2024. What holds for
every aircraft — the boards, flashing, installing into the Connector, the message protocol —
is in the [handbook](handbook.md); the [README](../README.md) is the short version.*

<!-- markdownlint-disable MD033 -->

Five panels for an A320 home cockpit: the captain's and the first officer's glareshield
warning panels, the ECAM control panel, and the overhead's exterior and interior lighting
switches.

![Every A320 panel](previews/a320/all-panels.png)

> **This is a beta.** The panels, the firmware and the previews are finished and checked like
> the 737's. The profiles are not yet checked in the sim. Their variable names are HubHop's
> community presets for the Fenix A320, which were written for Fenix V2. Fenix V3
> (21 October 2026) rebuilt the ECAM and the flight warning computer, and no one on this
> project has flown it. The [beta checklist](#beta-checklist) below goes through every
> binding once. Report what you find, and each fix is usually a one-word change in
> `tools/profiles/fenix_a320.py`.

## The panels

| | Panel | Custom device type | Touch |
|---|---|---|---|
| <img src="previews/a320/a320_warn_l.png" width="260"> | **Warning panel, captain's side**: MASTER WARN, MASTER CAUT, AUTO LAND, CHRONO and the SIDE STICK PRIORITY lights | `ANNUN_A320_WARN_L` | MASTER WARN, MASTER CAUT, AUTO LAND, CHRONO |
| <img src="previews/a320/a320_warn_r.png" width="260"> | **Warning panel, first officer's side**: the mirror image, with the arrow pointing left and F/O | `ANNUN_A320_WARN_R` | the same |
| <img src="previews/a320/a320_ecp.png" width="260"> | **ECAM control panel**: all 18 keys in the panel's own grid, each with its light bar | `ANNUN_A320_ECP` | every key |
| <img src="previews/a320/a320_ext_lt.png" width="260"> | **EXT LT**: STROBE, BEACON, WING, NAV & LOGO, RWY TURN OFF, LAND L and R, NOSE | `ANNUN_A320_EXT_LT` | tap the upper or lower half of a switch to step it up or down |
| <img src="previews/a320/a320_int_lt.png" width="260"> | **INT LT**: ICE IND & STBY COMPASS, DOME, ANN LT | `ANNUN_A320_INT_LT` | the same |

Not drawn:

- the ECP's two display brightness knobs;
- the INT LT panel's OVHD INTEG LT knob;
- ATC MSG, which sits outboard of each warning panel.

There are no 3D-printed mounts for the A320 yet.

## Setting up the sim

**What the sim PC needs:** MobiFlight Connector 11.2 or later, and **MobiFlight's WASM
module**, which the Connector installs. Every light, switch and button is a Fenix L-var read
or written through that module. FSUIPC is not needed, and the Fenix needs no setting of its
own.

## Board names and profiles

Name each board after its panel, and merge that panel's profile from
[`profiles/Fenix-A320/`](../profiles/Fenix-A320/) into your project. See
[MobiFlight profiles](handbook.md#mobiflight-profiles) in the handbook for how, and for
generating your own. The device name is what the Connector calls the panel's custom device
when you add it. Leave it as it is: the profiles look for exactly that name.

| Panel | Board name | Device name | Profile |
|---|---|---|---|
| Warning panel, captain | `A320 WARN L` | `A320 Warn Capt` | [Warning-Captain](../profiles/Fenix-A320/Annunciator-Warning-Captain-FenixA320.mfproj) |
| Warning panel, first officer | `A320 WARN R` | `A320 Warn FO` | [Warning-FO](../profiles/Fenix-A320/Annunciator-Warning-FO-FenixA320.mfproj) |
| ECAM control panel | `A320 ECP` | `A320 ECAM Ctl` | [ECAM-Control](../profiles/Fenix-A320/Annunciator-ECAM-Control-FenixA320.mfproj) |
| EXT LT | `A320 EXT LT` | `A320 Ext Lights` | [Lights-Exterior](../profiles/Fenix-A320/Annunciator-Lights-Exterior-FenixA320.mfproj) |
| INT LT | `A320 INT LT` | `A320 Int Lights` | [Lights-Interior](../profiles/Fenix-A320/Annunciator-Lights-Interior-FenixA320.mfproj) |

`tools/mfsim.py setup a320_ecp` (and so on) sets a board up on the bench with these names.

## The profiles

| File | Outputs | Touch buttons |
|------|---------|---------------|
| `Annunciator-Warning-Captain-FenixA320.mfproj` | 5 lamps | 4 |
| `Annunciator-Warning-FO-FenixA320.mfproj` | 5 lamps | 4 |
| `Annunciator-ECAM-Control-FenixA320.mfproj` | 14 key lights | 18 keys |
| `Annunciator-Lights-Exterior-FenixA320.mfproj` | 8 switch positions | 16: each switch's two halves |
| `Annunciator-Lights-Interior-FenixA320.mfproj` | 3 switch positions | 6 |

**Lights.** Each lamp reads the Fenix's own indicator L-var (`I_…`). MASTER WARN and MASTER
CAUT each have two of them, one for each half of the light, and the lamp lights for either.

**Shared outputs** on the two warning panels and the ECAM control panel:

- **Night dimming** (`102`) when the ANN LT switch is at DIM: `(L:S_OH_IN_LT_ANN_LT) 0 ==`.
- **Lamp test** (`103`) when it is at TEST: `(L:S_OH_IN_LT_ANN_LT) 2 ==`.
- **Bus unpowered** (`107`) while DC 1, DC 2 and DC ESS are all off:
  `(L:B_ELEC_BUS_POWER_DC_1) (L:B_ELEC_BUS_POWER_DC_2) max (L:B_ELEC_BUS_POWER_DC_ESS) max 0.5 <`.
  We don't know which bus feeds which light in the Fenix. So a panel goes dark only when the
  aircraft has no DC at all, because going dark with power on would be the worse mistake.

The panels read ANN LT themselves because no source shows that the Fenix's indicator L-vars
already include the test or the dimming.

The switch boards have none of these outputs. A switch stays where it is whether lit or
not, and the overhead's printed names are lit by its integral lighting, not by ANN LT.

**Switches.** A lights board shows each switch's own L-var (`S_OH_…`). Tapping the upper half
of a switch steps that L-var up one position, and the lower half steps it down, never past the
ends: `(L:S_OH_EXT_LT_STROBE) 1 + 2 min (>L:S_OH_EXT_LT_STROBE)`. The handle on the board moves
when the L-var does, so it always shows where the sim's switch is.

**Buttons.** HubHop has two conventions for the Fenix's momentary buttons, and each button uses
one of them:

| Convention | Press | Release | Used by |
|---|---|---|---|
| `set` | `1 (>L:S_X)` | `0 (>L:S_X)` | every glareshield and ECAM button, as HubHop has them for V2 |
| `counter` | `(L:S_X) ++ (>L:S_X)` | `(L:S_X) s0 2 % 0 != if{ l0 ++ (>L:S_X) }` | HubHop's FCU buttons. Its ECAM ENG preset moved to this convention in July 2025, so V3 may use it for others |

Every button starts as `set`. If a button does nothing in V3, try `counter`: add its L-var to
`BUTTON_STYLE` in `tools/profiles/fenix_a320.py` and regenerate, or paste the two lines above
into the button's press and release in the Connector.

## Message reference

What MobiFlight sends each panel. The Fenix L-vars are the profiles' bindings. Every panel
also takes the messages all panels share, 100–107: see the handbook's
[message reference](handbook.md#message-reference).

**Warning panels.** Payload `0` dark, `1` lit, `2` blinking. The first officer's panel uses
`_FO` in place of `_CAPT`.

| ID | Lamp | Fenix |
|---|---|---|
| 0 | MASTER WARN (red) | `I_MIP_MASTER_WARNING_CAPT`, `I_MIP_MASTER_WARNING_CAPT_L` |
| 1 | MASTER CAUT (amber) | `I_MIP_MASTER_CAUTION_CAPT`, `I_MIP_MASTER_CAUTION_CAPT_L` |
| 2 | AUTO LAND (red) | `I_MIP_AUTOLAND_CAPT` |
| 3 | SIDE STICK PRIORITY arrow (red: the other pilot has priority) | `I_FC_SIDESTICK_PRIORITY_CAPT_ARROW` |
| 4 | CAPT or F/O (green: this pilot has priority) | `I_FC_SIDESTICK_PRIORITY_CAPT` |

Touch buttons: `MASTER WARN CAPT`, `MASTER CAUT CAPT`, `AUTO LAND CAPT` and `CHRONO CAPT`, which
press `S_MIP_MASTER_WARNING_CAPT`, `S_MIP_MASTER_CAUTION_CAPT`, `S_MIP_AUTOLAND_CAPT` and
`S_MIP_CHRONO_CAPT`. The first officer's panel uses `FO` in each.

**ECAM control panel.** The light bar above each key's legend: payload `0` dark, `1` lit,
`2` blinking.

| ID | Key | Fenix | ID | Key | Fenix |
|---|---|---|---|---|---|
| 0 | ENG | `I_ECAM_ENGINE` | 7 | COND | `I_ECAM_COND` |
| 1 | BLEED | `I_ECAM_BLEED` | 8 | DOOR | `I_ECAM_DOOR` |
| 2 | PRESS | `I_ECAM_CAB_PRESS` | 9 | WHEEL | `I_ECAM_WHEEL` |
| 3 | ELEC | `I_ECAM_ELEC` | 10 | F/CTL | `I_ECAM_FCTL` |
| 4 | HYD | `I_ECAM_HYD` | 11 | STS | `I_ECAM_STATUS` |
| 5 | FUEL | `I_ECAM_FUEL` | 12 | CLR, left | `I_ECAM_CLR_LEFT` |
| 6 | APU | `I_ECAM_APU` | 13 | CLR, right | `I_ECAM_CLR_RIGHT` |

T.O CONFIG, EMER CANC, ALL and RCL have no light. Every key is a touch button, named as on the
panel except `TO CONFIG`, `FCTL`, `CLR L` and `CLR R`, because MobiFlight button names cannot
contain `.` or `/`. Each key sets the matching `S_ECAM_…` L-var: `S_ECAM_TO`,
`S_ECAM_EMER_CANCEL`, `S_ECAM_ENGINE`, `S_ECAM_BLEED`, `S_ECAM_CAB_PRESS`, `S_ECAM_ELEC`,
`S_ECAM_HYD`, `S_ECAM_FUEL`, `S_ECAM_APU`, `S_ECAM_COND`, `S_ECAM_DOOR`, `S_ECAM_WHEEL`,
`S_ECAM_FCTL`, `S_ECAM_ALL`, `S_ECAM_CLR_LEFT`, `S_ECAM_STATUS`, `S_ECAM_RCL` and
`S_ECAM_CLR_RIGHT`.

**EXT LT and INT LT.** The payload is the switch's position, counted as the Fenix counts it:
`0` is the bottom position. The touch buttons are the switch's name followed by `UP` or
`DOWN`, such as `STROBE UP` or `LAND L DOWN`.

| ID | EXT LT switch | Positions | Fenix | Buttons |
|---|---|---|---|---|
| 0 | STROBE | 0 OFF, 1 AUTO, 2 ON | `S_OH_EXT_LT_STROBE` | `STROBE` |
| 1 | BEACON | 0 OFF, 1 ON | `S_OH_EXT_LT_BEACON` | `BEACON` |
| 2 | WING | 0 OFF, 1 ON | `S_OH_EXT_LT_WING` | `WING` |
| 3 | NAV & LOGO | 0 OFF, 1, 2 | `S_OH_EXT_LT_NAV_LOGO` | `NAV LOGO` |
| 4 | RWY TURN OFF | 0 OFF, 1 ON | `S_OH_EXT_LT_RWY_TURNOFF` | `RWY TURN OFF` |
| 5 | LAND L | 0 RETRACT, 1 OFF, 2 ON | `S_OH_EXT_LT_LANDING_L` | `LAND L` |
| 6 | LAND R | 0 RETRACT, 1 OFF, 2 ON | `S_OH_EXT_LT_LANDING_R` | `LAND R` |
| 7 | NOSE | 0 OFF, 1 TAXI, 2 T.O | `S_OH_EXT_LT_NOSE` | `NOSE` |

| ID | INT LT switch | Positions | Fenix | Buttons |
|---|---|---|---|---|
| 0 | ICE IND & STBY COMPASS | 0 OFF, 1 ON | `S_OH_IN_LT_ICE` | `ICE IND` |
| 1 | DOME | 0 OFF, 1 DIM, 2 BRT | `S_OH_INT_LT_DOME` | `DOME` |
| 2 | ANN LT | 0 DIM, 1 BRT, 2 TEST | `S_OH_IN_LT_ANN_LT` | `ANN LT` |

## Beta checklist

For whoever first runs these panels on Fenix V3. Before you start:

- every board is flashed with the current build and named as in
  [Board names and profiles](#board-names-and-profiles);
- each panel's profile is merged into your project;
- **Run** is pressed.

Work through the list in order, because later steps rely on earlier ones. For anything that
doesn't happen as described, note the step number, what you saw, and your Fenix version.
If something is wrong, look at that row's **Raw Value** in the Connector: it shows what the
Fenix actually sends.

**Power**

1. Load the Fenix cold and dark. The warning panels and the ECP are dark. The two lights
   boards are not: they show the switches as the Fenix has them.
2. Turn on external power or the APU. The warning panels and the ECP light up. If a panel
   stays dark, check the *Bus unpowered* row's **Final Value**. It should be 0. If it stays
   at 1, one of the three `B_ELEC_BUS_POWER_*` names is wrong for V3: say which ones show a
   Raw Value. Until that is fixed, deactivating the row brings the panel back.
3. Batteries only, with no external power or APU: is the panel lit or dark? Either is
   acceptable. We would like to know which.

**ANN LT**

4. Set ANN LT to **TEST** in the virtual cockpit (VC). Every lamp on the warning panels and
   the ECP lights.
5. Set it to **DIM**. The lit lamps dim. Set it back to BRT.
6. Did the Fenix's own indicator L-vars go to 1 during TEST (look at their Raw Values)? This
   tells us whether the profiles need to read ANN LT at all.

**Warning panels**

7. **MASTER CAUT.** Bring up any amber caution: for example, switch a fuel pump OFF with an
   engine running. MASTER CAUT lights steady on both panels. Tap it on the board. It goes
   out, and the VC's button springs back rather than staying pressed. Leave the caution
   showing for step 16, and undo it after step 18.
8. **MASTER WARN.** On the ground with the flaps up, tap **T.O CONFIG** on the ECP board.
   That gives a CONFIG warning. MASTER WARN lights on both panels. Does it **flash** on the
   board, as it does in the VC? If the board's lamp is steady while the VC's flashes, the
   L-var is steady. The fix is a transformation `if($>0,2,0)` on that row, which makes the
   board flash it.
9. Tap MASTER WARN on the board. It goes out.
10. **CHRONO.** Tap it. The chrono on that pilot's clock starts. Tap again to stop it.
11. **AUTO LAND.** Tap it and watch the VC: does the button move? The light itself only
    comes on in an autoland. Note it if you fly one.
12. **SIDE STICK PRIORITY.** These need the other pilot's stick, so they can probably be
    checked only with step 4. Note it if you know a way to light them in the Fenix.

**ECAM control panel**

13. Tap ENG, BLEED, PRESS, ELEC, HYD, FUEL, APU, COND, DOOR, WHEEL and F/CTL in turn. The
    lower display shows each page, and that key's bar lights on the board. Tapping the lit key
    again hands the display back to its automatic page. If a key does nothing, try the
    `counter` convention ([The profiles](#the-profiles)).
14. **Bar colour.** Compare a lit bar with the VC's. We drew it white; if the Fenix's is
    another colour, say which.
15. **ALL.** Hold it down: the pages step through, one a second. Let go: the display stays
    on the page it had reached.
16. **CLR and STS.** With a caution showing (step 7), both CLR keys light. Tap CLR. The
    caution clears, and STS lights if there is a status page. Tap STS: the status page shows.
    Tap CLR until STS goes out.
17. **RCL.** Tap it: the cleared caution comes back.
18. **EMER CANC**, last, because it cancels a caution for the rest of the flight. With a
    caution showing, tap it. The caution goes. Holding RCL for 3 seconds brings it back.

**EXT LT**

19. Move each switch in the VC through all its positions. The board's handle follows, to
    the right position: STROBE OFF / AUTO / ON, NAV & LOGO OFF / 1 / 2, LAND RETRACT / OFF / ON,
    NOSE OFF / TAXI / T.O.
20. On the board, tap the upper half of each switch, then the lower half. The VC's switch
    moves one position each time and stops at the ends. Tapping LAND L moves only the left
    one.

**INT LT**

21. As steps 19 and 20, for ICE IND & STBY COMPASS, DOME and ANN LT.
22. Tap ANN LT up to TEST on the board. Every lamp on the other A320 boards lights, as in
    step 4.

## The demo

DEMO on the splash plays a scene on each A320 panel, and an A320 board plays only those
scenes:

- **Warning panels:** the chrono started; a caution, acknowledged; a warning, flashing until
  it is pressed out; the other pilot taking priority, then this one; an AUTO LAND warning.
- **ECAM control panel:** a look through the system pages a key at a time; ALL held down;
  a caution cleared with CLR; the status page; RCL.
- **EXT LT:** a flight's worth of exterior lights, from cold and dark through push, taxi and
  take-off, to the landing lights retracted at 10,000 ft.
- **INT LT:** the dome light, the annunciator test, the ice light, and a night cockpit.

The scenes are in `Annunciator/A320/A320Scenes.cpp`.

## Where the look comes from

The panels are drawn from these straight-on pictures, used as layout references only. None
of them is copied into this repository.

- **Glareshield:** aviationhunt.com's A320 glareshield warning panel drawings, captain's and
  first officer's, and the warning panel diagram in the FlyByWire A32NX documentation
  (docs.flybywiresim.com).
- **ECAM control panel:** aviationhunt.com's pedestal drawing, and the FlyByWire
  documentation's ECAM control panel image.
- **EXT LT and INT LT:** the FlyByWire documentation's exterior and interior lighting panel
  images, checked against Wikimedia Commons' photographs of a real A320 overhead.

What they gave the A320 panels, none of it borrowed from the 737:

- **The panel face** is Airbus blue-grey, with its placards printed in white: CHRONO, SIDE
  STICK PRIORITY, EXT LT, INT LT, the LAND bracket, and every switch position.
- **A glareshield pushbutton** is a black cap in a thin light bezel. Its legend lights in
  red, amber or green on the black; the cap itself never lights. Unlit, the legend is grey
  and readable, as in the pictures.
- **The side stick priority light** is one cap holding two lights: a red outline arrow
  above, and a green CAPT or F/O, boxed, below. **CHRONO** is a small round black button in
  a chrome ring.
- **An ECAM key** is a black key with a white legend that is always lit. The light is a bar
  above the legend: one bar on the page keys, three thinner ones on CLR and STS. EMER CANC is
  the one red cap, with its guard at its left.
- **The overhead switches** are each drawn with the handle they have: a slim chrome bat
  (WING, RWY TURN OFF, NOSE, ICE IND, ANN LT), a square-ended paddle (STROBE, BEACON,
  NAV & LOGO, DOME), and the wide three-dot lever of LAND L and R. Each sits in a round black
  well with a bronze rim. In its middle position a three-position switch's handle points
  straight out at you, so you see its end.

The splash's A320 silhouette was drawn for this repository: see
[`art/README.md`](../art/README.md).

## Known gaps

- **Unchecked on Fenix V3:** every binding. See the [beta checklist](#beta-checklist).
- **The light bar colour** on the ECAM keys is drawn white, which is our reading of the
  pictures.
- **Not drawn:** the ECP's display brightness knobs (`A_DISPLAY_BRIGHTNESS_ECAM_U` and `_L`),
  the OVHD INTEG LT knob (`A_OH_LIGHTING_OVD`) and ATC MSG.
- **Not used:** `I_ECAM_EMER_CANCEL`, which the Fenix has although the real key has no light;
  `S_FC_CAPT_PRIORITY` and `S_FC_FO_PRIORITY`, which look like the sidesticks' takeover
  buttons rather than anything on the glareshield; and `S_OH_EXT_LT_LANDING_BOTH`.
- **No 3D-printed mounts** for the A320 yet.
