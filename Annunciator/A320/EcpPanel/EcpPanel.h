#pragma once

#include <Arduino.h>
#include "LampPanel.h"

/* **********************************************************************************
    A320 ECAM control panel, 320x240 landscape, on the Airbus face.

    The keys on the pedestal that pick the lower ECAM page, clear and recall warnings, and
    show the status page, in the panel's own six-column grid. The two display brightness
    knobs at its left are not drawn.

              .     T.O CONFIG    .       .    EMER CANC    .
             ENG     BLEED      PRESS   ELEC     HYD      FUEL
             APU     COND       DOOR    WHEEL    F/CTL    ALL
             CLR       .        STS     RCL       .       CLR

    messages 0-10 the page keys' lights, ENG to F/CTL in the order above; 11 STS; 12 the
    left CLR, 13 the right. 14 T.O CONFIG, 15 EMER CANC, 16 ALL and 17 RCL have no light;
    their IDs exist only so every key is a lamp the panel draws.

    Every key is a button too. The names MobiFlight sees are in ZONES in EcpPanel.cpp.
********************************************************************************** */
namespace EcpPanel
{
    static const uint8_t LAMP_COUNT = 18;

    void init(uint8_t backlightPin);
}
