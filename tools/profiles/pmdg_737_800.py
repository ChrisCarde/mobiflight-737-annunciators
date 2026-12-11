"""The PMDG 737-800's profiles: its lights from the PMDG SDK data broadcast, read as FSUIPC7
offsets, and its buttons as PMDG events.

Outputs read the PMDG SDK through FSUIPC7 offsets, because those are typed and documented;
two ISDU lights and the IRS ILS/GLS lamps have no SDK field and read the aircraft's L-vars
through MobiFlight's WASM module instead (the B107 does the same for most of its lights).
Touch inputs: the doors send PMDG SDK events through FSUIPC7 (they have no click spot);
master caution and the ISDU keys send the aircraft's click-spot codes through the WASM module
-- the route every B107 input already uses on this PC (--inputs fsuipc sends PMDG events
instead). The ISDU knobs run HubHop's own knob code.

Needs on the sim PC: MobiFlight Connector 11.2 or later; FSUIPC7 7.5.6 or later; MobiFlight's
WASM module (the Connector installs it); and in the -800's 737_Options.ini:
    [SDK]
    EnableDataBroadcast=1

Offsets are from FSUIPC's "Offset Mapping for PMDG 737.pdf" (ships inside the FSUIPC7
installer), event numbers from the PMDG SDK header (PMDG_NG3_SDK.h). check_offsets and
check_events (make_profiles.py --offsets-text, --sdk-header) cross-check every one against
those files.
"""

import re

from .mfproj import INT, STRING, LVAR

NAME = "PMDG 737-800"
FOLDER = "PMDG-737-800"
SLUG = "PMDG737-800"
FSUIPC = True

# (message id, label, PMDG SDK field or L-var expression, FSUIPC offset, size, offset type)
DOOR = [
    (0, "GRD PWR", "ELEC_annunGRD_POWER_AVAILABLE", 0x64AE, 1, INT),
    (1, "AIR STAIR", "DOOR_annunAIRSTAIR", 0x657A, 1, INT),
    (2, "EQUIP", "DOOR_annunEQUIP", 0x657E, 1, INT),
    (3, "FWD ENTRY", "DOOR_annunFWD_ENTRY", 0x6578, 1, INT),
    (4, "LEFT FWD OVERWING", "DOOR_annunLEFT_FWD_OVERWING", 0x657B, 1, INT),
    (5, "LEFT AFT OVERWING", "DOOR_annunLEFT_AFT_OVERWING", 0x657F, 1, INT),
    (6, "AFT ENTRY", "DOOR_annunAFT_ENTRY", 0x6582, 1, INT),
    (7, "FWD SERVICE", "DOOR_annunFWD_SERVICE", 0x6579, 1, INT),
    (8, "RIGHT FWD OVERWING", "DOOR_annunRIGHT_FWD_OVERWING", 0x657C, 1, INT),
    (9, "RIGHT AFT OVERWING", "DOOR_annunRIGHT_AFT_OVERWING", 0x6580, 1, INT),
    (10, "AFT SERVICE", "DOOR_annunAFT_SERVICE", 0x6583, 1, INT),
    (11, "FWD CARGO", "DOOR_annunFWD_CARGO", 0x657D, 1, INT),
    (12, "AFT CARGO", "DOOR_annunAFT_CARGO", 0x6581, 1, INT),
]

# The SDK and FSUIPC's table have no ILS/GLS field, but the aircraft has L-vars for the two
# lamps (HubHop; fitted with the MMR option). "0 >" makes 0/1 of them: IRS treats 2 as blink.
IRS = [
    (0, "GPS", "IRS_annunGPS", 0x6422, 1, INT),
    (1, "ILS", "(L:switch_2461_73X, number) 0 >", None, 0, LVAR),
    (2, "GLS", "(L:switch_2462_73X, number) 0 >", None, 0, LVAR),
    (3, "L IRU ALIGN", "IRS_annunALIGN[0]", 0x6423, 1, INT),
    (4, "L IRU ON DC", "IRS_annunON_DC[0]", 0x6425, 1, INT),
    (5, "L IRU FAULT", "IRS_annunFAULT[0]", 0x6427, 1, INT),
    (6, "L IRU DC FAIL", "IRS_annunDC_FAIL[0]", 0x6429, 1, INT),
    (7, "R IRU ALIGN", "IRS_annunALIGN[1]", 0x6424, 1, INT),
    (8, "R IRU ON DC", "IRS_annunON_DC[1]", 0x6426, 1, INT),
    (9, "R IRU FAULT", "IRS_annunFAULT[1]", 0x6428, 1, INT),
    (10, "R IRU DC FAIL", "IRS_annunDC_FAIL[1]", 0x642A, 1, INT),
]

ELEC = [
    (0, "BAT DISCHARGE", "ELEC_annunBAT_DISCHARGE", 0x64A0, 1, INT),
    (1, "TR UNIT", "ELEC_annunTR_UNIT", 0x64A1, 1, INT),
    (2, "ELEC", "ELEC_annunELEC", 0x64A2, 1, INT),
    (10, "Display top line", "ELEC_MeterDisplayTop", 0x64BC, 13, STRING),
    (11, "Display bottom line", "ELEC_MeterDisplayBottom", 0x64C9, 13, STRING),
    (12, "DC meter selector", "ELEC_DCMeterSelector", 0x64A3, 1, INT),
    (13, "AC meter selector", "ELEC_ACMeterSelector", 0x64A4, 1, INT),
]

# Air conditioning, bleed and pressurisation, in the firmware's order (AirPanel.h). Which
# ZONE TEMP index is which cabin is inferred (CONT, FWD, AFT); check it in the sim.
AIR = [
    (0, "ZONE TEMP CONT CAB", "AIR_annunZoneTemp[0]", 0x6530, 1, INT),
    (1, "ZONE TEMP FWD CAB", "AIR_annunZoneTemp[1]", 0x6531, 1, INT),
    (2, "ZONE TEMP AFT CAB", "AIR_annunZoneTemp[2]", 0x6532, 1, INT),
    (3, "DUAL BLEED", "AIR_annunDualBleed", 0x6533, 1, INT),
    (4, "RAM DOOR FULL OPEN L", "AIR_annunRamDoorL", 0x6534, 1, INT),
    (5, "RAM DOOR FULL OPEN R", "AIR_annunRamDoorR", 0x6535, 1, INT),
    (6, "L PACK", "AIR_annunPackTripOff[0]", 0x653E, 1, INT),
    (7, "L WING-BODY OVERHEAT", "AIR_annunWingBodyOverheat[0]", 0x6540, 1, INT),
    (8, "L BLEED TRIP OFF", "AIR_annunBleedTripOff[0]", 0x6542, 1, INT),
    (9, "R PACK", "AIR_annunPackTripOff[1]", 0x653F, 1, INT),
    (10, "R WING-BODY OVERHEAT", "AIR_annunWingBodyOverheat[1]", 0x6541, 1, INT),
    (11, "R BLEED TRIP OFF", "AIR_annunBleedTripOff[1]", 0x6543, 1, INT),
    (12, "AUTO FAIL", "AIR_annunAUTO_FAIL", 0x6544, 1, INT),
    (13, "OFF SCHED DESCENT", "AIR_annunOFFSCHED_DESCENT", 0x6545, 1, INT),
    (14, "ALTN", "AIR_annunALTN", 0x6546, 1, INT),
    (15, "MANUAL", "AIR_annunMANUAL", 0x6547, 1, INT),
]

# Flight controls, in the firmware's order (FctlPanel.h). [0] being system A is inferred.
FCTL = [
    (0, "FLT CONTROL A LOW PRESSURE", "FCTL_annunFC_LOW_PRESSURE[0]", 0x645E, 1, INT),
    (1, "FLT CONTROL B LOW PRESSURE", "FCTL_annunFC_LOW_PRESSURE[1]", 0x645F, 1, INT),
    (2, "STANDBY HYD LOW QUANTITY", "FCTL_annunLOW_QUANTITY", 0x6461, 1, INT),
    (3, "STANDBY HYD LOW PRESSURE", "FCTL_annunLOW_PRESSURE", 0x6462, 1, INT),
    (4, "STBY RUD ON", "FCTL_annunLOW_STBY_RUD_ON", 0x6463, 1, INT),
    (5, "FEEL DIFF PRESS", "FCTL_annunFEEL_DIFF_PRESS", 0x6464, 1, INT),
    (6, "SPEED TRIM FAIL", "FCTL_annunSPEED_TRIM_FAIL", 0x6465, 1, INT),
    (7, "MACH TRIM FAIL", "FCTL_annunMACH_TRIM_FAIL", 0x6466, 1, INT),
    (8, "AUTO SLAT FAIL", "FCTL_annunAUTO_SLAT_FAIL", 0x6467, 1, INT),
]  # YAW DAMPER (FCTL_annunYAW_DAMPER, 0x6460) is left out: the B107 has that lamp.

# The same panel with the FLT CONTROL A and B switches (FctlPanel.h): their positions, as PMDG
# reports them in FCTL_FltControl_Sw[2] -- 0 STBY RUD, 1 OFF, 2 ON -- which is exactly what
# the toggle on the panel takes. The Test value is ON, so Test Mode moves the lever.
FCTL_SW = FCTL + [
    (9, "FLT CONTROL A switch", "FCTL_FltControl_Sw[0]", 0x6457, 1, INT, None, 2),
    (10, "FLT CONTROL B switch", "FCTL_FltControl_Sw[1]", 0x6458, 1, INT, None, 2),
]

# IRS display unit. The ENT / CLR cue lights have no SDK field; the aircraft has them as
# L-vars next to the keyboard events' numbers (ENT +241, CLR +244).
ISDU = [
    (0, "Left display", "IRS_DisplayLeft", 0x642E, 7, STRING),
    (1, "Right display", "IRS_DisplayRight", 0x6435, 8, STRING),
    (2, "Dots", "IRS_DisplayShowsDots", 0x643D, 1, INT),
    (3, "DSPL SEL", "IRS_DisplaySelector", 0x6420, 1, INT),
    (4, "SYS DSPL", "IRS_SysDisplay_R", 0x6421, 1, INT),
    (5, "ENT cue lights", "(L:switch_242_73X, number) 0 >", None, 0, LVAR),
    (6, "CLR cue lights", "(L:switch_245_73X, number) 0 >", None, 0, LVAR),
]

# Glareshield master caution units, one per side. 0 FIRE WARN, 1 MASTER CAUTION, then the
# six-pack row by row, left column first.
MCS_L = [
    (0, "FIRE WARN", "WARN_annunFIRE_WARN[0]", 0x65A4, 1, INT),
    (1, "MASTER CAUTION", "WARN_annunMASTER_CAUTION[0]", 0x65A6, 1, INT),
    (2, "FLT CONT", "WARN_annunFLT_CONT", 0x65A8, 1, INT),
    (3, "ELEC", "WARN_annunELEC", 0x65AB, 1, INT),
    (4, "IRS", "WARN_annunIRS", 0x65A9, 1, INT),
    (5, "APU", "WARN_annunAPU", 0x65AC, 1, INT),
    (6, "FUEL", "WARN_annunFUEL", 0x65AA, 1, INT),
    (7, "OVHT/DET", "WARN_annunOVHT_DET", 0x65AD, 1, INT),
]
MCS_R = [
    (0, "FIRE WARN", "WARN_annunFIRE_WARN[1]", 0x65A5, 1, INT),
    (1, "MASTER CAUTION", "WARN_annunMASTER_CAUTION[1]", 0x65A7, 1, INT),
    (2, "ANTI-ICE", "WARN_annunANTI_ICE", 0x65AE, 1, INT),
    (3, "ENG", "WARN_annunENG", 0x65B1, 1, INT),
    (4, "HYD", "WARN_annunHYD", 0x65AF, 1, INT),
    (5, "OVERHEAD", "WARN_annunOVERHEAD", 0x65B2, 1, INT),
    (6, "DOORS", "WARN_annunDOORS", 0x65B0, 1, INT),
    (7, "AIR COND", "WARN_annunAIR_COND", 0x65B3, 1, INT),
]

# Both six-packs on one screen: one FIRE WARN and MASTER CAUTION (the sides light together;
# the captain's are bound), then the captain's six-pack and the first officer's.
MCS_BOTH = MCS_L + [(mid + 6, label, field, off, size, otype) for mid, label, field, off, size, otype in MCS_R[2:]]

# The autoflight P/RST lights, added by ANNUN_MCS_BOTH_AFDS on top of the fourteen above.
#
# Each of A/P and A/T has two annunciators in the PMDG's data, a red one and an amber one,
# and the panel shows the difference: "1" lights the lamp red, "3" amber (see LampState in
# Annunciator/Panel.h). They sit next to each other in the offset map -- MAIN_annunAP[2] at
# 0x65F1 is followed by MAIN_annunAP_Amber[2] at 0x65F3 -- so one four-byte read covers both
# and the transformation picks the colour. Byte 0 of each pair is the captain's side, which
# is the one this panel shows.
#
#   value = red[capt] + red[fo]*256 + amber[capt]*65536 + amber[fo]*16777216
#
# Red wins when both are set, which is what the aircraft does: the warning outranks the
# caution. FMC has no red, so it is a plain byte.
AFDS = [
    (14, "A/P P/RST (red, amber)", "MAIN_annunAP[0] + MAIN_annunAP_Amber[0]", 0x65F1, 4, INT,
     "if($%256>0,1,if(floor($/65536)%256>0,3,0))", 1),
    (15, "A/T P/RST (red, amber)", "MAIN_annunAT[0] + MAIN_annunAT_Amber[0]", 0x65F5, 4, INT,
     "if($%256>0,1,if(floor($/65536)%256>0,3,0))", 1),
    (16, "FMC P/RST (amber)", "MAIN_annunFMC[0]", 0x65F9, 1, INT, None, 1),
]

# Shared by every panel: (id, label, field, offset, size, type, transformation, test value).
# MAIN_LightsSelector is the TEST / BRT / DIM switch (0 / 1 / 2). A panel is dark while the bus
# that feeds its lights is unpowered (BUS_ROWS, PANEL_BUS): the DC BATT BUS for the glareshield
# master caution panels and the Electrical panel, the DC STANDBY BUS for the rest -- as checked
# in the virtual cockpit. Not DC BUS 1/2, which need AC through the TRs.
#
# ELEC_BusPowered[16] starts at 0x64D6 (PMDG_NG3_SDK.h, laid out from 0x6420, matches every
# other offset here): [0] DC HOT BATT, [1] DC SW HOT BATT, [2] DC BATT BUS 0x64D8,
# [3] DC STANDBY BUS 0x64D9, [4] DC BUS 1, [5] DC BUS 2.
#
# Bus power is 107, "bus unpowered", not 105: Test Mode sends each output its test value as
# it is, whatever the binding says, and the end of every test sends "0" -- which must not
# darken the panel. It goes LAST: at Run the firmware keeps the panel dark until it arrives,
# so the panel lights once, already showing every lamp.
#
# Test values are what the Connector's tests show: Test Mode sends them as they are, the
# config dialog's Test runs them through the transformation (2 -> dimmed; -1 -> lamp test,
# the expression treating <= 0 as TEST; 0 -> "unpowered" = dark, which is what 107 means).
# A row's own Test button always sends "1": on the bus row that is "unpowered", dark.
SHARED = [
    (102, "Night dimming (lights switch DIM)", "MAIN_LightsSelector", 0x6601, 1, INT, "if($=2,1,0)", 2),
    (103, "Lamp test (lights switch TEST)", "MAIN_LightsSelector", 0x6601, 1, INT, "if($<=0,1,0)", -1),
]

# The bus-power row (107), one per bus, and which bus each panel follows.
BUS_ROWS = {
    "batt": (107, "Bus unpowered (DC BATT BUS off)", "ELEC_BusPowered[2]", 0x64D6 + 2, 1, INT,
             "if($=0,1,0)", 0),
    "standby": (107, "Bus unpowered (DC STANDBY BUS off)", "ELEC_BusPowered[3]", 0x64D6 + 3, 1, INT,
                "if($=0,1,0)", 0),
}
PANEL_BUS = {
    "door": "standby", "irs": "standby", "isdu": "standby", "air": "standby",
    "fctl": "standby", "fctl_sw": "standby",
    "elec": "batt", "mcs_l": "batt", "mcs_r": "batt", "mcs_both": "batt",
    "mcs_both_afds": "batt", "mcs_l_afds": "batt",
}


def shared_rows(panel):
    """The rows every panel has, then its bus-power row. That goes LAST (see above)."""
    return list(SHARED) + [BUS_ROWS[PANEL_BUS[panel]]]


# What the Connector's tests show on the text displays.
TEST_TEXT = {
    ("elec", 10): "  28  49 115", ("elec", 11): "  28  49 115",
    ("isdu", 0): "N47324", ("isdu", 1): "W122123",  # the FCOM's PPOS example
}

# ---- Touch buttons -----------------------------------------------------------------------
# Each is (the name the firmware sends, the PMDG SDK event it stands for, that event's number
# above THIRD_PARTY_EVENT_ID_MIN, HOLD if the aircraft needs the release too). The names must
# match the firmware's zone tables; make_profiles.py checks both ways.
#
# How a press reaches the aircraft depends on the route (--inputs):
#   wasm    the event's click spot: ROTOR_BRAKE <number><action> through MobiFlight's WASM
#           module, action 01 a left click and 04 its release -- HubHop's codes, and the
#           route every B107 input uses on this PC. The default.
#   fsuipc  the PMDG SDK event through FSUIPC7 (the Connector's "FSUIPC - PMDG - Event ID"),
#           parameter MOUSE_FLAG_LEFTSINGLE, and MOUSE_FLAG_LEFTRELEASE for a release.
# The doors always go the FSUIPC way: they are keyboard-shortcut events with no click spot.
THIRD_PARTY_EVENT_ID_MIN = 0x00011000  # 69632
MOUSE_FLAG_LEFTSINGLE = 0x20000000
MOUSE_FLAG_LEFTRELEASE = 0x00020000
CLICK, CLICK_RELEASE = 1, 4
TAP, HOLD = False, True

# Door numbers are from the MSFS SDK (PMDG_NG3_SDK.h), which added CARGO_MAIN at 14015 --
# MobiFlight's own PMDG 737 event list is the older NGX one, whose EQUIPMENT_HATCH and
# AIRSTAIR are one lower. Both overwing exits on a side are one event: either lamp toggles
# that side's exits.
DOOR_TOUCH = [
    ("AIR STAIR", "EVT_DOOR_AIRSTAIR", 14017, TAP),
    ("EQUIP", "EVT_DOOR_EQUIPMENT_HATCH", 14016, TAP),
    ("FWD ENTRY", "EVT_DOOR_FWD_L", 14005, TAP),
    ("LEFT FWD OVERWING", "EVT_DOOR_OVERWING_EXIT_L", 14009, TAP),
    ("LEFT AFT OVERWING", "EVT_DOOR_OVERWING_EXIT_L", 14009, TAP),
    ("AFT ENTRY", "EVT_DOOR_AFT_L", 14007, TAP),
    ("FWD SERVICE", "EVT_DOOR_FWD_R", 14006, TAP),
    ("RIGHT FWD OVERWING", "EVT_DOOR_OVERWING_EXIT_R", 14010, TAP),
    ("RIGHT AFT OVERWING", "EVT_DOOR_OVERWING_EXIT_R", 14010, TAP),
    ("AFT SERVICE", "EVT_DOOR_AFT_R", 14008, TAP),
    ("FWD CARGO", "EVT_DOOR_CARGO_FWD", 14013, TAP),
    ("AFT CARGO", "EVT_DOOR_CARGO_AFT", 14014, TAP),
]
# The six-pack recalls only while held, like the real one: press and release both go out.
MCS_L_TOUCH = [
    ("FIRE WARN L", "EVT_FIRE_WARN_LIGHT_LEFT", 347, TAP),
    ("MASTER CAUTION L", "EVT_MASTER_CAUTION_LIGHT_LEFT", 348, TAP),
    ("RECALL L", "EVT_SYSTEM_ANNUNCIATOR_PANEL_LEFT", 349, HOLD),
]
MCS_R_TOUCH = [
    ("FIRE WARN R", "EVT_FIRE_WARN_LIGHT_RIGHT", 439, TAP),
    ("MASTER CAUTION R", "EVT_MASTER_CAUTION_LIGHT_RIGHT", 438, TAP),
    ("RECALL R", "EVT_SYSTEM_ANNUNCIATOR_PANEL_RIGHT", 437, HOLD),
]
# The autoflight P/RST lights reset when pressed, like the real pushbuttons: the captain's,
# whose lights these panels show (MAIN_annunAP/AT/FMC[0]). Event numbers from PMDG_NG3_SDK.h.
AFDS_TOUCH = [
    ("AFDS AP", "EVT_DSP_CPT_AP_RESET_SWITCH", 339, TAP),
    ("AFDS AT", "EVT_DSP_CPT_AT_RESET_SWITCH", 340, TAP),
    ("AFDS FMC", "EVT_DSP_CPT_FMC_RESET_SWITCH", 341, TAP),
]
MCS_BOTH_TOUCH = [
    ("FIRE WARN", "EVT_FIRE_WARN_LIGHT_LEFT", 347, TAP),
    ("MASTER CAUTION", "EVT_MASTER_CAUTION_LIGHT_LEFT", 348, TAP),
    ("RECALL L", "EVT_SYSTEM_ANNUNCIATOR_PANEL_LEFT", 349, HOLD),
    ("RECALL R", "EVT_SYSTEM_ANNUNCIATOR_PANEL_RIGHT", 437, HOLD),
]
ISDU_KEYS = [("ISDU %d" % d, "EVT_ISDU_KBD_%d" % d, 231 + d, TAP) for d in range(1, 10)] + [
    ("ISDU 0", "EVT_ISDU_KBD_0", 243, TAP),
    ("ISDU ENT", "EVT_ISDU_KBD_ENT", 241, TAP),
    ("ISDU CLR", "EVT_ISDU_KBD_CLR", 244, TAP),
]

# The ISDU knobs: (name, code on press, code on release or None, SDK events the code uses).
# HubHop's "PMDG B737 Irs Display Selector ..." presets, the pattern the B107 uses for its IRS
# mode selectors: read L:switch_229_73X (0, 10 .. 40) once, then step the knob that many
# detents with its click spot (229 07 up, 229 08 down). It does not re-read the knob, so a
# second tap before the aircraft has applied the first can overshoot; tap again to correct.
# The PMDG also takes the target position as the parameter of 69861 -- a later option once
# checked in the sim. TEST is spring-loaded on the real unit, so releasing it steps back to
# TK/GS if the knob is still at TEST. SYS DSPL flips (231 01) only if it is not there already.
def _dspl_sel(position):
    return ("%d (L:switch_229_73X,number) - 10 div s0 :1 "
            "l0 0 > if{ 22907 (>K:ROTOR_BRAKE) l0 -- s0 g1 } "
            "l0 0 < if{ 22908 (>K:ROTOR_BRAKE) l0 ++ s0 g1 }" % (position * 10))

_SEL = [("EVT_ISDU_DSPL_SEL", 229)]
_SYS = [("EVT_ISDU_SYS_DSPL", 231)]
ISDU_KNOBS = [
    ("ISDU DSPL TEST", _dspl_sel(0), "(L:switch_229_73X,number) 0 == if{ 22907 (>K:ROTOR_BRAKE) }", _SEL),
    ("ISDU DSPL TK GS", _dspl_sel(1), None, _SEL),
    ("ISDU DSPL PPOS", _dspl_sel(2), None, _SEL),
    ("ISDU DSPL WIND", _dspl_sel(3), None, _SEL),
    ("ISDU DSPL HDG STS", _dspl_sel(4), None, _SEL),
    ("ISDU SYS DSPL L", "(L:switch_231_73X, number) 0 > if{ 23101 (>K:ROTOR_BRAKE) }", None, _SYS),
    ("ISDU SYS DSPL R", "(L:switch_231_73X, number) 0 == if{ 23101 (>K:ROTOR_BRAKE) }", None, _SYS),
]

# FLT CONTROL A and B are guarded switches, so one touch is three clicks in one calculator
# string: the guard (EVT_OH_FCTL_x_GUARD, +79 / +81), the switch (EVT_OH_FCTL_x_SWITCH, +78 /
# +80) and the guard again -- the order the PMDG SDK's own guarded switches are driven in, and
# it leaves the guard as it found it. The click's action code is 01 left / 02 right (FSUIPC's
# list of ROTOR_BRAKE codes). The direction assumed is the usual one for the PMDG 737's
# selectors: a left click steps the value up, toward ON (2), a right click down toward STBY RUD
# (0). A live sweep of the 737's selectors (the msfs-blind-assist project's PMDG notes) found
# only knobs stepping the other way, and this switch is not among them -- but nobody has
# reported trying it, and neither has this project: if a half moves the lever the wrong way in
# the sim, swap CLICK and RIGHT_CLICK below. The same goes for the guard: it is clicked
# blind, because the SDK has no field for its state.
RIGHT_CLICK = 2


def _guarded_click(guard, switch, action):
    g = "%d%02d (>K:ROTOR_BRAKE)" % (guard, CLICK)
    return "%s %d%02d (>K:ROTOR_BRAKE) %s" % (g, switch, action, g)


def _fctl_switch(side, guard, switch):
    events = [("EVT_OH_FCTL_%s_GUARD" % side, guard), ("EVT_OH_FCTL_%s_SWITCH" % side, switch)]
    return [
        ("FLT CONTROL %s UP" % side, _guarded_click(guard, switch, CLICK), None, events, "guard + switch click"),
        ("FLT CONTROL %s DOWN" % side, _guarded_click(guard, switch, RIGHT_CLICK), None, events, "guard + switch click"),
    ]


FCTL_SW_TOUCH = _fctl_switch("A", 79, 78) + _fctl_switch("B", 81, 80)


# key: (custom device type, device JSON, file title, outputs, event buttons, code buttons,
#       firmware file and zone table holding the buttons' names)
PANELS = {
    "door": ("ANNUN_DOOR", "annunciator_door.device.json", "Doors", DOOR, DOOR_TOUCH, [],
             ("B737/DoorPanel/DoorPanel.cpp", "ZONES")),
    "irs": ("ANNUN_IRS", "annunciator_irs.device.json", "IRS", IRS, [], [], None),
    "elec": ("ANNUN_ELEC", "annunciator_elec.device.json", "Electrical", ELEC, [], [], None),
    "air": ("ANNUN_AIR", "annunciator_air.device.json", "AirCond-Bleed-Press", AIR, [], [], None),
    "fctl": ("ANNUN_FCTL", "annunciator_fctl.device.json", "FlightControls", FCTL, [], [], None),
    "fctl_sw": ("ANNUN_FCTL_SW", "annunciator_fctl_sw.device.json", "FlightControls-Switches", FCTL_SW,
                [], FCTL_SW_TOUCH, ("B737/FctlPanel/FctlPanel.cpp", "SW_ZONES")),
    "isdu": ("ANNUN_ISDU", "annunciator_isdu.device.json", "IRS-DisplayUnit", ISDU, ISDU_KEYS, ISDU_KNOBS,
             ("B737/IsduPanel/IsduPanel.cpp", "ZONE_NAME")),
    "mcs_l": ("ANNUN_MCS_L", "annunciator_mcs_l.device.json", "MasterCaution-Captain", MCS_L, MCS_L_TOUCH, [],
              ("B737/McsPanel/McsPanel.cpp", "LEFT_ZONES")),
    "mcs_r": ("ANNUN_MCS_R", "annunciator_mcs_r.device.json", "MasterCaution-FO", MCS_R, MCS_R_TOUCH, [],
              ("B737/McsPanel/McsPanel.cpp", "RIGHT_ZONES")),
    "mcs_both": ("ANNUN_MCS_BOTH", "annunciator_mcs_both.device.json", "MasterCaution-Both", MCS_BOTH,
                 MCS_BOTH_TOUCH, [], ("B737/McsPanel/McsPanel.cpp", "BOTH_ZONES")),
    "mcs_both_afds": ("ANNUN_MCS_BOTH_AFDS", "annunciator_mcs_both_afds.device.json",
                      "MasterCaution-Both-AFDS", MCS_BOTH + AFDS, MCS_BOTH_TOUCH + AFDS_TOUCH, [],
                      ("B737/McsPanel/McsPanel.cpp", "BOTH_AFDS_ZONES")),
    # The captain's side with the same AFDS rows, numbered straight after its eight lamps.
    "mcs_l_afds": ("ANNUN_MCS_L_AFDS", "annunciator_mcs_l_afds.device.json",
                   "MasterCaution-Captain-AFDS", MCS_L + [(row[0] - 6,) + tuple(row[1:]) for row in AFDS],
                   MCS_L_TOUCH + AFDS_TOUCH, [], ("B737/McsPanel/McsPanel.cpp", "LEFT_AFDS_ZONES")),
}

assert set(PANEL_BUS) == set(PANELS), "every panel needs a bus in PANEL_BUS"

# Zones the firmware sends but nothing is bound to yet, as {panel: [zone, ...]}, with the
# reason in a comment. None at present. A zone belongs here only when its event number cannot
# be checked: a made-up number is worse than none -- it would look bound and do nothing. Run
# make_profiles.py with --sdk-header to have every event checked against the PMDG SDK.
UNBOUND_ZONES = {}


# The doors always go the FSUIPC way: they are keyboard-shortcut events with no click spot.
ROUTE = {"door": "fsuipc"}


def event_action(event_name, n, route, release=False):
    """An action sending one PMDG event, by route. Returns (action, label for the name)."""
    if route == "wasm":
        code = "%d%02d (>K:ROTOR_BRAKE)" % (n, CLICK_RELEASE if release else CLICK)
        return {"Type": "MSFS2020CustomInputAction", "Command": code}, code
    param = MOUSE_FLAG_LEFTRELEASE if release else MOUSE_FLAG_LEFTSINGLE
    return ({"Type": "PmdgEventIdInputAction", "AircraftType": "B737",
             "EventId": THIRD_PARTY_EVENT_ID_MIN + n, "Param": str(param)},
            "%s %d" % (event_name, THIRD_PARTY_EVENT_ID_MIN + n))


def event_input(panel, button, event_name, n, hold, route):
    """A touch button bound to a PMDG event: (press, release or None, label)."""
    route = ROUTE.get(panel, route)
    press, label = event_action(event_name, n, route)
    release = event_action(event_name, n, route, release=True)[0] if hold else None
    return press, release, label + (" + release" if hold else "")


# ---- Checks ------------------------------------------------------------------------------
def check_offsets(pdf_text):
    """Every binding must match FSUIPC's own table: field name, offset, and for an array the
    index in range and the element size taken into account."""
    rows = {}
    for line in pdf_text.splitlines():
        # "6423 2 BYTE x 2 IRS_annunALIGN[2] ...": offset, total size, type, name[count].
        # (FSUIPC's table prints one name, FCTL_annunLOW_STBY_RUD_ON, with a stray ';'.)
        m = re.match(r"\s*([0-9A-F]{4})\s+(\d+)\s+(\w+).*?\b([A-Z]+_\w+?)(?:\[(\d+)\])?;?\s", line + " ")
        if m:
            count = int(m.group(5)) if m.group(5) else None
            rows[m.group(4)] = (int(m.group(1), 16), int(m.group(2)), count, m.group(3).upper())
    problems = []
    for panel, spec in PANELS.items():
        for row in list(spec[3]) + shared_rows(panel):
            mid, label, field, off, size, otype = row[:6]
            if off is None:
                continue  # an L-var, not in FSUIPC's table
            # One read may cover several fields, written "A[0] + B[0]" (the AFDS rows skip
            # the [1] in between): the first starts the read, and each lies inside it.
            for n, part in enumerate(field.split(" + ")):
                problem = None
                base, _, idx = part.partition("[")
                index = int(idx.rstrip("]")) if idx else 0
                if base not in rows:
                    problems.append("%s: %s not found in the FSUIPC table" % (panel, base))
                    break
                start, total, count, ftype = rows[base]
                if idx and count is None:
                    problem = "%s is indexed but not an array in the FSUIPC table" % part
                elif count is not None and index >= count:
                    problem = "%s is past the end of %s[%d]" % (part, base, count)
                elif otype == INT and ftype not in ("BYTE", "WORD", "DWORD"):
                    problem = "%s is %s in the FSUIPC table, profile reads an integer" % (part, ftype)
                if problem:
                    problems.append("%s: %s" % (panel, problem))
                    break
                elem = total // count if count else total
                want = start + index * elem
                if n == 0 and want != off:
                    problems.append("%s: %s is 0x%04X in the FSUIPC table, profile says 0x%04X"
                                    % (panel, part, want, off))
                elif not off <= want <= want + elem <= off + size:
                    problems.append("%s: %s (0x%04X, %d bytes) is outside the profile's read of "
                                    "%d bytes at 0x%04X" % (panel, part, want, elem, size, off))
                elif n == 0 and " + " not in field and otype == INT and size != elem:
                    problems.append("%s: %s is %d bytes in the FSUIPC table, profile reads %d"
                                    % (panel, part, elem, size))
    return problems


def check_events(header_text):
    """Every event number -- a PMDG event, a click spot, or one a knob's code uses -- must
    match the PMDG SDK header's definition."""
    defs = {m.group(1): int(m.group(2)) for m in
            re.finditer(r"#define\s+(EVT_\w+)\s+\(THIRD_PARTY_EVENT_ID_MIN\s*\+\s*(\d+)\)", header_text)}
    problems = []
    for panel, spec in PANELS.items():
        pairs = [(e, n) for _, e, n, _ in spec[4]] + [pair for c in spec[5] for pair in c[3]]
        for event_name, n in pairs:
            if event_name not in defs:
                problems.append("%s: %s is not in the SDK header" % (panel, event_name))
            elif defs[event_name] != n:
                problems.append("%s: %s is +%d in the SDK header, profile says +%d"
                                % (panel, event_name, defs[event_name], n))
        for button, press, release, events, *_ in spec[5]:
            for code in filter(None, (press, release)):
                spots = re.findall(r"(\d+)\s*\(>K:ROTOR_BRAKE\b", code)
                if len(spots) != code.count("ROTOR_BRAKE"):
                    problems.append("%s: %s has a click spot this check cannot read" % (panel, button))
                for spot in spots:
                    if int(spot) // 100 not in [n for _, n in events]:
                        problems.append("%s: %s uses click spot %s, not one of its events"
                                        % (panel, button, spot))
    return problems

