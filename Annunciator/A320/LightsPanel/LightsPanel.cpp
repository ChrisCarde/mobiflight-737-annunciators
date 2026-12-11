#include "LightsPanel.h"
#include "Layout.h"

namespace LightsPanel
{

using PanelGfx::HANDLE_BAT;
using PanelGfx::HANDLE_LAND;
using PanelGfx::HANDLE_PADDLE;

static constexpr int16_t PANEL_W = LY::PANEL_W, PANEL_H = LY::PANEL_H;
static constexpr int16_t TINY_CAP  = fontOf(FONT_TINY).capHeight;
static constexpr int16_t SMALL_CAP = fontOf(FONT_SMALL).capHeight;
static constexpr int16_t RULE      = 2; // a printed line on the panel

#define COUNT(a) (uint8_t)(sizeof(a) / sizeof((a)[0]))

/* A panel's title is printed in the panel's top line, which breaks round it:
   ------ EXT LT ------ . RULE_GAP is the break either side of the word. */
static constexpr int16_t RULE_GAP = 6;
#define TITLE_RULES(title, mid)                                                                      \
    {LY::MARGIN, (int16_t)((mid) - RULE / 2),                                                        \
     (int16_t)(PANEL_W / 2 - LY::ink(FONT_SMALL, title) / 2 - RULE_GAP - LY::MARGIN), RULE,          \
     Theme::AirbusPrint, Theme::AirbusPrint, 0},                                                     \
    {(int16_t)(PANEL_W / 2 + LY::ink(FONT_SMALL, title) / 2 + RULE_GAP), (int16_t)((mid) - RULE / 2), \
     (int16_t)(PANEL_W / 2 - LY::ink(FONT_SMALL, title) / 2 - RULE_GAP - LY::MARGIN), RULE,          \
     Theme::AirbusPrint, Theme::AirbusPrint, 0}

/* ==== EXT LT ======================================================================
   Two rows of four, as on the overhead. A switch's well sits at the left of its cell and
   the names it has beside it -- AUTO, 1, OFF, TAXI -- to its right, so a cell is as wide as
   a quarter of the screen allows: the well is then 42px across at 320, which is about 9mm,
   and each half of a cell is well over the 7mm a finger needs.

   The cells of a row share their bottoms, so the wells line up as they do on the panel.
   LAND L and R are shorter, to leave room above them for the LAND bracket that spans both.
---------------------------------------------------------------------------------- */
#if ANNUN_PANEL_RES == 480
static constexpr int16_t CW = 116, TITLE_MID = 11, ROW0_Y = 22, ROW_H = 142, ROW_GAP = 6;
#else
static constexpr int16_t CW = 78, TITLE_MID = 8, ROW0_Y = 16, ROW_H = 106, ROW_GAP = 4;
#endif
static constexpr int16_t EXT_X  = (int16_t)((PANEL_W - 4 * CW) / 2);
static constexpr int16_t ROW1_Y = (int16_t)(ROW0_Y + ROW_H + ROW_GAP);
static constexpr int16_t LAND_H = PanelGfx::abToggleMinH(CW, 1);
static constexpr int16_t LAND_Y = (int16_t)(ROW1_Y + ROW_H - LAND_H);
static constexpr int16_t cellX(int c) { return (int16_t)(EXT_X + c * CW); }
static constexpr int16_t wellX(int c) { return (int16_t)(cellX(c) + PanelGfx::abWellX(CW)); }

// The LAND bracket: a line from L's well to R's, broken for the word, with its ends turned
// down towards the switches.
static constexpr int16_t LAND_MID  = (int16_t)((ROW1_Y + LAND_Y) / 2);
static constexpr int16_t LAND_L    = (int16_t)(wellX(1) - PanelGfx::abWellR(CW));
static constexpr int16_t LAND_R    = (int16_t)(wellX(2) + PanelGfx::abWellR(CW));
static constexpr int16_t LAND_WORD = (int16_t)(LY::ink(FONT_TINY, "LAND") + 2 * RULE_GAP);
static constexpr int16_t LAND_C    = (int16_t)((LAND_L + LAND_R) / 2);
static constexpr int16_t TICK_H    = (int16_t)(LAND_Y - LAND_MID - 2);

static_assert(EXT_X >= 2, "EXT LT runs off the screen");
static_assert(ROW_H >= PanelGfx::abToggleMinH(CW, 1), "an EXT LT row is too short for its switches");
static_assert(LAND_Y - ROW1_Y >= TINY_CAP + 6 && TICK_H >= 3, "no room for the LAND bracket");
static_assert(ROW1_Y + ROW_H <= PANEL_H - 4, "EXT LT runs off the bottom of the screen");
static_assert(TITLE_MID + SMALL_CAP / 2 + 2 <= ROW0_Y, "the EXT LT title runs into the switches");
// The names beside a well must fit before the next cell; the centred ones may spill left.
static_assert(LY::fits(FONT_TINY, "AUTO", CW - PanelGfx::abBesideX(CW), 1) &&
                  LY::fits(FONT_TINY, "TAXI", CW - PanelGfx::abBesideX(CW), 1) &&
                  LY::fits(FONT_TINY, "OFF", CW - PanelGfx::abBesideX(CW), 1),
              "a name does not fit beside its switch");
static_assert(LY::ink(FONT_TINY, "RWY TURN OFF") + 4 <= CW, "RWY TURN OFF does not fit its cell");
static_assert(CW / 2 >= LY::MIN_TOUCH_PX && LAND_H / 2 >= LY::MIN_TOUCH_PX, "half a switch is too small to press");

static const LampPanel::Toggle EXT[EXT_TOGGLES] = {
    {cellX(0), ROW0_Y, CW, ROW_H, {"OFF", "AUTO", "ON"}, 3, HANDLE_PADDLE, "STROBE"},
    {cellX(1), ROW0_Y, CW, ROW_H, {"OFF", "ON", nullptr}, 2, HANDLE_PADDLE, "BEACON"},
    {cellX(2), ROW0_Y, CW, ROW_H, {"OFF", "ON", nullptr}, 2, HANDLE_BAT, "WING"},
    {cellX(3), ROW0_Y, CW, ROW_H, {"OFF", "1", "2"}, 3, HANDLE_PADDLE, "NAV & LOGO"},
    {cellX(0), ROW1_Y, CW, ROW_H, {"OFF", "ON", nullptr}, 2, HANDLE_BAT, "RWY TURN OFF"},
    {cellX(1), LAND_Y, CW, LAND_H, {"RETRACT", "OFF", "ON"}, 3, HANDLE_LAND, "L"},
    {cellX(2), LAND_Y, CW, LAND_H, {"RETRACT", "OFF", "ON"}, 3, HANDLE_LAND, "R"},
    {cellX(3), ROW1_Y, CW, ROW_H, {"OFF", "TAXI", "T.O"}, 3, HANDLE_BAT, "NOSE", true},
};

static const LampPanel::Plate EXT_PLATES[] = {
    TITLE_RULES("EXT LT", TITLE_MID),
    {LAND_L, (int16_t)(LAND_MID - RULE / 2), (int16_t)(LAND_C - LAND_WORD / 2 - LAND_L), RULE,
     Theme::AirbusPrint, Theme::AirbusPrint, 0},
    {(int16_t)(LAND_C + LAND_WORD / 2), (int16_t)(LAND_MID - RULE / 2), (int16_t)(LAND_R - LAND_C - LAND_WORD / 2), RULE,
     Theme::AirbusPrint, Theme::AirbusPrint, 0},
    {LAND_L, LAND_MID, RULE, TICK_H, Theme::AirbusPrint, Theme::AirbusPrint, 0},
    {(int16_t)(LAND_R - RULE), LAND_MID, RULE, TICK_H, Theme::AirbusPrint, Theme::AirbusPrint, 0},
};

static const LampPanel::Label EXT_LABELS[] = {
    {"EXT LT", (int16_t)(PANEL_W / 2), TITLE_MID, Theme::AirbusPrint, true, FONT_SMALL, 0},
    {"LAND", LAND_C, LAND_MID, Theme::AirbusPrint, true, FONT_TINY, 0},
};

/* Each switch's upper and lower halves, which step it up and down; the names are what
   tools/profiles/fenix_a320.py binds. LAND L and R's upper halves reach up over the
   bracket, so all eight are about the same height to press. */
#define HALVES(c, top, y, h, up, down)                                         \
    {cellX(c), top, CW, (int16_t)((y) + (h) / 2 - (top)), up},                 \
    {cellX(c), (int16_t)((y) + (h) / 2), CW, (int16_t)((h) - (h) / 2), down}
static const LampPanel::Zone EXT_ZONES[] = {
    HALVES(0, ROW0_Y, ROW0_Y, ROW_H, "STROBE UP", "STROBE DOWN"),
    HALVES(1, ROW0_Y, ROW0_Y, ROW_H, "BEACON UP", "BEACON DOWN"),
    HALVES(2, ROW0_Y, ROW0_Y, ROW_H, "WING UP", "WING DOWN"),
    HALVES(3, ROW0_Y, ROW0_Y, ROW_H, "NAV LOGO UP", "NAV LOGO DOWN"),
    HALVES(0, ROW1_Y, ROW1_Y, ROW_H, "RWY TURN OFF UP", "RWY TURN OFF DOWN"),
    HALVES(1, ROW1_Y, LAND_Y, LAND_H, "LAND L UP", "LAND L DOWN"),
    HALVES(2, ROW1_Y, LAND_Y, LAND_H, "LAND R UP", "LAND R DOWN"),
    HALVES(3, ROW1_Y, ROW1_Y, ROW_H, "NOSE UP", "NOSE DOWN"),
};

/* Self test: a flight's worth of exterior lights. Cold and dark; BEACON and NAV for the
   push; taxi, with the strobes on AUTO and the nose light on TAXI; take-off; and above
   10,000 ft, the landing lights retracted and the wing lights on to look for ice.
   STROBE, BEACON, WING, NAV & LOGO, RWY TURN OFF, LAND L, LAND R, NOSE. */
static const uint8_t EXT_DEMO_TOGGLES[] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 0, 1, 0, 0, 0, 0,
    1, 1, 0, 1, 1, 1, 1, 1,
    2, 1, 0, 1, 1, 2, 2, 2,
    2, 1, 1, 1, 0, 0, 0, 0,
};
static const uint32_t EXT_DEMO[] = {0, 0, 0, 0, 0}; // no lights
static_assert(sizeof(EXT_DEMO_TOGGLES) == COUNT(EXT_DEMO) * EXT_TOGGLES, "EXT_DEMO_TOGGLES needs a row per self-test state");

static const LampPanel::Def EXT_DEF = {
    nullptr,
    nullptr, 0,
    EXT_PLATES, COUNT(EXT_PLATES),
    EXT_LABELS, COUNT(EXT_LABELS),
    EXT_ZONES, COUNT(EXT_ZONES),
    EXT_DEMO, COUNT(EXT_DEMO),
    EXT, EXT_TOGGLES,
    EXT_DEMO_TOGGLES,
    Theme::AirbusFace,
};

/* ==== INT LT ======================================================================
   The three switches in a row under the title, each in a third of the screen. ICE IND &
   STBY COMPASS has a two-line title; the other two's sit on its lower line, as printed.
   The block is centred on the screen. Each switch's upper half reaches up to the title and
   its lower half a little below it, to be easier to hit.
---------------------------------------------------------------------------------- */
#if ANNUN_PANEL_RES == 480
static constexpr int16_t IW = 150, REACH = 26;
#else
static constexpr int16_t IW = 100, REACH = 20;
#endif
static constexpr int16_t INT_X     = (int16_t)((PANEL_W - 3 * IW) / 2);
static constexpr int16_t INT_H     = PanelGfx::abToggleMinH(IW, 2);
static constexpr int16_t INT_BLOCK = (int16_t)(SMALL_CAP + 2 * SMALL_CAP + INT_H);
static constexpr int16_t INT_TITLE = (int16_t)((PANEL_H - INT_BLOCK) / 2 + SMALL_CAP / 2);
static constexpr int16_t INT_Y     = (int16_t)(INT_TITLE + SMALL_CAP / 2 + 2 * SMALL_CAP);
static constexpr int16_t ZONE_TOP  = (int16_t)(INT_TITLE + SMALL_CAP / 2 + 2);
static constexpr int16_t intX(int c) { return (int16_t)(INT_X + c * IW); }

static_assert(INT_X >= 2 && INT_TITLE - SMALL_CAP / 2 >= 4, "INT LT runs off the screen");
static_assert(INT_Y + INT_H + REACH <= PANEL_H, "the INT LT switches' halves run off the screen");
static_assert(LY::ink(FONT_TINY, "STBY COMPASS") + 4 <= IW, "STBY COMPASS does not fit its cell");
static_assert(LY::fits(FONT_TINY, "TEST", IW - PanelGfx::abBesideX(IW), 1), "TEST does not fit beside ANN LT");

static const LampPanel::Toggle INT[INT_TOGGLES] = {
    {intX(0), INT_Y, IW, INT_H, {"OFF", "ON", nullptr}, 2, HANDLE_BAT, "ICE IND &\nSTBY COMPASS"},
    {intX(1), INT_Y, IW, INT_H, {"OFF", "DIM", "BRT"}, 3, HANDLE_PADDLE, "DOME", true},
    {intX(2), INT_Y, IW, INT_H, {"DIM", "BRT", "TEST"}, 3, HANDLE_BAT, "ANN LT", true},
};

static const LampPanel::Plate INT_PLATES[] = {TITLE_RULES("INT LT", INT_TITLE)};
static const LampPanel::Label INT_LABELS[] = {
    {"INT LT", (int16_t)(PANEL_W / 2), INT_TITLE, Theme::AirbusPrint, true, FONT_SMALL, 0},
};

static const LampPanel::Zone INT_ZONES[] = {
    {intX(0), ZONE_TOP, IW, (int16_t)(INT_Y + INT_H / 2 - ZONE_TOP), "ICE IND UP"},
    {intX(0), (int16_t)(INT_Y + INT_H / 2), IW, (int16_t)(INT_H - INT_H / 2 + REACH), "ICE IND DOWN"},
    {intX(1), ZONE_TOP, IW, (int16_t)(INT_Y + INT_H / 2 - ZONE_TOP), "DOME UP"},
    {intX(1), (int16_t)(INT_Y + INT_H / 2), IW, (int16_t)(INT_H - INT_H / 2 + REACH), "DOME DOWN"},
    {intX(2), ZONE_TOP, IW, (int16_t)(INT_Y + INT_H / 2 - ZONE_TOP), "ANN LT UP"},
    {intX(2), (int16_t)(INT_Y + INT_H / 2), IW, (int16_t)(INT_H - INT_H / 2 + REACH), "ANN LT DOWN"},
};

/* Self test: dark; the dome light up bright; the annunciator light test; a night cockpit,
   dome off and the annunciators dimmed, with the ice light on. */
static const uint8_t INT_DEMO_TOGGLES[] = {
    0, 0, 1,
    0, 2, 1,
    0, 2, 2,
    0, 1, 1,
    1, 0, 0,
};
static const uint32_t INT_DEMO[] = {0, 0, 0, 0, 0};
static_assert(sizeof(INT_DEMO_TOGGLES) == COUNT(INT_DEMO) * INT_TOGGLES, "INT_DEMO_TOGGLES needs a row per self-test state");

static const LampPanel::Def INT_DEF = {
    nullptr,
    nullptr, 0,
    INT_PLATES, COUNT(INT_PLATES),
    INT_LABELS, COUNT(INT_LABELS),
    INT_ZONES, COUNT(INT_ZONES),
    INT_DEMO, COUNT(INT_DEMO),
    INT, INT_TOGGLES,
    INT_DEMO_TOGGLES,
    Theme::AirbusFace,
};
#undef COUNT
#undef TITLE_RULES
#undef HALVES

void initExt(uint8_t backlightPin) { LampPanel::init(EXT_DEF, backlightPin); }
void initInt(uint8_t backlightPin) { LampPanel::init(INT_DEF, backlightPin); }

} // namespace LightsPanel
