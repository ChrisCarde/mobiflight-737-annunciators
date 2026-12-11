#pragma once

#include <Arduino.h>
#include "LampPanel.h"

/* **********************************************************************************
    A320 glareshield warning panel -- one pilot's, 320x240 landscape, on the Airbus face.

    Each pilot has one in front of them on the glareshield: MASTER WARN over MASTER CAUT,
    AUTO LAND out towards the side window, and inboard of them CHRONO over the SIDE STICK
    PRIORITY lights. The first officer's is the captain's mirror image.

    LEFT   the captain's, outboard to inboard
                              MASTER WARN    (CHRONO)
               AUTO LAND      MASTER CAUT    [ => / CAPT ]  SIDE STICK PRIORITY

    RIGHT  the first officer's
               (CHRONO)       MASTER WARN
               [ <= / F/O ]   MASTER CAUT    AUTO LAND

    messages 0 MASTER WARN (red), 1 MASTER CAUT (amber), 2 AUTO LAND (red), 3 the priority
    arrow (red: the other pilot has taken priority), 4 CAPT or F/O (green: this pilot has)

    MASTER WARN, MASTER CAUT, AUTO LAND and CHRONO are buttons too, as on the aircraft. The
    names MobiFlight sees are in the Zone tables in WarnPanel.cpp.
********************************************************************************** */
namespace WarnPanel
{
    static const uint8_t LAMP_COUNT = 5;

    void initLeft(uint8_t backlightPin);
    void initRight(uint8_t backlightPin);
}
