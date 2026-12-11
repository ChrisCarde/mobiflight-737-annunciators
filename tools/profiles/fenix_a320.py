"""The Fenix A320's profiles: its lights and switches read as L-vars, and its buttons written
as L-vars, all through MobiFlight's WASM module. No FSUIPC.

BETA. The variable names are HubHop's community presets for the Fenix A320, written against
Fenix V2. Fenix V3 (21 October 2026) rebuilt the ECAM and the flight warning computer, and
nobody on this project has flown it: docs/fenix-a320.md has the checklist a V3 user works
through, and each finding is a one-word change here -- a variable's name in the tables, or a
button's convention.

Needs on the sim PC: MobiFlight Connector 11.2 or later, and MobiFlight's WASM module (the
Connector installs it).

Lights: each lamp is the Fenix's own indicator L-var (I_...). The two halves of MASTER WARN and
MASTER CAUT are separate L-vars; the lamp lights for either. The panels follow the ANN LT
switch for DIM and TEST themselves (SHARED, below), because the indicator L-vars are not known
to carry either.

Switches: a lights board shows each switch's own L-var (S_...), and its upper and lower halves
step that L-var one position, clamped at the ends.

Buttons: HubHop has two conventions for the Fenix's momentary buttons, and which one a button
uses is per button (BUTTON_STYLE):
    set      1 on press, 0 on release: the glareshield and ECAM buttons, as HubHop has them
    counter  the L-var counts presses, odd while held: press adds one, release adds one more if
             it is odd. HubHop's FCU buttons work this way, and its ECAM ENG preset was moved to
             it in July 2025, so V3 may have moved others.
"""

from .mfproj import LVAR

NAME = "Fenix A320"
FOLDER = "Fenix-A320"
SLUG = "FenixA320"
FSUIPC = False


def lvar(name):
    return "(L:%s)" % name


def either(a, b):
    """Lit when either half is."""
    return "(L:%s) (L:%s) max" % (a, b)


# (message id, label, L-var expression, None, 0, LVAR)

def warn(side):
    return [
        (0, "MASTER WARN", either("I_MIP_MASTER_WARNING_%s" % side, "I_MIP_MASTER_WARNING_%s_L" % side), None, 0, LVAR),
        (1, "MASTER CAUT", either("I_MIP_MASTER_CAUTION_%s" % side, "I_MIP_MASTER_CAUTION_%s_L" % side), None, 0, LVAR),
        (2, "AUTO LAND", lvar("I_MIP_AUTOLAND_%s" % side), None, 0, LVAR),
        (3, "SIDE STICK PRIORITY arrow", lvar("I_FC_SIDESTICK_PRIORITY_%s_ARROW" % side), None, 0, LVAR),
        (4, "SIDE STICK PRIORITY %s" % ("CAPT" if side == "CAPT" else "F/O"),
         lvar("I_FC_SIDESTICK_PRIORITY_%s" % side), None, 0, LVAR),
    ]


WARN_L = warn("CAPT")
WARN_R = warn("FO")

# The ECAM control panel's lights, by message id; and its keys, by the name the firmware
# sends, each to the L-var it presses.
ECP_LIGHTS = ["ENGINE", "BLEED", "CAB_PRESS", "ELEC", "HYD", "FUEL", "APU", "COND", "DOOR",
              "WHEEL", "FCTL", "STATUS", "CLR_LEFT", "CLR_RIGHT"]
ECP = [(i, name.replace("_", " "), lvar("I_ECAM_%s" % name), None, 0, LVAR) for i, name in enumerate(ECP_LIGHTS)]
ECP_KEYS = [
    ("TO CONFIG", "S_ECAM_TO"), ("EMER CANC", "S_ECAM_EMER_CANCEL"),
    ("ENG", "S_ECAM_ENGINE"), ("BLEED", "S_ECAM_BLEED"), ("PRESS", "S_ECAM_CAB_PRESS"),
    ("ELEC", "S_ECAM_ELEC"), ("HYD", "S_ECAM_HYD"), ("FUEL", "S_ECAM_FUEL"),
    ("APU", "S_ECAM_APU"), ("COND", "S_ECAM_COND"), ("DOOR", "S_ECAM_DOOR"),
    ("WHEEL", "S_ECAM_WHEEL"), ("FCTL", "S_ECAM_FCTL"), ("ALL", "S_ECAM_ALL"),
    ("CLR L", "S_ECAM_CLR_LEFT"), ("STS", "S_ECAM_STATUS"), ("RCL", "S_ECAM_RCL"),
    ("CLR R", "S_ECAM_CLR_RIGHT"),
]


def warn_keys(side, suffix):
    return [("MASTER WARN %s" % suffix, "S_MIP_MASTER_WARNING_%s" % side),
            ("MASTER CAUT %s" % suffix, "S_MIP_MASTER_CAUTION_%s" % side),
            ("AUTO LAND %s" % suffix, "S_MIP_AUTOLAND_%s" % side),
            ("CHRONO %s" % suffix, "S_MIP_CHRONO_%s" % side)]


# The switches, in toggle order: (L-var, its top position, the name the firmware sends
# before UP and DOWN).
EXT_SWITCHES = [
    ("S_OH_EXT_LT_STROBE", 2, "STROBE"),
    ("S_OH_EXT_LT_BEACON", 1, "BEACON"),
    ("S_OH_EXT_LT_WING", 1, "WING"),
    ("S_OH_EXT_LT_NAV_LOGO", 2, "NAV LOGO"),
    ("S_OH_EXT_LT_RWY_TURNOFF", 1, "RWY TURN OFF"),
    ("S_OH_EXT_LT_LANDING_L", 2, "LAND L"),
    ("S_OH_EXT_LT_LANDING_R", 2, "LAND R"),
    ("S_OH_EXT_LT_NOSE", 2, "NOSE"),
]
INT_SWITCHES = [
    ("S_OH_IN_LT_ICE", 1, "ICE IND"),
    ("S_OH_INT_LT_DOME", 2, "DOME"),
    ("S_OH_IN_LT_ANN_LT", 2, "ANN LT"),
]


def switch_rows(switches):
    return [(i, "%s switch" % button, lvar(var), None, 0, LVAR) for i, (var, _top, button) in enumerate(switches)]


def switch_buttons(switches):
    """A switch's upper half steps it up a position, its lower half down; never past the ends."""
    out = []
    for var, top, button in switches:
        out.append(("%s UP" % button, "(L:%s) 1 + %d min (>L:%s)" % (var, top, var), None, [], "step up"))
        out.append(("%s DOWN" % button, "(L:%s) 1 - 0 max (>L:%s)" % (var, var), None, [], "step down"))
    return out


# ---- Buttons -----------------------------------------------------------------------------
SET, COUNTER = "set", "counter"

# Which convention each button's L-var uses (see the top of this file). Everything starts as
# HubHop has it; a V3 finding moves a button to COUNTER here.
BUTTON_STYLE = {}


def button(name, var):
    style = BUTTON_STYLE.get(var, SET)
    if style == COUNTER:
        press = "(L:%s) ++ (>L:%s)" % (var, var)
        release = "(L:%s) s0 2 %% 0 != if{ l0 ++ (>L:%s) }" % (var, var)
    else:
        press, release = "1 (>L:%s)" % var, "0 (>L:%s)" % var
    return (name, press, release, [], "%s, %s" % (var, style))


def buttons(keys):
    return [button(name, var) for name, var in keys]


# key: (custom device type, device JSON, file title, outputs, event buttons, code buttons,
#       firmware file and zone table holding the buttons' names)
PANELS = {
    "a320_warn_l": ("ANNUN_A320_WARN_L", "annunciator_a320_warn_l.device.json", "Warning-Captain", WARN_L, [],
                    buttons(warn_keys("CAPT", "CAPT")), ("A320/WarnPanel/WarnPanel.cpp", "LEFT_ZONES")),
    "a320_warn_r": ("ANNUN_A320_WARN_R", "annunciator_a320_warn_r.device.json", "Warning-FO", WARN_R, [],
                    buttons(warn_keys("FO", "FO")), ("A320/WarnPanel/WarnPanel.cpp", "RIGHT_ZONES")),
    "a320_ecp": ("ANNUN_A320_ECP", "annunciator_a320_ecp.device.json", "ECAM-Control", ECP, [],
                 buttons(ECP_KEYS), ("A320/EcpPanel/EcpPanel.cpp", "ZONES")),
    "a320_ext_lt": ("ANNUN_A320_EXT_LT", "annunciator_a320_ext_lt.device.json", "Lights-Exterior",
                    switch_rows(EXT_SWITCHES), [], switch_buttons(EXT_SWITCHES),
                    ("A320/LightsPanel/LightsPanel.cpp", "EXT_ZONES")),
    "a320_int_lt": ("ANNUN_A320_INT_LT", "annunciator_a320_int_lt.device.json", "Lights-Interior",
                    switch_rows(INT_SWITCHES), [], switch_buttons(INT_SWITCHES),
                    ("A320/LightsPanel/LightsPanel.cpp", "INT_ZONES")),
}

# ---- Shared rows -------------------------------------------------------------------------
# The lamp boards follow the ANN LT switch: DIM (0) dims them, TEST (2) lights every lamp.
# Each row's code gives the 0 or 1 the message wants, so there is no transformation; the
# test values are what the Connector's tests send.
#
# Bus power is 107, "bus unpowered", for the reason pmdg_737_800.py gives, and LAST. A board
# goes dark only while DC 1, DC 2 and DC ESS are all off -- which bus feeds which light is not
# known for the Fenix, and a panel that went dark with power on would be the worse mistake.
# The switch boards have none of these: a switch stays where it is, lit or not, and their
# printed names are lit by the panel's integral lighting, not ANN LT.
ANN_LT = "S_OH_IN_LT_ANN_LT"
SHARED = [
    (102, "Night dimming (ANN LT at DIM)", "(L:%s) 0 ==" % ANN_LT, None, 0, LVAR, None, 1),
    (103, "Lamp test (ANN LT at TEST)", "(L:%s) 2 ==" % ANN_LT, None, 0, LVAR, None, 1),
    (107, "Bus unpowered (DC 1, DC 2 and DC ESS all off)",
     "(L:B_ELEC_BUS_POWER_DC_1) (L:B_ELEC_BUS_POWER_DC_2) max (L:B_ELEC_BUS_POWER_DC_ESS) max 0.5 <",
     None, 0, LVAR, None, 0),
]
SWITCH_BOARDS = {"a320_ext_lt", "a320_int_lt"}


def shared_rows(panel):
    return [] if panel in SWITCH_BOARDS else list(SHARED)


TEST_TEXT = {}
UNBOUND_ZONES = {}


def event_input(panel, button, event_name, n, hold, route):
    raise AssertionError("the Fenix profiles have no event buttons: every button is code")
