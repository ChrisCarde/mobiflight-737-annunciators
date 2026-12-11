/* Host preview: renders a panel to a PPM using the firmware's own panel code.

   Usage:  preview <panel> <scene> <out.ppm>
           preview splash <on|press|nopanel|credits> <out.ppm>
           preview demo <panel> <out-dir> [every-ms]

   panels  door irs elec mcs_l mcs_r mcs_both mcs_both_afds mcs_l_afds air fctl fctl_sw isdu
   scenes  off      nothing lit, the way the panel sits with the aircraft quiet
           demo     a representative mix of lit, unlit and blinking lamps
           all      every lamp on, as the lamp-test message drives it
           dim      the demo scene with night dimming applied
           press    the demo scene with a finger held on one of the buttons

   splash  the boot splash (on), the same with its DEMO button held in (press), the credits
           page its CREDITS button opens (credits), and what a board with no panel shows
           after it (nopanel). A configured board shows its panel's off scene there instead.

   demo    a panel's demo scene, played from the start in 20 ms steps exactly as the board
           plays it. Writes f<ms>.ppm every `every-ms` (250 by default) for an animation,
           and k<ms>.ppm 300 and 800 ms after each step: its change on the screen, caught
           in both phases of a blink.

   Both resolutions are the same binary built twice; see build.py. Layout, measurements and
   text all come from the firmware sources, so what appears here is what the board draws --
   to the pixel for positions and glyphs, and near enough for anti-aliased edges, which are
   this host's own. */

#include "Board.h"
#include "Panel.h"
#include "PanelGfx.h"
#include "LampPanel.h"
#include "DoorPanel.h"
#include "IrsPanel.h"
#include "ElecPanel.h"
#include "McsPanel.h"
#include "AirPanel.h"
#include "FctlPanel.h"
#include "IsduPanel.h"
#include "WarnPanel.h"
#include "EcpPanel.h"
#include "LightsPanel.h"
#include "Splash.h"
#include "Demo.h"
#include "TouchZones.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <cstring>
#include <string>

namespace
{

struct PanelOps {
    const char *name;
    void (*init)(uint8_t);
    void (*clear)();
    void (*set)(int16_t, char *);
    void (*update)();
    uint8_t lampCount; // 0 for panels that are not a lamp table
};

// The same seventeen panels as Panels.cpp's table, in the same order.
const PanelOps PANELS[] = {
    {"door", DoorPanel::init, LampPanel::clear, LampPanel::set, LampPanel::update, DoorPanel::LAMP_COUNT},
    {"irs", IrsPanel::init, IrsPanel::clear, IrsPanel::set, IrsPanel::update, 11},
    {"elec", ElecPanel::init, ElecPanel::clear, ElecPanel::set, ElecPanel::update, ElecPanel::LAMP_COUNT},
    {"mcs_l", McsPanel::initLeft, LampPanel::clear, LampPanel::set, LampPanel::update, 8},
    {"mcs_r", McsPanel::initRight, LampPanel::clear, LampPanel::set, LampPanel::update, 8},
    {"mcs_both", McsPanel::initBoth, LampPanel::clear, LampPanel::set, LampPanel::update, 14},
    {"mcs_both_afds", McsPanel::initBothAfds, LampPanel::clear, LampPanel::set, LampPanel::update, 17},
    {"mcs_l_afds", McsPanel::initLeftAfds, LampPanel::clear, LampPanel::set, LampPanel::update, 11},
    {"air", AirPanel::init, LampPanel::clear, LampPanel::set, LampPanel::update, 16},
    {"fctl", FctlPanel::init, LampPanel::clear, LampPanel::set, LampPanel::update, 9},
    {"fctl_sw", FctlPanel::initSwitches, LampPanel::clear, LampPanel::set, LampPanel::update, 9},
    {"isdu", IsduPanel::init, IsduPanel::clear, IsduPanel::set, IsduPanel::update, 0},
    {"a320_warn_l", WarnPanel::initLeft, LampPanel::clear, LampPanel::set, LampPanel::update, WarnPanel::LAMP_COUNT},
    {"a320_warn_r", WarnPanel::initRight, LampPanel::clear, LampPanel::set, LampPanel::update, WarnPanel::LAMP_COUNT},
    {"a320_ecp", EcpPanel::init, LampPanel::clear, LampPanel::set, LampPanel::update, EcpPanel::LAMP_COUNT},
    {"a320_ext_lt", LightsPanel::initExt, LampPanel::clear, LampPanel::set, LampPanel::update, 0},
    {"a320_int_lt", LightsPanel::initInt, LampPanel::clear, LampPanel::set, LampPanel::update, 0},
};

void send(const PanelOps &p, int16_t id, const char *value)
{
    char buf[64];
    snprintf(buf, sizeof(buf), "%s", value);
    p.set(id, buf);
}

// A lamp scene that exercises every style the renderer can draw: lit, unlit, and one
// blinking lamp caught in its bright phase.
void demoLamps(const PanelOps &p)
{
    for (uint8_t i = 0; i < p.lampCount; ++i) send(p, (int16_t)i, (i % 3 == 0) ? "1" : "0");
    if (p.lampCount > 1) send(p, 1, "2"); // blink
}

void demoPanel(const PanelOps &p)
{
    const std::string n = p.name;
    if (n == "isdu") {
        send(p, IsduPanel::MSG_LEFT, "N4732.4");
        send(p, IsduPanel::MSG_RIGHT, "W12212.3");
        send(p, IsduPanel::MSG_DOTS, "1");
        send(p, IsduPanel::MSG_DSPL_SEL, "2"); // PPOS
        send(p, IsduPanel::MSG_SYS_DSPL, "0"); // L
        send(p, IsduPanel::MSG_ENT_CUE, "1");
        send(p, IsduPanel::MSG_CLR_CUE, "0");
        return;
    }
    demoLamps(p);
    if (n == "fctl_sw") {
        send(p, 9, "0");  // the A switch at STBY RUD, so the lever is off its rest position
        send(p, 10, "2"); // and B ON
    }
    // The A320's switches, in every position their handles can show: up, down and, on a
    // three-position one, the middle.
    if (n == "a320_ext_lt") {
        const char *pos[LightsPanel::EXT_TOGGLES] = {"2", "1", "0", "1", "0", "1", "2", "1"};
        for (uint8_t i = 0; i < LightsPanel::EXT_TOGGLES; ++i) send(p, i, pos[i]);
    }
    if (n == "a320_int_lt") {
        const char *pos[LightsPanel::INT_TOGGLES] = {"1", "1", "2"};
        for (uint8_t i = 0; i < LightsPanel::INT_TOGGLES; ++i) send(p, i, pos[i]);
    }
    if (n == "elec") {
        send(p, ElecPanel::MSG_LINE_TOP, "  28   400  ");
        send(p, ElecPanel::MSG_LINE_BOTTOM, " 24  115 400");
        send(p, ElecPanel::MSG_DC_SELECTOR, "2");
        send(p, ElecPanel::MSG_AC_SELECTOR, "1");
    }
}

} // namespace

int main(int argc, char **argv)
{
    if (argc < 4 || argc > 5) {
        fprintf(stderr, "usage: %s <panel> <off|demo|all|dim|press> <out.ppm> [x,y]\n"
                        "  x,y places the finger for the press scene; it defaults to a\n"
                        "  button that exists on every panel.\n", argv[0]);
        return 2;
    }
    const std::string want = argv[1], scene = argv[2];

    if (want == "demo") {
        std::string type = "ANNUN_";
        for (char c : scene) type += (char)toupper((unsigned char)c);
        const int8_t index = Demo::findScene(type.c_str());
        if (index < 0) {
            fprintf(stderr, "no demo scene for %s\n", scene.c_str());
            return 2;
        }
        const std::string dir   = argv[3];
        const uint32_t    every = argc == 5 ? (uint32_t)atoi(argv[4]) : 250;
        const Demo::Scene &sc   = Demo::scene((uint8_t)index);
        std::set<uint32_t> keys;
        // Two keyframes a step, half a blink apart, so a lamp set flashing is caught lit in one.
        for (uint8_t i = 0; i < sc.count; ++i)
            for (uint32_t after : {300u, 800u}) keys.insert((sc.steps[i].at + after + 19) / 20 * 20);

        hostSetMillis(0);
        TouchZones::setDemo(true);
        Demo::begin((uint8_t)index, 0);
        char path[512];
        for (uint32_t t = 0; t <= sc.length; t += 20) {
            if (t) {
                hostSetMillis(t);
                Demo::advance(t);
            }
            if (every && t % every == 0) {
                snprintf(path, sizeof(path), "%s/f%06u.ppm", dir.c_str(), (unsigned)t);
                if (!PanelGfx::tft().writePpm(path)) return 1;
            }
            if (keys.count(t)) {
                snprintf(path, sizeof(path), "%s/k%06u.ppm", dir.c_str(), (unsigned)t);
                if (!PanelGfx::tft().writePpm(path)) return 1;
            }
        }
        printf("demo %s -> %s (%u ms, %dx%d)\n", scene.c_str(), dir.c_str(), (unsigned)sc.length,
               (int)Board::PANEL_W, (int)Board::PANEL_H);
        return 0;
    }

    if (want == "splash") {
        if (scene != "on" && scene != "press" && scene != "nopanel" && scene != "credits" && scene != "a320") {
            fprintf(stderr, "the splash scenes are on, press, nopanel, credits and a320\n");
            return 2;
        }
        PanelGfx::begin(0);
        if (scene == "nopanel") {
            Splash::drawNoPanel();
        } else if (scene == "credits") {
            Splash::drawCredits();
        } else if (scene == "a320") {
            // An A320 board's: its own title and silhouette, and no 737 credit under them.
            Splash::showPanelName("ECAM CONTROL", "A320");
            Splash::draw();
        } else {
            Splash::showPanelName("DOOR ANNUNCIATOR", "737"); // the widest name there is
            Splash::draw();
            if (scene == "press") Splash::pressButton(Splash::DEMO_BUTTON, true);
        }
        if (!PanelGfx::tft().writePpm(argv[3])) {
            fprintf(stderr, "cannot write %s\n", argv[3]);
            return 1;
        }
        printf("splash %s -> %s (%dx%d)\n", scene.c_str(), argv[3],
               (int)Board::PANEL_W, (int)Board::PANEL_H);
        return 0;
    }

    const PanelOps *p = nullptr;
    for (const PanelOps &c : PANELS)
        if (want == c.name) p = &c;
    if (!p) {
        fprintf(stderr, "unknown panel %s\n", want.c_str());
        return 2;
    }

    hostSetMillis(1000);
    p->init(0);
    p->clear();

    // A live panel: MobiFlight running, the annunciator bus powered, past the wake settle.
    PanelGfx::setRunning(true);
    PanelGfx::setBusPowered(true);
    hostSetMillis(2000);
    PanelGfx::tick();

    if (scene == "press") {
        demoPanel(*p);
        // Where the finger lands, as a fraction of the panel, so the same scene works at
        // either size: the outboard push-light on the glareshield panels, and a lamp in
        // the grid on the others.
        int16_t px = 0, py = 0;
        if (argc == 5 && sscanf(argv[4], "%hd,%hd", &px, &py) == 2) {
            // an explicit point, for checking a particular button
        } else {
            const bool  glareshield = want.rfind("mcs", 0) == 0;
            // On the switches panel the finger goes on the upper half of the A toggle.
            const bool  toggle = want == "fctl_sw";
            const float fx = glareshield ? 0.13f : toggle ? 0.14f : 0.45f;
            const float fy = glareshield ? 0.50f : toggle ? 0.50f : 0.30f;
            px = (int16_t)(Board::PANEL_W * fx);
            py = (int16_t)(Board::PANEL_H * fy);
        }
        hostSetTouch(px, py);
        p->update(); // the press is picked up here, and the lamp redrawn held down
    } else if (scene == "all") {
        send(*p, MSG_LAMP_TEST, "1");
    } else if (scene == "demo" || scene == "dim") {
        demoPanel(*p);
        if (scene == "dim") send(*p, MSG_DIM, "1");
    }

    p->update();
    if (!PanelGfx::tft().writePpm(argv[3])) {
        fprintf(stderr, "cannot write %s\n", argv[3]);
        return 1;
    }
    printf("%s %s -> %s (%dx%d)\n", want.c_str(), scene.c_str(), argv[3],
           (int)Board::PANEL_W, (int)Board::PANEL_H);
    return 0;
}
