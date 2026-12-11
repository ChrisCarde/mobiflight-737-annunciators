#include "LampPanel.h"
#include "Panel.h"
#include <string.h>
#include <stdlib.h>

namespace LampPanel
{

static const int16_t PANEL_W  = 320;
static const int16_t HEADER_X = 10, HEADER_Y = 9, HEADER_H = 13;
static const int16_t HEADER_R = PANEL_W - 10;

static const uint32_t DEMO_DWELL_MS = 2500;

static const Def *s_def = nullptr;

/* The zone currently held down, or -1. A touch zone and a lamp are separate things -- a
   zone is a rectangle with a MobiFlight button name, a lamp is something that lights -- and
   the two line up differently on different panels: a door lamp has a zone exactly over it,
   while a six-pack's RECALL zone covers the whole face and every caption cell inside it.
   Both are handled by asking which lamps a zone and a lamp share space with, so nothing
   needs a second table kept in step with the first. */
static int8_t s_pressedZone = -1;

static bool lampIsPressed(uint8_t lamp);  // both defined with the touch feedback below
static bool plateIsPressed(uint8_t plate);
static bool plateIsPressable(uint8_t plate);
static void drawPlate(uint8_t plate);

/* Lamps are drawn in a sprite of their own size and pushed. A panel has only a few
   distinct sizes, so there is one sprite per size -- a MASTER CAUTION square and a six-pack
   caption need different ones -- created at init. */
struct Slot {
    int16_t      w, h;
    Gfx::Canvas *spr;
    PanelFont    font; // what the sprite has loaded
};
static const uint8_t MAX_SLOTS = 4;
static Slot          s_slots[MAX_SLOTS];
static uint8_t       s_slotCount = 0;

static uint8_t  s_state[MAX_LAMPS];
static uint8_t  s_toggle[MAX_TOGGLES];   // positions
static uint8_t  s_toggleDirty = 0;
static uint32_t s_dirty    = 0;
static bool     s_dim      = false;
static bool     s_lampTest = false;

static bool     s_blinkOn   = true;
static uint32_t s_blinkAt   = 0;
static bool     s_selfTest  = false;
static uint8_t  s_demoIndex = 0;
static uint32_t s_demoAt    = 0;

static Slot *slotFor(int16_t w, int16_t h)
{
    for (uint8_t i = 0; i < s_slotCount; ++i)
        if (s_slots[i].w == w && s_slots[i].h == h) return s_slots[i].spr ? &s_slots[i] : nullptr;
    return nullptr;
}

static void addSlot(int16_t w, int16_t h, PanelFont font)
{
    for (uint8_t j = 0; j < s_slotCount; ++j)
        if (s_slots[j].w == w && s_slots[j].h == h) return;
    if (s_slotCount >= MAX_SLOTS) return;

    Slot &s = s_slots[s_slotCount++];
    s.w     = w;
    s.h     = h;
    s.font  = font;
    s.spr   = new Gfx::Canvas(&PanelGfx::tft());
    s.spr->setColorDepth(16);
    if (s.spr->createSprite(w, h) == nullptr) {
        delete s.spr;
        s.spr = nullptr; // out of memory: lamps of this size are skipped, not fatal
        return;
    }
    PanelGfx::useFont(*s.spr, s.font);
}

static void createSlots()
{
    for (uint8_t i = 0; i < s_def->lampCount; ++i) addSlot(s_def->lamps[i].w, s_def->lamps[i].h, s_def->lamps[i].font);
    // A toggle is drawn in a sprite of its own size, with the small font for its names.
    for (uint8_t i = 0; i < s_def->toggleCount; ++i) addSlot(s_def->toggles[i].w, s_def->toggles[i].h, FONT_TINY);
}

static void deleteSlots()
{
    for (uint8_t i = 0; i < s_slotCount; ++i) {
        if (!s_slots[i].spr) continue;
        s_slots[i].spr->unloadFont();
        s_slots[i].spr->deleteSprite();
        delete s_slots[i].spr;
        s_slots[i].spr = nullptr;
    }
    s_slotCount = 0;
}

static void markAllDirty()
{
    const uint8_t n = s_def ? s_def->lampCount : 0;
    s_dirty         = n >= 32 ? 0xFFFFFFFFu : ((1u << n) - 1u);
    s_toggleDirty   = s_def ? (uint8_t)((1u << s_def->toggleCount) - 1u) : 0;
}

static void drawLamp(uint8_t i)
{
    const Lamp &L    = s_def->lamps[i];
    Slot       *slot = slotFor(L.w, L.h);
    if (!slot) return;

    const uint8_t st  = s_lampTest ? (uint8_t)LS_ON : s_state[i];
    const bool lit   = st != LS_OFF;
    const bool alt   = (st == LS_ALT || st == LS_ALT_BLINK) && L.alt != L.colour;
    const bool blink = isBlinking(st);
    // A lamp with no second colour just lights in its own: a profile that sends 3 or 4 to
    // one gets the lit and blinking states rather than nothing at all.
    const LampMode colour = alt ? L.alt : L.colour;
    LampStyle      style;

    if (blink && !s_blinkOn) {
        if (Theme::blinksDark(L.kind)) {
            style = Theme::style(L.kind, colour, false, s_dim); // a face just goes dark
        } else {
            // The design's blinked-off phase: the legend at 12%, not the lamp extinguished.
            style      = Theme::style(L.kind, colour, true, s_dim);
            style.fg   = Theme::blend(style.fg, style.bg, BLINK_OFF_ALPHA);
            style.glow = false;
        }
    } else {
        style = Theme::style(L.kind, colour, lit, s_dim);
    }

    LegendLine lines[3];
    uint8_t    n = 0;
    lines[n++]   = {L.l1, L.font};
    if (L.l2 && *L.l2) lines[n++] = {L.l2, L.font};
    if (L.sub && *L.sub) lines[n++] = {L.sub, FONT_TINY};

    PanelGfx::renderLampLines(*slot->spr, style, lines, n, slot->font, lampIsPressed(i));
    PanelGfx::push(*slot->spr, L.x, L.y);
}

/* Which half of toggle `i` a held zone is on: +1 the upper, -1 the lower, 0 if the held zone
   is not on this toggle (or none is held). A zone belongs to the toggle its centre is in. */
static bool zoneOnToggle(const Zone &z, const Toggle &T)
{
    const int16_t cx = (int16_t)(z.x + z.w / 2), cy = (int16_t)(z.y + z.h / 2);
    return cx >= T.x && cx < T.x + T.w && cy >= T.y && cy < T.y + T.h;
}

static int8_t toggleHalf(uint8_t i)
{
    if (s_pressedZone < 0 || !s_def || s_pressedZone >= (int8_t)s_def->zoneCount) return 0;
    const Zone &z = s_def->zones[s_pressedZone];
    const Toggle &T = s_def->toggles[i];
    if (!zoneOnToggle(z, T)) return 0;
    return (int8_t)((z.y + z.h / 2) < T.y + T.h / 2 ? 1 : -1);
}

static void drawToggle(uint8_t i)
{
    const Toggle &T    = s_def->toggles[i];
    Slot         *slot = slotFor(T.w, T.h);
    if (!slot) return;
    const char *const names[3] = {T.name[0], T.name[1], T.name[2]};
    if (T.handle == PanelGfx::HANDLE_LEVER)
        PanelGfx::renderToggle(*slot->spr, names, s_toggle[i], toggleHalf(i), s_dim, slot->font);
    else
        PanelGfx::renderAirbusToggle(*slot->spr, T.title, names, T.positions, s_toggle[i], T.handle,
                                     T.namesBeside, toggleHalf(i), s_dim, slot->font);
    PanelGfx::push(*slot->spr, T.x, T.y);
}

// The highest position toggle `t` has: 2 on a three-position switch, 1 on a two.
static uint8_t topPosition(uint8_t t)
{
    return (uint8_t)(s_def->toggles[t].positions >= 3 ? 2 : 1);
}

// TOGGLE_REST, on a switch that has it.
static uint8_t restPosition(uint8_t t)
{
    return min<uint8_t>(TOGGLE_REST, topPosition(t));
}

static void restToggles()
{
    memset(s_toggle, TOGGLE_REST, sizeof(s_toggle));
    for (uint8_t t = 0; s_def && t < s_def->toggleCount && t < MAX_TOGGLES; ++t) s_toggle[t] = restPosition(t);
}

/* The metal face a group of lights is set into -- a six-pack, or the bezel round a cluster
   on the flight-control panel. It is the assembly that gets pressed, not the lights in it,
   so it is what shows the press. */
static void drawPlate(uint8_t i)
{
    if (!s_def || i >= s_def->plateCount) return;
    const Plate  &p = s_def->plates[i];
    const int16_t r = p.radius ? p.radius : 3;
    PanelGfx::drawPlate(p.x, p.y, p.w, p.h, r, p.fill, p.edge, plateIsPressable(i),
                        plateIsPressed(i));
}

/* A plate is something you press -- and so drawn raised -- when a touch zone covers it, as
   RECALL covers a six-pack. A plate no zone touches only holds lights, and is drawn flat. */
static bool plateIsPressable(uint8_t plate)
{
    if (!s_def || plate >= s_def->plateCount) return false;
    const Plate &p = s_def->plates[plate];
    for (uint8_t z = 0; z < s_def->zoneCount; ++z) {
        const Zone   &zone = s_def->zones[z];
        const int16_t cx = (int16_t)(zone.x + zone.w / 2), cy = (int16_t)(zone.y + zone.h / 2);
        if (cx >= p.x && cx < p.x + p.w && cy >= p.y && cy < p.y + p.h) return true;
    }
    return false;
}

/* Does this zone press this lamp? Either the lamp sits inside the zone -- the six-pack's
   captions under its RECALL zone -- or the zone sits on the lamp, which is the ordinary
   case of a button drawn over the thing it lights. */
static bool zonePresses(const Zone &z, const Lamp &L)
{
    const int16_t zcx = (int16_t)(z.x + z.w / 2), zcy = (int16_t)(z.y + z.h / 2);
    const int16_t lcx = (int16_t)(L.x + L.w / 2), lcy = (int16_t)(L.y + L.h / 2);
    const bool lampInZone = lcx >= z.x && lcx < z.x + z.w && lcy >= z.y && lcy < z.y + z.h;
    const bool zoneOnLamp = zcx >= L.x && zcx < L.x + L.w && zcy >= L.y && zcy < L.y + L.h;
    return lampInZone || zoneOnLamp;
}

static bool lampIsPressed(uint8_t lamp)
{
    if (s_pressedZone < 0 || !s_def || s_pressedZone >= (int8_t)s_def->zoneCount) return false;
    return zonePresses(s_def->zones[s_pressedZone], s_def->lamps[lamp]);
}

/* A plate is pressed when the held zone is over it -- a RECALL zone covers the six-pack
   assembly it recalls. */
static bool plateIsPressed(uint8_t plate)
{
    if (s_pressedZone < 0 || !s_def || s_pressedZone >= (int8_t)s_def->plateCount + 127) return false;
    if (plate >= s_def->plateCount || s_pressedZone >= (int8_t)s_def->zoneCount) return false;
    const Zone  &z = s_def->zones[s_pressedZone];
    const Plate &p = s_def->plates[plate];
    const int16_t zcx = (int16_t)(z.x + z.w / 2), zcy = (int16_t)(z.y + z.h / 2);
    return zcx >= p.x && zcx < p.x + p.w && zcy >= p.y && zcy < p.y + p.h;
}

/* Shows a press by drawing what the zone covers as pushed in, rather than by ringing it.
   A whole six-pack goes in together, because on the aircraft it is one lens assembly. A
   zone covering no lamp at all -- the ISDU's knob legends, say -- returns false and gets
   the ring as before. */
static bool touchFeedback(int8_t zone, bool pressed)
{
    if (!s_def || zone < 0 || zone >= (int8_t)s_def->zoneCount) return false;

    // A zone over a toggle shows which half is held, on the toggle itself.
    for (uint8_t t = 0; t < s_def->toggleCount; ++t) {
        if (!zoneOnToggle(s_def->zones[zone], s_def->toggles[t])) continue;
        s_pressedZone = pressed ? zone : -1;
        drawToggle(t);
        return true;
    }

    uint8_t affected = 0;
    for (uint8_t i = 0; i < s_def->lampCount; ++i)
        if (zonePresses(s_def->zones[zone], s_def->lamps[i])) ++affected;
    // A button with no light, like the A320's CHRONO, is a plate under the zone.
    for (uint8_t i = 0; i < s_def->plateCount && !affected; ++i) {
        const Plate  &p = s_def->plates[i];
        const Zone   &z = s_def->zones[zone];
        const int16_t zcx = (int16_t)(z.x + z.w / 2), zcy = (int16_t)(z.y + z.h / 2);
        if (zcx >= p.x && zcx < p.x + p.w && zcy >= p.y && zcy < p.y + p.h) ++affected;
    }
    if (!affected) return false;

    s_pressedZone = pressed ? zone : -1;

    // The assembly first, because the lights are drawn on top of it.
    for (uint8_t i = 0; i < s_def->plateCount; ++i) {
        const Plate  &p = s_def->plates[i];
        const Zone   &z = s_def->zones[zone];
        const int16_t zcx = (int16_t)(z.x + z.w / 2), zcy = (int16_t)(z.y + z.h / 2);
        if (zcx >= p.x && zcx < p.x + p.w && zcy >= p.y && zcy < p.y + p.h) drawPlate(i);
    }
    for (uint8_t i = 0; i < s_def->lampCount; ++i)
        if (zonePresses(s_def->zones[zone], s_def->lamps[i])) drawLamp(i);
    return true;
}

static const TouchZones::Hooks TOUCH_HOOKS = {nullptr, touchFeedback};

static void drawChrome()
{
    PanelGfx::clearPanel();

    if (s_def->header) {
        const int16_t cy = HEADER_Y + HEADER_H / 2;
        PanelGfx::drawSpacedText(HEADER_X, cy, s_def->header, Theme::HeaderFg, 2);
        const int16_t rx = HEADER_X + PanelGfx::spacedTextWidth(s_def->header, 2) + 8;
        PanelGfx::drawRule(rx, cy, HEADER_R - rx, Theme::Rule);
    }

    Gfx::Device &t = PanelGfx::tft();
    for (uint8_t i = 0; i < s_def->plateCount; ++i) drawPlate(i);

    for (uint8_t i = 0; i < s_def->labelCount; ++i) {
        const Label &l = s_def->labels[i];
        if (l.font != FONT_SMALL) {
            t.unloadFont();
            PanelGfx::useFont(t, l.font);
        }
        const int16_t x = l.centred ? (int16_t)(l.x - PanelGfx::spacedTextWidth(l.text, l.track) / 2) : l.x;
        PanelGfx::drawSpacedText(x, l.yMid, l.text, l.colour, l.track);
        if (l.font != FONT_SMALL) { // the screen's font is FONT_SMALL between draws
            t.unloadFont();
            PanelGfx::useFont(t, FONT_SMALL);
        }
    }

    TouchZones::screenCleared();
    markAllDirty();
}

static void applyDemo(uint8_t index)
{
    const uint32_t mask = s_def->demo[index];
    for (uint8_t i = 0; i < s_def->lampCount; ++i) s_state[i] = ((mask >> i) & 1u) ? LS_ON : LS_OFF;
    for (uint8_t t = 0; t < s_def->toggleCount && t < MAX_TOGGLES; ++t)
        s_toggle[t] = s_def->demoToggles ? min<uint8_t>(s_def->demoToggles[index * s_def->toggleCount + t], topPosition(t))
                                         : restPosition(t);
    markAllDirty();
}

/* ---- Interface ------------------------------------------------------------------ */
void clear()
{
    memset(s_state, LS_OFF, sizeof(s_state));
    restToggles();
    s_dim      = false;
    s_lampTest = false;
    s_selfTest = false;
    markAllDirty();
}

void init(const Def &def, uint8_t backlightPin)
{
    PanelGfx::begin(backlightPin);
    PanelGfx::setFace(def.face);

    s_def = &def;
    clear(); // no self test on power-up: dark until MobiFlight runs

    deleteSlots();
    createSlots();
    s_pressedZone = -1;
    TouchZones::attach(def.zones, def.zoneCount, &TOUCH_HOOKS);

    drawChrome();
}

void stop()
{
    TouchZones::detach();
    deleteSlots();
    s_def = nullptr;
    PanelGfx::setFace(Theme::PanelBg); // what the splash and the other panels draw on
    // TFT_eSPI itself is deliberately not de-initialised; re-initialising it crashes.
}

void set(int16_t messageID, char *payload)
{
    if (!s_def) return;

    // Real traffic from MobiFlight -- a lamp or a setting -- ends a running self test.
    if (s_selfTest && messageID != MSG_SELF_TEST) {
        s_selfTest = false;
        memset(s_state, LS_OFF, sizeof(s_state));
        restToggles();
        markAllDirty();
    }

    // The toggles come after the lamps: lamp n is message n, toggle t is message lampCount + t.
    if (messageID >= (int16_t)s_def->lampCount &&
        messageID < (int16_t)(s_def->lampCount + s_def->toggleCount) && s_def->toggleCount <= MAX_TOGGLES) {
        const uint8_t t   = (uint8_t)(messageID - s_def->lampCount);
        const int     top = topPosition(t);
        const int     p   = payload ? atoi(payload) : restPosition(t);
        const uint8_t v   = (uint8_t)(p < 0 ? 0 : p > top ? top : p);
        if (s_toggle[t] != v) {
            s_toggle[t] = v;
            s_toggleDirty |= (uint8_t)(1u << t);
        }
        return;
    }

    if (messageID >= 0 && messageID < (int16_t)s_def->lampCount) {
        const uint8_t v = payload ? (uint8_t)atoi(payload) : (uint8_t)LS_OFF;
        if (s_state[messageID] != v) {
            s_state[messageID] = v;
            s_dirty |= (1u << messageID);
        }
        return;
    }

    const int v = payload ? atoi(payload) : 0;
    switch (messageID) {
    case MSG_ROTATION:
        PanelGfx::setRotation(payload ? (uint8_t)v : 1);
        drawChrome();
        break;

    case MSG_DIM:
        s_dim = v != 0;
        markAllDirty();
        break;

    case MSG_LAMP_TEST:
        s_lampTest = v != 0;
        markAllDirty();
        break;

    case MSG_SELF_TEST:
        if (v != 0 && s_def->demoCount) {
            s_selfTest  = true;
            s_demoIndex = 0;
            s_demoAt    = millis();
            applyDemo(0);
        }
        break;

    case MSG_TOUCH_CAL:
        if (v != 0 && s_def->zoneCount) TouchZones::startCalibration();
        break;

    default:
        break;
    }
}

void update()
{
    if (!s_def) return;
    const uint32_t now = millis();

    bool redraw;
    if (TouchZones::poll(redraw)) return; // calibrating: leave the screen alone
    if (redraw) drawChrome();

    if (s_selfTest && (now - s_demoAt) >= DEMO_DWELL_MS) {
        s_demoAt    = now;
        s_demoIndex = (uint8_t)((s_demoIndex + 1) % s_def->demoCount);
        applyDemo(s_demoIndex);
    }

    if ((now - s_blinkAt) >= (BLINK_PERIOD_MS / 2)) {
        s_blinkAt = now;
        s_blinkOn = !s_blinkOn;
        for (uint8_t i = 0; i < s_def->lampCount; ++i)
            if (isBlinking(s_state[i])) s_dirty |= (1u << i);
    }

    // Keeps drawing while dark, so the panel reappears instantly showing current state.
    if (s_dirty) {
        for (uint8_t i = 0; i < s_def->lampCount; ++i)
            if (s_dirty & (1u << i)) drawLamp(i);
        s_dirty = 0;
    }
    if (s_toggleDirty) {
        for (uint8_t t = 0; t < s_def->toggleCount; ++t)
            if (s_toggleDirty & (1u << t)) drawToggle(t);
        s_toggleDirty = 0;
    }
}

} // namespace LampPanel
