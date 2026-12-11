"""What every add-on's profiles share: the .mfproj format MobiFlight Connector reads, how a
profile finds its board, and the checks that hold whatever the aircraft.

An add-on module (pmdg_737_800.py, fenix_a320.py) gives:

    NAME       what the profiles are for, "PMDG 737-800"
    FOLDER     their folder under profiles/, "PMDG-737-800"
    SLUG       the end of each file's name, "PMDG737-800"
    FSUIPC     whether the profiles need FSUIPC7 (the project's FSUIPC feature)
    PANELS     key -> (custom device type, device JSON, file title, outputs, event buttons,
               code buttons, firmware file and zone table holding the buttons' names)
    shared_rows(panel)   the rows every panel of it carries after its own: dimming, lamp
               test, and the bus its lights follow
    event_input(panel, button, event_name, n, hold, route)   for an add-on with event
               buttons: (press action, release action or None, label)
    TEST_TEXT  {(panel, message id): text} the Connector's test shows on a text display
    UNBOUND_ZONES  {panel: [zone, ...]} the firmware sends but nothing is bound to yet

An output row is (message id, label, sim field or L-var expression, FSUIPC offset or None,
size, offset type[, transformation, test value]). A code button is (name, code on press,
code on release or None, the add-on's events the code uses, label). The file format is what
MobiFlight Connector writes (_version 0.9; 11.2 migrates it on load).
"""

import hashlib
import json
import os
import re
import sys
import uuid
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
ROOT = TOOLS.parent
sys.path.insert(0, str(TOOLS))
import mfsim  # noqa: E402 -- the board names setup gives; mfsim needs pyserial only to talk

OUT_DIR = ROOT / "profiles"
DEVICES = ROOT / "Annunciator" / "Community" / "devices"
FIRMWARE = ROOT / "Annunciator"

# How a profile finds its board. The Connector's auto-binding (ControllerAutoBinder.cs):
#   1. a connected board with the profile's serial (and name): bound as it is;
#   2. else exactly one connected board with the profile's NAME and serial prefix ("SN-"):
#      bound to it, and that board's serial is written into the project;
#   3. else several such boards, or the profile's name twice in one project: the user picks.
# The default profiles rely on 2: board names from mfsim (one per panel, the names `setup`
# gives) and a placeholder serial per panel. The placeholders are distinct because the
# auto-binder tells a project's boards apart by name AND serial, and valid serials (SN- and 12
# hex digits) because the Connector reads the prefix off them.
#
# A profile records only a controller's name and serial, never which board it is, so panels
# on a 3.2in board and a 3.5in board mix freely in one project -- the panels themselves are
# identical on both.
BOARD_NAME = "Annunciator"  # the 3.2in board's default name; the 3.5in board's is "Annunciator 35"
PANEL_BOARD_NAMES = mfsim.PANEL_BOARD_NAMES

INT, STRING = 0, 2  # FSUIPCOffsetType: Integer=0, Float=1, String=2 (serialised as numbers)
LVAR = "lvar"       # not FSUIPC: an L-var read through MobiFlight's WASM module (SimConnect)

# The Connector's own rule for a device or board name.
NAME_MAX = 16
NAME_RESERVED = ":.;,#/|"

GUID_NS = uuid.UUID("6f2c1d52-3b0e-4f5a-9c1e-4a9d7a0e2b11")
SERIAL_RE = re.compile(r"^SN-[0-9A-F]{12}$")


def name_problem(name):
    if not name or name != name.strip():
        return "empty, or with leading/trailing spaces"
    if len(name) > NAME_MAX:
        return "longer than %d characters" % NAME_MAX
    bad = [c for c in NAME_RESERVED if c in name]
    if bad:
        return "contains %s" % " ".join(bad)
    return None


def device_name(addon, panel):
    """A panel's default device name: its device definition's label, which is what the
    Connector names the device when it is added."""
    return json.loads((DEVICES / addon.PANELS[panel][1]).read_text(encoding="utf-8"))["Info"]["Label"]


def output(panel, dtype, dname, board, mid, label, field, offset, size, otype, expr=None, test=None,
           test_text=""):
    # Stable GUIDs keep regenerated files diffable. The Connector never updates by GUID: a
    # merged file is appended alongside whatever is there, so remove the old tab first.
    guid = str(uuid.uuid5(GUID_NS, "%s:%s:%d" % (panel, board["serial"], mid)))
    if otype == LVAR:
        # Read through MobiFlight's WASM module: VarType 2 is CODE, an RPN expression.
        source = {"SimConnectValue": {"UUID": "", "Value": field, "VarType": 2},
                  "Type": "SimConnectSource"}
    else:
        source = {
            # A string offset is always read 255 bytes long up to its NUL, whatever Size says;
            # 255 is what the Connector's own editor writes for one.
            # The Connector ANDs the mask into every integer read (FsuipcHelper.cs), so it
            # must span the whole read: 255 on a multi-byte read would keep only its first byte.
            "FSUIPC": {"Offset": offset, "Size": 255 if otype == STRING else size, "OffsetType": otype,
                       "Mask": 255 if otype == STRING else (1 << 8 * size) - 1, "BcdMode": False},
            "Type": "FsuipcSource",
        }
    if otype == STRING:
        test_value = {"type": STRING, "Float64": 0.0, "String": test_text}
    else:
        test_value = {"type": INT, "Float64": float(1 if test is None else test), "String": None}
    return {
        "Source": source,
        "TestValue": test_value,
        "Device": {"CustomType": dtype, "CustomName": dname, "MessageType": mid, "Value": "",
                   "Name": dname, "Type": "CustomDevice"},
        "DeviceType": "CustomDevice",
        "DeviceName": dname,
        "GUID": guid,
        "Active": True,
        "Name": ("%s - %s  [%s 0x%04X]" % (dname, label, field, offset)) if offset is not None
                else "%s - %s  [%s]" % (dname, label, field),
        "Type": "OutputConfigItem",
        "Controller": {"Name": board["name"], "Serial": board["serial"]},
        "Preconditions": [],
        "Modifiers": {"Items": ([{"Type": "Transformation", "Expression": expr, "Active": True}]
                                if expr else [])},
    }


def code_action(code):
    """An action running calculator code through MobiFlight's WASM module."""
    return {"Type": "MSFS2020CustomInputAction", "Command": code}


def touch_input(panel, dname, board, button, press, release, label):
    guid = str(uuid.uuid5(GUID_NS, "%s:%s:touch:%s" % (panel, board["serial"], button)))
    return {
        # The firmware sends the button like one wired to the board -- "7,<name>,0;" on press,
        # "7,<name>,1;" on release -- and the Connector matches it by name. The name is not a
        # device in the board's config, which is fine: matching never looks there.
        "button": {"onPress": press, "onRelease": release,
                   "onLongRelease": None, "onHold": None,
                   "LongReleaseDelay": 350, "HoldDelay": 350, "RepeatDelay": 0},
        "Device": {"Name": button, "Type": "Button"},
        # The pre-11.2 form of Device. 11.2 migrates it away; 11.0/11.1 match on it.
        "DeviceName": button,
        "DeviceType": "Button",
        "GUID": guid,
        "Active": True,
        "Name": "%s - touch %s  [%s]" % (dname, button, label),
        "Type": "InputConfigItem",
        "Controller": {"Name": board["name"], "Serial": board["serial"]},
        "Preconditions": [],
        "Modifiers": {"Items": []},
        "ConfigRefs": [],
    }


def touch_inputs(addon, panel, dname, board, route):
    _, _, _, _, events, codes, _ = addon.PANELS[panel]
    items = []
    for button, event_name, n, hold in events:
        press, release, label = addon.event_input(panel, button, event_name, n, hold, route)
        items.append(touch_input(panel, dname, board, button, press, release, label))
    for button, press_code, release_code, _events, *what in codes:
        press = code_action(press_code)
        release = code_action(release_code) if release_code else None
        items.append(touch_input(panel, dname, board, button, press, release,
                                 (what[0] if what else "knob code") + (" + release" if release_code else "")))
    return items


def config_file(addon, panel, board, dname, route):
    dtype, _, title, rows, _, _, _ = addon.PANELS[panel]
    items = []
    # A lamp row is (id, label, field, offset, size, type), and may carry a transformation
    # and a test value after that when the sim's value is not simply the lamp's state.
    for row in list(rows) + addon.shared_rows(panel):
        mid, label, field, off, size, otype = row[:6]
        expr, test = (row[6], row[7]) if len(row) > 6 else (None, None)
        items.append(output(panel, dtype, dname, board, mid, label, field, off, size, otype,
                            expr, test, addon.TEST_TEXT.get((panel, mid), "")))
    items += touch_inputs(addon, panel, dname, board, route)
    # The tab's label carries a short hash of what is in it, so a tab merged from an older
    # generation can be told apart from a current one.
    # It goes first: the Connector cuts a long tab name short, and the code must stay visible.
    stamp = hashlib.sha1(json.dumps(items, sort_keys=True).encode()).hexdigest()[:6]
    label = "[%s] %s" % (stamp, title)
    return {"Label": label, "FileName": None, "ReferenceOnly": False,
            "EmbedContent": True, "ConfigItems": items}


def project(name, config_files, fsuipc):
    return {
        "Name": name,
        "ConfigFiles": config_files,
        "Sim": "msfs",
        "Aircraft": [],
        "Features": {"FSUIPC": fsuipc, "ProSim": False},
        "_version": "0.9",
    }


def profile_path(addon, title):
    return OUT_DIR / addon.FOLDER / ("Annunciator-%s-%s.mfproj" % (title, addon.SLUG))


def combined_path(addon):
    return OUT_DIR / addon.FOLDER / ("Annunciator-Combined-%s.mfproj" % addon.SLUG)


def write_profile(path, data):
    """UTF-8 and LF whatever the platform: Path.write_text would write Windows' own line ends,
    so the same board would give different bytes there than the checked-in profiles have."""
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(json.dumps(data, indent=2) + "\n")


# ---- Checks every add-on gets ------------------------------------------------------------
def zone_names(source, table):
    """The string literals in one zone table of a panel's .cpp, from the table's opening
    brace to its closing '};'."""
    m = re.search(r"\b%s\s*\[[^\]]*\]\s*=\s*\{(.*?)\};" % re.escape(table), source, re.S)
    if not m:
        return None
    return re.findall(r'"([^"\\]*)"', m.group(1))


def check_touch_names(addon):
    """Each panel's bindings against the zone table the firmware sends names from, both ways:
    a binding the firmware never sends would silently never fire, and a zone with no binding
    would be a dead button."""
    problems = []
    for panel, spec in addon.PANELS.items():
        bound = [t[0] for t in spec[4]] + [c[0] for c in spec[5]]
        for button in bound:
            if any(c in button for c in ",;\\"):
                problems.append("%s: button %r contains a character the serial protocol reserves"
                                % (panel, button))
        for dup in sorted({b for b in bound if bound.count(b) > 1}):
            problems.append("%s: button %r is bound twice" % (panel, dup))
        if not spec[6]:
            if bound:
                problems.append("%s: has bindings but no firmware zone table" % panel)
            continue
        path, table = spec[6]
        zones = zone_names((FIRMWARE / path).read_text(encoding="utf-8"), table)
        if zones is None:
            problems.append("%s: zone table %s not found in %s" % (panel, table, path))
            continue
        for dup in sorted({z for z in zones if zones.count(z) > 1}):
            problems.append("%s: zone %r appears twice in %s" % (panel, dup, table))
        for button in sorted(set(bound) - set(zones)):
            problems.append("%s: button %r is bound but %s never sends it" % (panel, button, table))
        known_unbound = set(addon.UNBOUND_ZONES.get(panel, []))
        for button in sorted(set(zones) - set(bound) - known_unbound):
            problems.append("%s: zone %r in %s has no binding" % (panel, button, table))
        for button in sorted(known_unbound - set(zones)):
            problems.append("%s: %r is listed in UNBOUND_ZONES but %s never sends it"
                            % (panel, button, table))
    return problems


def check_labels(addon):
    problems = []
    for panel in addon.PANELS:
        why = name_problem(device_name(addon, panel))
        if why:
            problems.append("%s: device definition label %r is %s" % (panel, device_name(addon, panel), why))
    return problems


# ---- Finding the boards ------------------------------------------------------------------
def scan_boards(by_type):
    """Ask every Annunciator board on a USB port who it is and what it is set up as.

    Speaks the Connector's own protocol through tools/mfsim.py: kGetInfo for the board's
    type, name and serial, kGetConfig for the custom device stored on it. Boards are found by
    USB vendor and product id, as the Connector does, so other serial devices are not
    spoken to. Nothing is written to a board. `by_type` maps a custom device type to its
    panel's key.

    Returns ({panel: {"serial", "name"}}, {panel: device name}). Exits, saying what to do, if
    nothing usable is found; a board it cannot use is reported and left out."""
    try:
        import serial
        from serial.tools import list_ports
    except ImportError:
        sys.exit("--scan needs pyserial. Install it with:  py -m pip install pyserial\n"
                 "(or pip3 / python3 -m pip install pyserial), then run this again.")

    ports = mfsim.matching_ports(list_ports.comports())
    if not ports:
        sys.exit("no Annunciator board found on a USB port. Is it plugged in (3.2in: with a "
                 "USB-A to USB-C cable)? Or give the boards by hand with --serial / --board.")

    boards, names, owner = {}, {}, {}
    for p in sorted(ports, key=lambda p: p.device):
        # Windows hands a port over with DTR and RTS in whatever state its driver likes, and on
        # the 3.2in board those lines are its reset and boot-select. Opened with DTR on, a
        # glitch there strands the board in its bootloader -- the Connector's own problem, and
        # what the launcher exists to prevent. Opened with both off, a glitch can only reboot
        # it into the firmware, which answers again within a second or two, and the retries in
        # wait_ready() cover that. Elsewhere the gentler open (DTR on) does not reboot it.
        try:
            board = mfsim.Board(p.device, dtr=(os.name != "nt"), quiet=True)
        except (serial.SerialException, OSError) as e:
            print("skip  %s: could not open it (%s). Is MobiFlight Connector still running? "
                  "Close it and try again." % (p.device, str(e).strip()))
            continue
        # Windows raises (a PermissionError inside a SerialException) when the board drops off
        # the USB bus mid-conversation, as it does if it resets; macOS and Linux just go quiet.
        try:
            try:
                info = board.wait_ready()
                board.send(mfsim.K_GET_CONFIG)
                config = board.expect(mfsim.K_INFO)
            finally:
                board.close()
        except (serial.SerialException, OSError) as e:
            print("skip  %s: the board stopped answering (%s). Unplug it, plug it in again and "
                  "scan again." % (p.device, str(e).strip()))
            continue
        if not info or len(info) < 3:
            print("skip  %s: no answer. Is this board running the Annunciator firmware (README, "
                  "Setup)? If it is, unplug it, plug it in again and re-run." % p.device)
            continue
        btype, bname, bserial = info[0], info[1], info[2].strip().upper()
        if not SERIAL_RE.match(bserial):
            print("skip  %s: it reports %r as its serial number, which is not one the Connector "
                  "would show" % (p.device, info[2]))
            continue
        devices = []
        for entry in (config[0].split(":") if config and config[0] else []):
            parts = entry.split(".")
            if len(parts) >= 5 and parts[0] == "17":   # a custom device: type, pin, brightness, name
                devices.append((parts[1], parts[4]))
        shown = "%s/ %s" % (bname, bserial)
        if not devices:
            print("skip  %s: %s has no panel set up. Choose its panel in the Connector (README, "
                  "Setup; or `mfsim.py setup`), then scan again." % (p.device, shown))
            continue
        dtype, dname = devices[0]
        panel = by_type.get(dtype)
        if panel is None:
            print("skip  %s: %s carries %r, which is not a panel this project knows"
                  % (p.device, shown, dtype))
            continue
        if panel in boards:
            sys.exit("%s and %s are both set up as %s. A profile addresses one board per panel; "
                     "give the second one a different panel, or generate it by hand with --board."
                     % (owner[panel], p.device, dtype))
        print("found %-6s %-27s %s on %s -> %s" % (p.device, shown, dname, btype, panel))
        boards[panel], names[panel], owner[panel] = {"serial": bserial, "name": bname}, dname, p.device
    if not boards:
        sys.exit("no board could be used (see above)")
    return boards, names


def split_board(value, what):
    """A board as given: 'SN-...', or pasted the way the Connector shows boards,
    'Name/ SN-...'. Returns (serial, name or None)."""
    name, sep, s = value.strip().rpartition("/")
    s = s.strip().upper()
    if not SERIAL_RE.match(s):
        sys.exit("%s: %r is not a board serial (SN- and 12 hex digits, as the Connector shows it)"
                 % (what, value))
    return s, (name.strip() or None) if sep else None


def parse_pairs(values, what, keys):
    out = {}
    for v in values or []:
        key, sep, val = v.partition("=")
        key = key.strip()
        if not sep or key not in keys:
            sys.exit("--%s wants PANEL=VALUE with PANEL one of %s, got %r"
                     % (what, ", ".join(keys), v))
        if key in out:
            sys.exit("--%s gives %s twice" % (what, key))
        out[key] = val.strip()
    return out
