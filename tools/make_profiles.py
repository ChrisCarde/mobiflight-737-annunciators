#!/usr/bin/env python3
"""Generate MobiFlight panel configs (.mfproj), one per panel and sim add-on, to merge into a project.

One file per panel. Each holds one config tab: outputs that read the aircraft and send it to
the panel's custom device, and -- on touch panels -- inputs that send the pressed button to
the aircraft. Merge it into the project you fly with: in Connector 11.2+, the + after the last
tab > From existing project. File > Open would REPLACE that project instead.

    python3 tools/make_profiles.py                                  # every panel, by board name
    python3 tools/make_profiles.py --aircraft pmdg-737-800          # one add-on's panels
    python3 tools/make_profiles.py --scan                           # the boards plugged in
    python3 tools/make_profiles.py --serial SN-XXXXXXXXXXXX
    python3 tools/make_profiles.py --board door=SN-AAAA:Doors --board mcs_both=SN-BBBB:Glareshield

The profiles land in profiles/<add-on>/, one folder per add-on. What each add-on reads and
sends, and what it needs on the sim PC, is in its module in tools/profiles/ and its page in
docs/.

By default a profile finds its board by NAME: each panel's profile is made out for a board
named after the panel ("Annun DOOR", "Annun MCS R" -- the names tools/mfsim.py setup gives,
listed in tools/panels.py), with a placeholder serial no real board has. The Connector's
auto-binding then attaches it to the one connected board of that name and records that
board's serial in the project. So the profiles in profiles/ work on anyone's boards, without
a scan, as long as each board carries its panel's name. Two boards of one name, or a board
still on its default name, and the Connector asks which board to use.

--scan asks each Annunciator board plugged into this PC for its serial number, its name and
the panel it is set up as, and writes the profiles for exactly those boards -- nothing to look
up or type. Close MobiFlight Connector first (it holds the boards' ports) and set each board up
as a panel in the Connector (README, Setup) before scanning. It needs pyserial:
py -m pip install pyserial.

A board holds one panel. With --board, each named panel is bound to its own board (and, after
the colon, that board's name as the Connector shows it), and Annunciator-Combined-*.mfproj
holds all of them, one tab each -- merge that one file when several panels are plugged in.

The Connector finds the board by serial, or failing that by name, and the panel by the custom
device's name, so they must match the board. The device names are the device definitions' labels -- what
the Connector names a device when you add it, and what tools/mfsim.py setup uses -- so they
match unless you renamed the device (then pass --name door="..."). A name is at most 16
characters, none of : . ; , # / |.

The touch buttons are always checked against the firmware's zone tables, both ways. For the
PMDG 737-800, --offsets-text and --sdk-header also cross-check every FSUIPC offset and event
number against FSUIPC's and PMDG's own files.
"""

import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from profiles import mfproj, pmdg_737_800, fenix_a320  # noqa: E402
from profiles.mfproj import BOARD_NAME, name_problem, split_board, parse_pairs  # noqa: E402

# Every add-on, by the name --aircraft takes, in the order their panels' placeholder serials
# run: a new add-on goes last, so the profiles already published keep theirs.
ADDONS = {
    "pmdg-737-800": pmdg_737_800,
    "fenix-a320": fenix_a320,
}

# panel -> its add-on, over every add-on. Panel keys are unique across add-ons.
PANEL_ADDON = {panel: addon for addon in ADDONS.values() for panel in addon.PANELS}
assert len(PANEL_ADDON) == sum(len(a.PANELS) for a in ADDONS.values()), "a panel key is in two add-ons"
assert set(mfproj.PANEL_BOARD_NAMES) == set(PANEL_ADDON), \
    "tools/panels.py names a different set of panels than the add-ons bind"


def name_board(panel):
    """The board a default profile is made out for: the panel's board name, found by the
    Connector's auto-binding, and a placeholder serial that is this panel's alone."""
    return {"name": mfproj.PANEL_BOARD_NAMES[panel],
            "serial": "SN-%012X" % (list(PANEL_ADDON).index(panel) + 1)}


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--aircraft", choices=list(ADDONS), action="append",
                    help="write only this add-on's profiles; repeat for several (default: all)")
    ap.add_argument("--scan", action="store_true",
                    help="find the Annunciator boards plugged into this PC, read each one's "
                         "serial, name and panel, and write the profiles for those boards "
                         "(close MobiFlight Connector first). Replaces --serial, --board and --name")
    ap.add_argument("--serial", default=None,
                    help="board serial for every panel without its own --board; may be pasted as "
                         "the Connector shows it, 'Name/ SN-...', to give the board's name too "
                         "(default: none -- each panel is made out for a board named after it, "
                         "'Annun DOOR' and so on, which the Connector binds by name)")
    ap.add_argument("--board", action="append", metavar="PANEL=SERIAL[:NAME]",
                    help="bind one panel to its own board, optionally with the board's name "
                         "(default %r; or paste 'Name/ SN-...' as the Connector shows it); repeat "
                         "per panel. Also writes the add-on's Annunciator-Combined file" % BOARD_NAME)
    ap.add_argument("--name", action="append", metavar="PANEL=NAME",
                    help="the custom device's name on the board, if not the definition's label")
    ap.add_argument("--inputs", choices=["wasm", "fsuipc"], default="wasm",
                    help="PMDG 737-800: how master caution and ISDU key presses reach the aircraft: "
                         "click spots through MobiFlight's WASM module (default; the B107's route) "
                         "or PMDG SDK events through FSUIPC7. Doors always use FSUIPC7")
    ap.add_argument("--offsets-text", help="PMDG 737-800: text of FSUIPC's 'Offset Mapping for "
                                           "PMDG 737.pdf' to cross-check every offset before writing")
    ap.add_argument("--sdk-header", help="PMDG 737-800: PMDG_NG3_SDK.h, to cross-check every event number")
    args = ap.parse_args()
    addons = {k: ADDONS[k] for k in ADDONS if not args.aircraft or k in args.aircraft}

    problems = []
    for addon in addons.values():
        problems += mfproj.check_touch_names(addon) + mfproj.check_labels(addon)
    if args.offsets_text:
        problems += pmdg_737_800.check_offsets(
            Path(args.offsets_text).read_text(encoding="utf-8", errors="replace"))
    if args.sdk_header:
        problems += pmdg_737_800.check_events(
            Path(args.sdk_header).read_text(encoding="utf-8", errors="replace"))
    if problems:
        sys.exit("\n".join("FAIL  " + p for p in problems))
    print("OK    touch buttons match the firmware's zone tables, both ways")
    if args.offsets_text:
        print("OK    every offset matches FSUIPC's PMDG 737 table")
    if args.sdk_header:
        print("OK    every event number matches the PMDG SDK header")

    if args.scan and (args.serial or args.board or args.name):
        ap.error("--scan finds each board's serial, name and panel itself; "
                 "do not combine it with --serial, --board or --name")
    panels = [p for p in PANEL_ADDON if PANEL_ADDON[p] in addons.values()]
    default_board = None  # None: each panel by its board name (name_board)
    if args.serial:
        serial, pasted = split_board(args.serial, "--serial")
        default_board = {"serial": serial, "name": pasted or BOARD_NAME}
    by_type = {PANEL_ADDON[p].PANELS[p][0]: p for p in panels}
    boards, scanned_names = mfproj.scan_boards(by_type) if args.scan else ({}, {})
    for panel, value in parse_pairs(args.board, "board", panels).items():
        serial_part, _, explicit = value.partition(":")
        serial, pasted = split_board(serial_part, "--board " + panel)
        explicit = explicit.strip() or None
        if pasted and explicit and pasted != explicit:
            sys.exit("--board %s: the pasted board name %r and :%s disagree" % (panel, pasted, explicit))
        name = explicit or pasted or BOARD_NAME
        why = name_problem(name)
        if why:
            sys.exit("--board %s: board name %r is %s" % (panel, name, why))
        boards[panel] = {"serial": serial, "name": name}
    taken = {}
    for panel, b in boards.items():
        if b["serial"] in taken:
            sys.exit("%s and %s are both on %s -- a board holds one panel"
                     % (taken[b["serial"]], panel, b["serial"]))
        taken[b["serial"]] = panel
    if (boards and not args.scan and default_board and default_board["serial"] in taken
            and len(boards) < len(panels)):
        print("note  panels without --board are written for %s, which --board gives to %s; "
              "merge only the files for the panels you have"
              % (default_board["serial"], taken[default_board["serial"]]))

    names = {k: mfproj.device_name(PANEL_ADDON[k], k) for k in panels}
    names.update(scanned_names)
    for panel, name in parse_pairs(args.name, "name", panels).items():
        why = name_problem(name)
        if why:
            sys.exit("--name %s: %r is %s -- the Connector would not keep it" % (panel, name, why))
        names[panel] = name

    for addon in addons.values():
        combined = []
        for panel in addon.PANELS:
            if args.scan and panel not in boards:
                continue   # no board of that kind is plugged in: nothing to write for it
            by_name = panel not in boards and default_board is None
            board = boards.get(panel) or default_board or name_board(panel)
            cfg = mfproj.config_file(addon, panel, board, names[panel], args.inputs)
            path = mfproj.profile_path(addon, addon.PANELS[panel][2])
            mfproj.write_profile(path, mfproj.project(cfg["Label"], [cfg], addon.FSUIPC))
            n_in = len(addon.PANELS[panel][4]) + len(addon.PANELS[panel][5])
            where = ("any board named %r" % board["name"]) if by_name else (
                "%s (%s)" % (board["serial"], board["name"]))
            print("wrote %-52s %2d outputs%s -> %s on %s, tab %s"
                  % (path.relative_to(mfproj.OUT_DIR).as_posix(), len(cfg["ConfigItems"]) - n_in,
                     (", %2d touch" % n_in) if n_in else "", names[panel], where,
                     cfg["Label"].split("]")[0] + "]"))
            if panel in boards:
                combined.append(cfg)

        path = mfproj.combined_path(addon)
        if combined:
            mfproj.write_profile(path, mfproj.project("Annunciators - %s" % addon.NAME, combined,
                                                      addon.FSUIPC))
            print("wrote %s: %s" % (path.relative_to(mfproj.OUT_DIR).as_posix(),
                                    ", ".join(p for p in addon.PANELS if p in boards)))
        elif path.exists():
            path.unlink()  # from an earlier --board run; its bindings would be stale now
            print("removed stale %s" % path.relative_to(mfproj.OUT_DIR).as_posix())


if __name__ == "__main__":
    main()
