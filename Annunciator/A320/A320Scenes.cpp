#include "DemoSteps.h"

/* **********************************************************************************
    The demo's A320 scenes, one per panel, in the order they play: the captain's and the
    first officer's glareshield, the ECAM control panel, then the exterior and interior
    lights through a flight.

    Each is what the aircraft would show, as the 737's are (B737/B737Scenes.cpp): the same
    lights and switches, in the same order, for the same reasons -- only quicker. DemoSteps.h
    has the building blocks and what a payload means.
********************************************************************************** */

namespace
{

using Demo::Step;

/* ---- Glareshield: a caution, a warning, and the side sticks -------------------------
   The chrono started for the take-off; a caution, acknowledged; a warning, flashing until
   it is pressed out. Then the side sticks: the other pilot takes priority, and the red arrow
   points at them; this pilot takes it back, and their own name lights green. Last, the
   AUTO LAND light flashing on a go-around below 200 ft, until the autopilot is off. */
enum : int16_t { MASTER_WARN = 0, MASTER_CAUT, AUTO_LAND, PRIORITY_ARROW, PRIORITY_NAME };

#define GLARESHIELD(side)                                                         \
    TAP(1000, "CHRONO " side),                                                    \
    LIT(2500, MASTER_CAUT),                                                       \
    TAP(4500, "MASTER CAUT " side), DARK(4800, MASTER_CAUT),                      \
    FLASH(7000, MASTER_WARN),                                                     \
    TAP(9500, "MASTER WARN " side), DARK(9800, MASTER_WARN),                      \
    LIT(12000, PRIORITY_ARROW), DARK(15000, PRIORITY_ARROW),                      \
    LIT(16500, PRIORITY_NAME), DARK(19500, PRIORITY_NAME),                        \
    FLASH(21000, AUTO_LAND), DARK(24500, AUTO_LAND)

constexpr Step WARN_L[] = {GLARESHIELD("CAPT")};
constexpr Step WARN_R[] = {GLARESHIELD("FO")};
#undef GLARESHIELD

/* ---- ECAM control panel: the lower display's pages ---------------------------------
   A look through the system pages before start, a key at a time, each lighting while its
   page is up; then ALL held down, stepping through the rest. A caution comes up with both
   CLRs lit, and is cleared; STS shows the status page, and goes out when that is cleared
   too; RCL brings back what was cleared. */
enum : int16_t {
    ENG = 0, BLEED, PRESS, ELEC, HYD, FUEL, APU, COND, DOOR, WHEEL, FCTL, STS, CLR_L, CLR_R,
};
constexpr Step ECP[] = {
    TAP(1000, "DOOR"),  LIT(1300, DOOR),
    TAP(3000, "ELEC"),  DARK(3300, DOOR), LIT(3300, ELEC),
    TAP(5000, "HYD"),   DARK(5300, ELEC), LIT(5300, HYD),
    TAP(7000, "FUEL"),  DARK(7300, HYD),  LIT(7300, FUEL),
    TAP(9000, "FUEL"),  DARK(9300, FUEL),

    PRESS(10500, "ALL"),
    LIT(10800, ENG),
    DARK(11800, ENG),   LIT(11800, BLEED),
    DARK(12800, BLEED), LIT(12800, PRESS),
    DARK(13800, PRESS), LIT(13800, APU),
    DARK(14800, APU),   LIT(14800, COND),
    DARK(15800, COND),  LIT(15800, WHEEL),
    DARK(16800, WHEEL), LIT(16800, FCTL),
    RELEASE(17300),
    DARK(18500, FCTL),

    LIT(19500, CLR_L), LIT(19500, CLR_R), LIT(19500, BLEED),
    TAP(22000, "CLR L"), DARK(22300, CLR_L), DARK(22300, CLR_R), DARK(22300, BLEED), LIT(22300, STS),
    TAP(25000, "STS"),   DARK(25300, STS),
    TAP(27000, "RCL"),
};

/* ---- EXT LT: a flight's worth of exterior lights ------------------------------------
   BEACON and NAV for the push; the nose light to TAXI, the runway turn-off lights, the
   strobes to AUTO, and the landing lights out of the wings for taxi; then lined up, strobes
   ON, landing lights ON, nose light to T.O. After take-off the nose and turn-off lights go
   off, and at 10,000 ft the landing lights come back in; the wing lights go on to check
   for ice. STROBE, BEACON, WING, NAV & LOGO, RWY TURN OFF, LAND L, LAND R, NOSE. */
enum : int16_t { STROBE = 0, BEACON, WING, NAV_LOGO, RWY_TURN_OFF, LAND_L, LAND_R, NOSE };
constexpr Step EXT_LT[] = {
    SEND(0, STROBE, "0"), SEND(0, BEACON, "0"), SEND(0, WING, "0"), SEND(0, NAV_LOGO, "0"),
    SEND(0, RWY_TURN_OFF, "0"), SEND(0, LAND_L, "0"), SEND(0, LAND_R, "0"), SEND(0, NOSE, "0"),

    TAP(1500, "BEACON UP"),       SEND(1800, BEACON, "1"),
    TAP(3000, "NAV LOGO UP"),     SEND(3300, NAV_LOGO, "1"),
    TAP(5000, "NOSE UP"),         SEND(5300, NOSE, "1"),
    TAP(6500, "RWY TURN OFF UP"), SEND(6800, RWY_TURN_OFF, "1"),
    TAP(8000, "STROBE UP"),       SEND(8300, STROBE, "1"),
    TAP(9500, "LAND L UP"),       SEND(9800, LAND_L, "1"),
    TAP(10500, "LAND R UP"),      SEND(10800, LAND_R, "1"),

    TAP(12500, "STROBE UP"),      SEND(12800, STROBE, "2"),
    TAP(13500, "LAND L UP"),      SEND(13800, LAND_L, "2"),
    TAP(14300, "LAND R UP"),      SEND(14600, LAND_R, "2"),
    TAP(15500, "NOSE UP"),        SEND(15800, NOSE, "2"),

    TAP(18000, "NOSE DOWN"),      SEND(18300, NOSE, "1"),
    TAP(18800, "NOSE DOWN"),      SEND(19100, NOSE, "0"),
    TAP(19800, "RWY TURN OFF DOWN"), SEND(20100, RWY_TURN_OFF, "0"),

    TAP(21500, "LAND L DOWN"),    SEND(21800, LAND_L, "1"),
    TAP(22300, "LAND L DOWN"),    SEND(22600, LAND_L, "0"),
    TAP(23000, "LAND R DOWN"),    SEND(23300, LAND_R, "1"),
    TAP(23800, "LAND R DOWN"),    SEND(24100, LAND_R, "0"),
    TAP(25000, "WING UP"),        SEND(25300, WING, "1"),
};

/* ---- INT LT: the cockpit's own lights -----------------------------------------------
   The dome light up to DIM and BRT for the cockpit preparation; ANN LT to TEST, every
   annunciator in the cockpit lit, and back; the ice indicator light on and off; then a
   night cockpit, dome off and the annunciators DIM. ICE IND & STBY COMPASS, DOME, ANN LT. */
enum : int16_t { ICE_IND = 0, DOME, ANN_LT };
constexpr Step INT_LT[] = {
    SEND(0, ICE_IND, "0"), SEND(0, DOME, "0"), SEND(0, ANN_LT, "1"),

    TAP(1500, "DOME UP"),      SEND(1800, DOME, "1"),
    TAP(2800, "DOME UP"),      SEND(3100, DOME, "2"),
    TAP(5000, "ANN LT UP"),    SEND(5300, ANN_LT, "2"),
    TAP(8500, "ANN LT DOWN"),  SEND(8800, ANN_LT, "1"),
    TAP(10500, "ICE IND UP"),  SEND(10800, ICE_IND, "1"),
    TAP(12500, "ICE IND DOWN"), SEND(12800, ICE_IND, "0"),
    TAP(14000, "DOME DOWN"),   SEND(14300, DOME, "1"),
    TAP(15000, "DOME DOWN"),   SEND(15300, DOME, "0"),
    TAP(16500, "ANN LT DOWN"), SEND(16800, ANN_LT, "0"),
};

const Demo::Scene SCENES[] = {
    {CUSTOMDEVICE_TYPE_A320_WARN_L, WARN_L, countOf(WARN_L), 26000},
    {CUSTOMDEVICE_TYPE_A320_WARN_R, WARN_R, countOf(WARN_R), 26000},
    {CUSTOMDEVICE_TYPE_A320_ECP, ECP, countOf(ECP), 29000},
    {CUSTOMDEVICE_TYPE_A320_EXT_LT, EXT_LT, countOf(EXT_LT), 27500},
    {CUSTOMDEVICE_TYPE_A320_INT_LT, INT_LT, countOf(INT_LT), 19000},
};

static_assert(wellFormed(WARN_L, 26000) && wellFormed(WARN_R, 26000) && wellFormed(ECP, 29000) &&
                  wellFormed(EXT_LT, 27500) && wellFormed(INT_LT, 19000),
              "a demo scene's steps are out of order, past its length, or a payload is too long");

} // namespace

const Demo::SceneSet Demo::SCENES_A320 = {SCENES, countOf(SCENES)};
