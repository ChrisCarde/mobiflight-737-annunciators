#pragma once

#include <Arduino.h>

/* **********************************************************************************
    The lamp colour language, taken verbatim from the two Claude Design mockups
    (Door Annunciator Panel.dc.html and IRS Annunciator Panel.dc.html). Both files
    define an identical `lamp(mode)` helper, so it lives here once.

    Colours are kept in RGB888 so they can be blended; PanelGfx converts to RGB565
    at draw time.
********************************************************************************** */

enum LampMode : uint8_t {
    LAMP_BLANK = 0, // an empty grid cell -- painted as panel background
    LAMP_OFF,       // dark, but the legend stays faintly readable
    LAMP_AMBER,     // caution
    LAMP_WHITE,     // ALIGN
    LAMP_BLUE,      // advisory (GRD PWR, RAM DOOR FULL OPEN)
    LAMP_GREEN,     // pressurisation ALTN / MANUAL
    LAMP_RED,       // FIRE WARN
};

/* How a lamp is built, which decides how it looks lit and unlit.

   The 737's:
     LENS    the overhead annunciator: a dark lens whose legend lights up and glows
     FILLED  the glareshield push-lights (MASTER CAUTION, FIRE WARN): the whole face lights
             and the legend reads dark against it
     LEGEND  one caption of the six-pack: a glowing legend on the unit's black face, no lens
             outline of its own

   The A320's, which sit on the Airbus blue-grey face rather than on black:
     AB_CAP      a glareshield pushbutton (MASTER WARN, MASTER CAUT, AUTO LAND): a square
                 black cap in a thin light bezel. Only the legend lights; the cap stays black
     AB_LEGEND   a legend in a printed box, flat on a cap it shares with another light -- the
                 green CAPT or F/O of SIDE STICK PRIORITY
     AB_ARROW_R  that unit's red arrow, an outline pointing at the other pilot: right on the
     AB_ARROW_L  captain's side, left on the first officer's
     ECP_KEY     an ECAM control panel key: black, its white legend always lit, and a light
                 bar above the legend that lights white while its page is shown
     ECP_KEY3    the same with three stacked bars, as CLR and STS have
     ECP_PLAIN   a key with no light at all (T.O CONFIG, ALL, RCL): drawn, never lit
     ECP_EMER    EMER CANC: a red cap, no light */
enum LampKind : uint8_t {
    KIND_LENS = 0,
    KIND_FILLED,
    KIND_LEGEND,
    KIND_AB_CAP,
    KIND_AB_LEGEND,
    KIND_AB_ARROW_R,
    KIND_AB_ARROW_L,
    KIND_ECP_KEY,
    KIND_ECP_KEY3,
    KIND_ECP_PLAIN,
    KIND_ECP_EMER,
};

struct LampStyle {
    uint32_t bg;
    uint32_t fg;
    uint32_t edge;
    bool     lit;
    bool     glow; // lit and not dimmed -- the design kills the halo in night mode
    LampKind kind = KIND_LENS; // the mockup styles are all lenses
    // The Airbus kinds only. `face` is the panel round a lamp that does not fill its
    // rectangle -- a key's rounded corners; `accent` is the colour of an ECAM key's light bar.
    uint32_t face   = 0x000000;
    uint32_t accent = 0x000000;
};

namespace Theme
{
    // True black. The mockup used #08090b, which quantises to RGB565 0x0841 -- one step
    // above black per channel. Indistinguishable on the IPS panel, so black it is.
    constexpr uint32_t PanelBg  = 0x000000; // body background
    constexpr uint32_t Rule     = 0x1C1F24; // the 1px divider lines
    constexpr uint32_t HeaderFg = 0x5D6672; // "DOORS" / "IRS"
    constexpr uint32_t IruLabel = 0x7D8896; // "L IRU" / "R IRU"

    // Electrical meter panel. The LED green is the hue of the real NG display's LEDs --
    // #679F11 averaged from the brightest pixels of a photo of one -- raised to full
    // brightness, since a camera exposes lit LEDs darker than the eye sees them.
    constexpr uint32_t LedOn      = 0x9CF01A;
    constexpr uint32_t LedOnDim   = 0x5E900F; // night dimming
    constexpr uint32_t LedWindow  = 0x050807; // the display window behind the dots
    constexpr uint32_t LedFrame   = 0x2A2E33;
    constexpr uint8_t  LedOffAlpha = 14;      // unlit dots, barely visible, as on a real matrix
    constexpr uint32_t Placard    = 0xB8BEC6; // DC AMPS, CPS FREQ, ... printed around the window

    // Glareshield. The six-pack's captions share one black face; the push-lights sit in a
    // dark bezel.
    constexpr uint32_t SixPackFace = 0x0A0B0B;
    constexpr uint32_t Bezel       = 0x2A2C30;

    // Drawn round a touch target while it is held, so a press visibly registered even
    // though the lamp itself only changes when the sim says so.
    constexpr uint32_t PressRing = 0x8A949F;

    /* The A320. Airbus panels are a blue-grey with their placards printed in white, the
       buttons black. The face is darker than a photograph of one, because a photograph is
       lit by daylight and this is a screen in a dim room: at the photo's brightness the
       panel outshines everything lit on it. */
    constexpr uint32_t AirbusFace  = 0x3E5262;
    constexpr uint32_t AirbusPrint = 0xE4E9ED; // the white placards
    constexpr uint32_t AirbusCap   = 0x111315; // a pushbutton's black cap
    constexpr uint32_t AirbusBezel = 0x9AA3AC; // the thin light bezel round a cap
    constexpr uint32_t EcpKey      = 0x16181B; // an ECAM control panel key

    LampStyle lamp(LampMode mode, bool dim);

    // Any kind of lamp, lit in `colour` or unlit. `lamp()` above is the LENS case.
    LampStyle style(LampKind kind, LampMode colour, bool lit, bool dim);

    // An A320 lamp, which sits on the Airbus face rather than on black.
    constexpr bool isAirbus(LampKind kind) { return kind >= KIND_AB_CAP; }

    // Whether a lamp's blinked-off phase is the lamp dark (a face, an Airbus legend) rather
    // than the design's 12% legend.
    constexpr bool blinksDark(LampKind kind) { return kind == KIND_FILLED || isAirbus(kind); }

    // alpha is the weight of `a` over `b`, 0..255.
    uint32_t blend(uint32_t a, uint32_t b, uint8_t alpha);
    uint16_t to565(uint32_t rgb);
}
