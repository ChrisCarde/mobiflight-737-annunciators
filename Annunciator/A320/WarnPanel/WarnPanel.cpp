#include "WarnPanel.h"
#include "Layout.h"

namespace WarnPanel
{

/* ---- Geometry -------------------------------------------------------------------
   From the glareshield diagrams and the FlyByWire cockpit's (docs/fenix-a320.md lists them):
   three square pushbuttons and the priority unit of the same size, CHRONO a smaller round
   button. On the aircraft AUTO LAND is far out from the rest; here the gaps are pinched so
   the buttons can be big enough to press, but AUTO LAND's stays the wider one, as it is
   the separate unit.

   The legends are FONT_SMALL, which is the share of the cap the real legend has -- the
   lettering on an Airbus pushbutton is small and the cap mostly black, unlike the 737's
   push-lights, whose whole face lights. The two placards are FONT_TINY.
---------------------------------------------------------------------------------- */
static constexpr int16_t PANEL_W = LY::PANEL_W, PANEL_H = LY::PANEL_H;

#if ANNUN_PANEL_RES == 480
static constexpr int16_t SQ = 92, GAP_OUT = 70, GAP_IN = 46, ROW_GAP = 22;
static constexpr int16_t CHRONO_D = 50;
#else
static constexpr int16_t SQ = 68, GAP_OUT = 52, GAP_IN = 34, ROW_GAP = 16;
static constexpr int16_t CHRONO_D = 38;
#endif

static constexpr int16_t BLOCK_W = (int16_t)(3 * SQ + GAP_OUT + GAP_IN);
static constexpr int16_t BLOCK_H = (int16_t)(2 * SQ + ROW_GAP);
static constexpr int16_t LEFT_X  = (int16_t)((PANEL_W - BLOCK_W) / 2);
static constexpr int16_t TOP_Y   = (int16_t)((PANEL_H - BLOCK_H) / 2);
static constexpr int16_t BOT_Y   = (int16_t)(TOP_Y + SQ + ROW_GAP);

// Columns, left to right. The captain's run outboard to inboard -- AUTO LAND, MASTER, the
// CHRONO column; the first officer's the other way round.
static constexpr int16_t COL_0 = LEFT_X;
static constexpr int16_t COL_1 = (int16_t)(LEFT_X + SQ + GAP_OUT);
static constexpr int16_t COL_2 = (int16_t)(COL_1 + SQ + GAP_IN);
static constexpr int16_t R_COL_0 = LEFT_X;                         // first officer's: CHRONO column
static constexpr int16_t R_COL_1 = (int16_t)(LEFT_X + SQ + GAP_IN); // MASTER
static constexpr int16_t R_COL_2 = (int16_t)(R_COL_1 + SQ + GAP_OUT); // AUTO LAND

// The priority unit's cap, inside its bezel: the arrow in the upper half, the name boxed
// in the lower.
static constexpr int16_t BZ      = (int16_t)(SQ / 18 > 2 ? SQ / 18 : 2); // as renderLampLines() draws AB_CAP
static constexpr int16_t CAP     = (int16_t)(SQ - 2 * BZ);
static constexpr int16_t ARROW_W = (int16_t)(CAP * 7 / 10), ARROW_H = (int16_t)(CAP * 2 / 5);
static constexpr int16_t NAME_W  = (int16_t)(LY::ink(FONT_SMALL, "CAPT") + 12);
static constexpr int16_t NAME_H  = (int16_t)(fontOf(FONT_SMALL).capHeight + 8);
static constexpr int16_t arrowX(int16_t col) { return (int16_t)(col + (SQ - ARROW_W) / 2); }
static constexpr int16_t ARROW_Y = (int16_t)(BOT_Y + BZ + CAP / 2 - ARROW_H - 1);
static constexpr int16_t nameX(int16_t col) { return (int16_t)(col + (SQ - NAME_W) / 2); }
static constexpr int16_t NAME_Y  = (int16_t)(BOT_Y + BZ + CAP / 2 + (CAP / 2 - NAME_H) / 2);

// CHRONO and its placard, centred together in the upper row of their column.
static constexpr int16_t TINY_CAP     = fontOf(FONT_TINY).capHeight;
static constexpr int16_t CHRONO_BLOCK = (int16_t)(TINY_CAP + 6 + CHRONO_D);
static constexpr int16_t CHRONO_LABEL_MID = (int16_t)(TOP_Y + (SQ - CHRONO_BLOCK) / 2 + TINY_CAP / 2);
static constexpr int16_t CHRONO_Y     = (int16_t)(TOP_Y + (SQ - CHRONO_BLOCK) / 2 + TINY_CAP + 6);
static constexpr int16_t chronoX(int16_t col) { return (int16_t)(col + (SQ - CHRONO_D) / 2); }
static constexpr int16_t PRIORITY_LABEL_MID = (int16_t)(BOT_Y - ROW_GAP / 2);

static_assert(LEFT_X >= 8 && TOP_Y >= 8, "the warning panel runs off the screen");
static_assert(LY::fits(FONT_SMALL, "MASTER", CAP, 4), "a cap is too narrow for MASTER");
static_assert(2 * fontOf(FONT_SMALL).capHeight + 4 <= CAP / 2, "MASTER WARN does not fit a cap");
static_assert(LY::fits(FONT_SMALL, "CAPT", NAME_W, 4) && NAME_H <= CAP / 2, "CAPT does not fit its box");
static_assert(SQ >= LY::MIN_TOUCH_PX && CHRONO_D + 8 >= LY::MIN_TOUCH_PX, "a button is too small to press");
static_assert(ROW_GAP >= TINY_CAP + 6, "no room for SIDE STICK PRIORITY between the rows");
// The placard is wider than the unit under it: it may not run off the screen on either side.
static_assert(COL_2 + SQ / 2 + LY::ink(FONT_TINY, "SIDE STICK PRIORITY") / 2 <= PANEL_W - 4 &&
                  R_COL_0 + SQ / 2 - LY::ink(FONT_TINY, "SIDE STICK PRIORITY") / 2 >= 4,
              "SIDE STICK PRIORITY runs off the screen");
static_assert(GAP_IN > 2 * LY::RING_INSET, "no room between the buttons");

#define PUSHBUTTON(l1, l2, x, y, colour) {l1, l2, nullptr, x, y, SQ, SQ, colour, KIND_AB_CAP, FONT_SMALL}

static const LampPanel::Lamp LEFT_LAMPS[LAMP_COUNT] = {
    PUSHBUTTON("MASTER", "WARN", COL_1, TOP_Y, LAMP_RED),
    PUSHBUTTON("MASTER", "CAUT", COL_1, BOT_Y, LAMP_AMBER),
    PUSHBUTTON("AUTO", "LAND", COL_0, BOT_Y, LAMP_RED),
    {"", "", nullptr, arrowX(COL_2), ARROW_Y, ARROW_W, ARROW_H, LAMP_RED, KIND_AB_ARROW_R, FONT_SMALL},
    {"CAPT", "", nullptr, nameX(COL_2), NAME_Y, NAME_W, NAME_H, LAMP_GREEN, KIND_AB_LEGEND, FONT_SMALL},
};
static const LampPanel::Lamp RIGHT_LAMPS[LAMP_COUNT] = {
    PUSHBUTTON("MASTER", "WARN", R_COL_1, TOP_Y, LAMP_RED),
    PUSHBUTTON("MASTER", "CAUT", R_COL_1, BOT_Y, LAMP_AMBER),
    PUSHBUTTON("AUTO", "LAND", R_COL_2, BOT_Y, LAMP_RED),
    {"", "", nullptr, arrowX(R_COL_0), ARROW_Y, ARROW_W, ARROW_H, LAMP_RED, KIND_AB_ARROW_L, FONT_SMALL},
    {"F/O", "", nullptr, nameX(R_COL_0), NAME_Y, NAME_W, NAME_H, LAMP_GREEN, KIND_AB_LEGEND, FONT_SMALL},
};
#undef PUSHBUTTON

/* The priority unit is one cap in a bezel with its two lights set in it, drawn as plates:
   the bezel, then the cap. CHRONO is a round plate: a dark cap in a bright ring. */
#define PRIORITY(col)                                                                         \
    {col, BOT_Y, SQ, SQ, Theme::AirbusBezel, Theme::AirbusBezel, 2},                          \
    {(int16_t)(col + BZ), (int16_t)(BOT_Y + BZ), CAP, CAP, Theme::AirbusCap, Theme::AirbusCap, 1}
#define CHRONO(col) {chronoX(col), CHRONO_Y, CHRONO_D, CHRONO_D, 0x202326, 0xC6CCD2, (uint8_t)(CHRONO_D / 2)}
static const LampPanel::Plate LEFT_PLATES[]  = {PRIORITY(COL_2), CHRONO(COL_2)};
static const LampPanel::Plate RIGHT_PLATES[] = {PRIORITY(R_COL_0), CHRONO(R_COL_0)};
#undef PRIORITY
#undef CHRONO

#define PLACARDS(col)                                                                                     \
    {"CHRONO", (int16_t)(col + SQ / 2), CHRONO_LABEL_MID, Theme::AirbusPrint, true, FONT_TINY, 0},        \
    {"SIDE STICK PRIORITY", (int16_t)(col + SQ / 2), PRIORITY_LABEL_MID, Theme::AirbusPrint, true, FONT_TINY, 0}
static const LampPanel::Label LEFT_LABELS[]  = {PLACARDS(COL_2)};
static const LampPanel::Label RIGHT_LABELS[] = {PLACARDS(R_COL_0)};
#undef PLACARDS

/* The buttons, by the pilot whose they are: tools/profiles/fenix_a320.py binds each to that
   side's Fenix switch. */
static const LampPanel::Zone LEFT_ZONES[] = {
    {COL_1, TOP_Y, SQ, SQ, "MASTER WARN CAPT"},
    {COL_1, BOT_Y, SQ, SQ, "MASTER CAUT CAPT"},
    {COL_0, BOT_Y, SQ, SQ, "AUTO LAND CAPT"},
    {chronoX(COL_2), CHRONO_Y, CHRONO_D, CHRONO_D, "CHRONO CAPT"},
};
static const LampPanel::Zone RIGHT_ZONES[] = {
    {R_COL_1, TOP_Y, SQ, SQ, "MASTER WARN FO"},
    {R_COL_1, BOT_Y, SQ, SQ, "MASTER CAUT FO"},
    {R_COL_2, BOT_Y, SQ, SQ, "AUTO LAND FO"},
    {chronoX(R_COL_0), CHRONO_Y, CHRONO_D, CHRONO_D, "CHRONO FO"},
};

/* Self test: a warning, a caution, AUTO LAND, this pilot taking priority, the other one
   taking it, all clear. Bit n is lamp n. */
static const uint32_t DEMO[] = {
    (1u << 0),
    (1u << 1),
    (1u << 2),
    (1u << 4),
    (1u << 3),
    0,
};

#define COUNT(a) (uint8_t)(sizeof(a) / sizeof((a)[0]))
#define DEF_OF(lamps, plates, labels, zones) \
    {nullptr, lamps, COUNT(lamps), plates, COUNT(plates), labels, COUNT(labels), zones, COUNT(zones), \
     DEMO, COUNT(DEMO), nullptr, 0, nullptr, Theme::AirbusFace}
static const LampPanel::Def LEFT  = DEF_OF(LEFT_LAMPS, LEFT_PLATES, LEFT_LABELS, LEFT_ZONES);
static const LampPanel::Def RIGHT = DEF_OF(RIGHT_LAMPS, RIGHT_PLATES, RIGHT_LABELS, RIGHT_ZONES);
#undef DEF_OF
#undef COUNT

void initLeft(uint8_t backlightPin) { LampPanel::init(LEFT, backlightPin); }
void initRight(uint8_t backlightPin) { LampPanel::init(RIGHT, backlightPin); }

} // namespace WarnPanel
