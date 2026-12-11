#pragma once

#include "Demo.h"
#include "MFCustomDevice.h" // the panel type names
#include <stddef.h>
#include <stdint.h>

/* **********************************************************************************
    The building blocks of a demo scene, for the files that write them: one per aircraft,
    beside its panels (B737/B737Scenes.cpp, A320/A320Scenes.cpp).

    Message IDs are the panels' own (Annunciator/Community/devices/*.json); payloads are
    what MobiFlight sends: "0" dark, "1" lit, "2" blinking, "3"/"4" the same in a lamp's
    second colour, or a toggle's position. A PRESS names the touch zone, exactly as the
    panel names it.
********************************************************************************** */

// TAP presses a button for a quarter of a second; the light it acts on changes just after,
// as the sim's answer would.
#define LIT(t, id)       {(uint16_t)(t), Demo::SET, (int16_t)(id), "1"}
#define DARK(t, id)      {(uint16_t)(t), Demo::SET, (int16_t)(id), "0"}
#define FLASH(t, id)     {(uint16_t)(t), Demo::SET, (int16_t)(id), "2"}
#define ALT_FLASH(t, id) {(uint16_t)(t), Demo::SET, (int16_t)(id), "4"}
#define SEND(t, id, s)   {(uint16_t)(t), Demo::SET, (int16_t)(id), s}
#define PRESS(t, zone)   {(uint16_t)(t), Demo::PRESS, 0, zone}
#define RELEASE(t)       {(uint16_t)(t), Demo::RELEASE, 0, nullptr}
#define TAP(t, zone)     PRESS(t, zone), RELEASE((t) + 250)

namespace Demo
{
template <size_t N> constexpr uint8_t countOf(const Step (&)[N]) { return (uint8_t)N; }
template <size_t N> constexpr uint8_t countOf(const Scene (&)[N]) { return (uint8_t)N; }

constexpr size_t textLength(const char *s)
{
    size_t n = 0;
    while (s && s[n]) ++n;
    return n;
}

// A scene's steps must be in time order -- the player takes them in turn -- and all inside
// its length, with payloads that fit the player's 16-byte buffer.
template <size_t N> constexpr bool wellFormed(const Step (&s)[N], uint16_t length)
{
    for (size_t i = 0; i < N; ++i) {
        if (s[i].at >= length) return false;
        if (i && s[i].at < s[i - 1].at) return false;
        if ((s[i].action == SET || s[i].action == PRESS) && !s[i].text) return false;
        if (s[i].action == SET && textLength(s[i].text) > 15) return false;
    }
    return true;
}
} // namespace Demo
