#include "EcpPanel.h"
#include "Layout.h"

namespace EcpPanel
{

/* ---- Geometry -------------------------------------------------------------------
   The real panel's grid, from the pictures docs/fenix-a320.md lists: six columns of keys a
   little taller than wide here, so four rows fill the screen's height. Every key is one
   sprite size, which leaves the engine three spare.

   A page key has a light bar above its legend, which lights white while its page is shown;
   CLR and STS have three thinner bars. The legends are printed and always readable, in
   FONT_SMALL: CONFIG, the widest at 41px, leaves 5 to spare on a 46px key.
---------------------------------------------------------------------------------- */
static constexpr int16_t PANEL_W = LY::PANEL_W, PANEL_H = LY::PANEL_H;

#if ANNUN_PANEL_RES == 480
static constexpr int16_t KW = 69, KH = 65, COL_GAP = 9, ROW_GAP = 11;
#else
static constexpr int16_t KW = 46, KH = 50, COL_GAP = 6, ROW_GAP = 8;
#endif

static constexpr int16_t GRID_W = (int16_t)(6 * KW + 5 * COL_GAP);
static constexpr int16_t GRID_H = (int16_t)(4 * KH + 3 * ROW_GAP);
static constexpr int16_t LEFT_X = (int16_t)((PANEL_W - GRID_W) / 2);
static constexpr int16_t TOP_Y  = (int16_t)((PANEL_H - GRID_H) / 2);
static constexpr int16_t colX(int c) { return (int16_t)(LEFT_X + c * (KW + COL_GAP)); }
static constexpr int16_t rowY(int r) { return (int16_t)(TOP_Y + r * (KH + ROW_GAP)); }

// EMER CANC's guard: two upright bars at its left, as on the panel.
static constexpr int16_t GUARD_W = 2, GUARD_H = (int16_t)(KH * 3 / 5);
static constexpr uint32_t GUARD  = 0x1E2328;

static_assert(LEFT_X >= 4 && TOP_Y >= 4, "the ECAM keys run off the screen");
static_assert(LY::fits(FONT_SMALL, "CONFIG", KW, 2) && LY::fits(FONT_SMALL, "WHEEL", KW, 2) &&
                  LY::fits(FONT_SMALL, "BLEED", KW, 2) && LY::fits(FONT_SMALL, "PRESS", KW, 2),
              "an ECAM key is too narrow for its legend");
static_assert(KW >= LY::MIN_TOUCH_PX && KH >= LY::MIN_TOUCH_PX, "an ECAM key is too small to press");
static_assert(COL_GAP >= 2 * GUARD_W + 2 && COL_GAP > 2 * LY::RING_INSET && ROW_GAP > 2 * LY::RING_INSET,
              "no room between the keys");

#define KEY(l1, l2, c, r, kind) {l1, l2, nullptr, colX(c), rowY(r), KW, KH, LAMP_WHITE, kind, FONT_SMALL}

static const LampPanel::Lamp LAMPS[LAMP_COUNT] = {
    KEY("ENG", "", 0, 1, KIND_ECP_KEY),
    KEY("BLEED", "", 1, 1, KIND_ECP_KEY),
    KEY("PRESS", "", 2, 1, KIND_ECP_KEY),
    KEY("ELEC", "", 3, 1, KIND_ECP_KEY),
    KEY("HYD", "", 4, 1, KIND_ECP_KEY),
    KEY("FUEL", "", 5, 1, KIND_ECP_KEY),
    KEY("APU", "", 0, 2, KIND_ECP_KEY),
    KEY("COND", "", 1, 2, KIND_ECP_KEY),
    KEY("DOOR", "", 2, 2, KIND_ECP_KEY),
    KEY("WHEEL", "", 3, 2, KIND_ECP_KEY),
    KEY("F/CTL", "", 4, 2, KIND_ECP_KEY),
    KEY("STS", "", 2, 3, KIND_ECP_KEY3),
    KEY("CLR", "", 0, 3, KIND_ECP_KEY3),
    KEY("CLR", "", 5, 3, KIND_ECP_KEY3),
    KEY("T.O", "CONFIG", 1, 0, KIND_ECP_PLAIN),
    KEY("EMER", "CANC", 4, 0, KIND_ECP_EMER),
    KEY("ALL", "", 5, 2, KIND_ECP_PLAIN),
    KEY("RCL", "", 3, 3, KIND_ECP_PLAIN),
};
#undef KEY

static const LampPanel::Plate PLATES[] = {
    {(int16_t)(colX(4) - 2 * GUARD_W - 2), (int16_t)(rowY(0) + (KH - GUARD_H) / 2), GUARD_W, GUARD_H, GUARD, GUARD, 0},
    {(int16_t)(colX(4) - GUARD_W - 1), (int16_t)(rowY(0) + (KH - GUARD_H) / 2), GUARD_W, GUARD_H, GUARD, GUARD, 0},
};

/* Every key is a button, named as tools/profiles/fenix_a320.py binds it. MobiFlight's names
   may not contain '.' or '/', hence TO CONFIG and FCTL. */
#define KEY_ZONE(c, r, name) {colX(c), rowY(r), KW, KH, name}
static const LampPanel::Zone ZONES[] = {
    KEY_ZONE(1, 0, "TO CONFIG"), KEY_ZONE(4, 0, "EMER CANC"),
    KEY_ZONE(0, 1, "ENG"),   KEY_ZONE(1, 1, "BLEED"), KEY_ZONE(2, 1, "PRESS"),
    KEY_ZONE(3, 1, "ELEC"),  KEY_ZONE(4, 1, "HYD"),   KEY_ZONE(5, 1, "FUEL"),
    KEY_ZONE(0, 2, "APU"),   KEY_ZONE(1, 2, "COND"),  KEY_ZONE(2, 2, "DOOR"),
    KEY_ZONE(3, 2, "WHEEL"), KEY_ZONE(4, 2, "FCTL"),  KEY_ZONE(5, 2, "ALL"),
    KEY_ZONE(0, 3, "CLR L"), KEY_ZONE(2, 3, "STS"),   KEY_ZONE(3, 3, "RCL"),
    KEY_ZONE(5, 3, "CLR R"),
};
#undef KEY_ZONE

/* Self test: ALL held down steps through the pages, ENG to F/CTL; then a warning to clear,
   with both CLRs lit; then STS with its page up. Bit n is lamp n. */
static const uint32_t DEMO[] = {
    (1u << 0), (1u << 1), (1u << 2), (1u << 3), (1u << 4), (1u << 5),
    (1u << 6), (1u << 7), (1u << 8), (1u << 9), (1u << 10),
    (1u << 12) | (1u << 13),
    (1u << 11),
    0,
};

#define COUNT(a) (uint8_t)(sizeof(a) / sizeof((a)[0]))
static const LampPanel::Def DEF = {
    nullptr,
    LAMPS, LAMP_COUNT,
    PLATES, COUNT(PLATES),
    nullptr, 0,
    ZONES, COUNT(ZONES),
    DEMO, COUNT(DEMO),
    nullptr, 0, nullptr,
    Theme::AirbusFace,
};
#undef COUNT

void init(uint8_t backlightPin) { LampPanel::init(DEF, backlightPin); }

} // namespace EcpPanel
