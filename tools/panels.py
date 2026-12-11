"""Every panel the firmware can be, for the tools: the one list they all read.

The firmware keeps its own table (Annunciator/Panels.cpp) and the host preview a copy of it
(tools/preview/host/main.cpp); every Python tool reads this one. A new panel goes in here once,
and mfsim, the preview scripts and the profile generator all pick it up.

Panels are grouped by the aircraft whose cockpit they copy: an airframe, not a sim add-on.
Which add-on a profile is generated for is the profile generator's business
(tools/profiles/), so one A320 panel can serve the Fenix and, later, another A320.

    key       short name used on every command line and in file names
    aircraft  the folder the panel's firmware, previews and docs live under: b737, a320
    device    its device definition, Annunciator/Community/devices/<device>.device.json
    board     the board name `mfsim.py setup` gives and the default profiles bind by
    lamps     how many of its first message IDs are lamps (mfsim's demo resets them per step)
"""

from collections import namedtuple

Panel = namedtuple("Panel", "key aircraft device board lamps")

# The aircraft, in the order they are shown: folder name -> what they are called.
AIRCRAFT = {
    "b737": "Boeing 737-800",
    "a320": "Airbus A320",
}

# In the order the docs show them: the contact sheet runs left to right, top to bottom.
PANELS = [
    Panel("door", "b737", "annunciator_door", "Annun DOOR", 13),
    Panel("irs", "b737", "annunciator_irs", "Annun IRS", 11),
    Panel("elec", "b737", "annunciator_elec", "Annun ELEC", 3),
    Panel("mcs_l", "b737", "annunciator_mcs_l", "Annun MCS L", 8),
    Panel("mcs_r", "b737", "annunciator_mcs_r", "Annun MCS R", 8),
    Panel("mcs_both", "b737", "annunciator_mcs_both", "Annun MCS BOTH", 14),
    Panel("mcs_both_afds", "b737", "annunciator_mcs_both_afds", "Annun MCS AFDS", 17),
    Panel("mcs_l_afds", "b737", "annunciator_mcs_l_afds", "Annun MCS L AFDS", 11),
    Panel("air", "b737", "annunciator_air", "Annun AIR", 16),
    Panel("fctl", "b737", "annunciator_fctl", "Annun FCTL", 9),
    Panel("fctl_sw", "b737", "annunciator_fctl_sw", "Annun FCTL SW", 9),
    Panel("isdu", "b737", "annunciator_isdu", "Annun ISDU", 0),
    Panel("a320_warn_l", "a320", "annunciator_a320_warn_l", "A320 WARN L", 5),
    Panel("a320_warn_r", "a320", "annunciator_a320_warn_r", "A320 WARN R", 5),
    Panel("a320_ecp", "a320", "annunciator_a320_ecp", "A320 ECP", 14),
    Panel("a320_ext_lt", "a320", "annunciator_a320_ext_lt", "A320 EXT LT", 0),
    Panel("a320_int_lt", "a320", "annunciator_a320_int_lt", "A320 INT LT", 0),
]

# The order the board's DEMO plays them in (Annunciator/<aircraft>/<aircraft>Scenes.cpp).
DEMO_ORDER = ["door", "irs", "isdu", "elec", "fctl", "fctl_sw", "air",
              "mcs_l", "mcs_r", "mcs_both", "mcs_both_afds", "mcs_l_afds",
              "a320_warn_l", "a320_warn_r", "a320_ecp", "a320_ext_lt", "a320_int_lt"]

BY_KEY = {p.key: p for p in PANELS}
KEYS = [p.key for p in PANELS]


def of_aircraft(aircraft):
    """The keys of one aircraft's panels, in display order."""
    return [p.key for p in PANELS if p.aircraft == aircraft]


assert len(BY_KEY) == len(PANELS), "a panel key is listed twice"
assert set(DEMO_ORDER) <= set(BY_KEY), "DEMO_ORDER names a panel that is not listed"
assert {p.aircraft for p in PANELS} <= set(AIRCRAFT), "a panel's aircraft is not in AIRCRAFT"
