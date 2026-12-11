#include "Demo.h"
#include "Board.h"
#include "Panels.h"
#include "PanelGfx.h"
#include "TouchZones.h"
#include <string.h>
#if ANNUN_BACKEND_HOST
#include <cstdio>
#endif

namespace Demo
{

namespace
{
const SceneSet *const SETS[] = {&SCENES_737, &SCENES_A320};

const Panels::Ops *s_ops      = nullptr; // the panel playing
uint8_t            s_scene    = 0;
uint8_t            s_next     = 0; // its next step
uint32_t           s_t0       = 0; // when it started
uint32_t           s_loops    = 0;
const char        *s_aircraft = nullptr; // the only aircraft playing, or nullptr for all

// Whether scene `index` is one start() asked for.
bool plays(uint8_t index)
{
    if (!s_aircraft) return true;
    const int8_t panel = Panels::find(scene(index).type);
    return panel >= 0 && strcmp(Panels::at((uint8_t)panel).aircraft, s_aircraft) == 0;
}

// The next scene to play after `index`, round and round; `index` itself if it is the only one.
uint8_t following(uint8_t index)
{
    for (uint8_t step = 1; step <= sceneCount(); ++step) {
        const uint8_t next = (uint8_t)((index + step) % sceneCount());
        if (plays(next)) return next;
    }
    return index;
}

void apply(const Step &step)
{
    switch (step.action) {
    case SET: {
        char payload[16]; // set() takes a buffer it may write to; a scene's text is in flash
        strncpy(payload, step.text ? step.text : "", sizeof(payload) - 1);
        payload[sizeof(payload) - 1] = 0;
        s_ops->set(step.id, payload);
        break;
    }
    case PRESS:
        if (!TouchZones::pressScripted(step.text)) {
#if ANNUN_BACKEND_HOST
            fprintf(stderr, "demo: %s has no touch zone named \"%s\"\n", scene(s_scene).type, step.text);
#endif
        }
        break;
    case RELEASE:
        TouchZones::releaseScripted();
        break;
    }
}
} // namespace

void begin(uint8_t index, uint32_t now)
{
    stop(); // the last scene's panel, and dark while the next one draws
    s_scene = index < sceneCount() ? index : 0;
    const int8_t panel = Panels::find(scene(s_scene).type);
    if (panel < 0) return;
    s_ops  = &Panels::at((uint8_t)panel);
    s_ops->init(Board::BACKLIGHT_PIN);
    s_next = 0;
    s_t0   = now;
    advance(now); // the steps at 0 ms, and the first frame on the glass before it is lit
    PanelGfx::setShowing(true);
}

bool advance(uint32_t now)
{
    if (!s_ops) return false;
    const Scene   &sc = scene(s_scene);
    const uint32_t t  = now - s_t0;
    while (s_next < sc.count && sc.steps[s_next].at <= t) apply(sc.steps[s_next++]);
    s_ops->update();
    PanelGfx::present();
    return t < sc.length;
}

void start(uint32_t now, const char *aircraft)
{
    s_loops    = 0;
    s_aircraft = aircraft;
    // The first scene of the aircraft's: the one after the last scene of all.
    begin(following((uint8_t)(sceneCount() - 1)), now);
}

void tick(uint32_t now)
{
    if (advance(now)) return;
    const uint8_t next = following(s_scene);
    if (next <= s_scene) ++s_loops; // round to the first again
    begin(next, now);
}

uint8_t sceneCount()
{
    uint8_t n = 0;
    for (const SceneSet *set : SETS) n = (uint8_t)(n + set->count);
    return n;
}

const Scene &scene(uint8_t index)
{
    if (index >= sceneCount()) index = 0;
    for (const SceneSet *set : SETS) {
        if (index < set->count) return set->scenes[index];
        index = (uint8_t)(index - set->count);
    }
    return SETS[0]->scenes[0];
}

int8_t findScene(const char *type)
{
    for (uint8_t i = 0; i < sceneCount(); ++i)
        if (type && strcmp(type, scene(i).type) == 0) return (int8_t)i;
    return -1;
}

void stop()
{
    TouchZones::releaseScripted();
    if (s_ops) s_ops->stop();
    s_ops = nullptr;
    PanelGfx::setShowing(false);
}

uint32_t loops() { return s_loops; }

} // namespace Demo
