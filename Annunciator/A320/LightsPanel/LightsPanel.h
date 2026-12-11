#pragma once

#include <Arduino.h>
#include "LampPanel.h"

/* **********************************************************************************
    A320 overhead lighting switches, 320x240 landscape, on the Airbus face: two boards.

    EXT   the EXT LT panel's eight toggle switches, as on the overhead
              STROBE        BEACON       WING        NAV & LOGO
              RWY TURN OFF  LAND L       LAND R      NOSE

    INT   the INT LT panel's three; the OVHD INTEG LT knob at its left is not drawn
              ICE IND & STBY COMPASS     DOME        ANN LT

    No lights: every message is a switch position, the n'th toggle in the order above at
    message n, counted as Fenix counts it -- 0 the bottom position, then up:
        STROBE        0 OFF  1 AUTO  2 ON        LAND L, R   0 RETRACT  1 OFF  2 ON
        BEACON        0 OFF  1 ON                NOSE        0 OFF  1 TAXI  2 T.O
        WING          0 OFF  1 ON                ICE IND &   0 OFF  1 ON
        NAV & LOGO    0 OFF  1 1     2 2         DOME        0 OFF  1 DIM  2 BRT
        RWY TURN OFF  0 OFF  1 ON                ANN LT      0 DIM  1 BRT  2 TEST

    Each switch is two buttons, its upper and lower halves, which step it up or down one
    position. The handle moves when the sim says it has. The names MobiFlight sees are in
    the Zone tables in LightsPanel.cpp.
********************************************************************************** */
namespace LightsPanel
{
    static const uint8_t EXT_TOGGLES = 8;
    static const uint8_t INT_TOGGLES = 3;

    void initExt(uint8_t backlightPin);
    void initInt(uint8_t backlightPin);
}
