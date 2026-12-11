#include "Panels.h"
#include "MFCustomDevice.h"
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
#include <string.h>

namespace Panels
{

// The panels built from a lamp table share the LampPanel engine for everything but init.
static const Ops PANELS[] = {
    {CUSTOMDEVICE_TYPE_DOOR, "DOOR ANNUNCIATOR", "737", DoorPanel::init, LampPanel::stop, LampPanel::clear, LampPanel::set, LampPanel::update},
    {CUSTOMDEVICE_TYPE_IRS, "IRS ANNUNCIATOR", "737", IrsPanel::init, IrsPanel::stop, IrsPanel::clear, IrsPanel::set, IrsPanel::update},
    {CUSTOMDEVICE_TYPE_ELEC, "ELECTRICAL METER", "737", ElecPanel::init, ElecPanel::stop, ElecPanel::clear, ElecPanel::set, ElecPanel::update},
    {CUSTOMDEVICE_TYPE_MCS_L, "MASTER CAUTION L", "737", McsPanel::initLeft, LampPanel::stop, LampPanel::clear, LampPanel::set, LampPanel::update},
    {CUSTOMDEVICE_TYPE_MCS_R, "MASTER CAUTION R", "737", McsPanel::initRight, LampPanel::stop, LampPanel::clear, LampPanel::set, LampPanel::update},
    {CUSTOMDEVICE_TYPE_MCS_BOTH, "MASTER CAUTION", "737", McsPanel::initBoth, LampPanel::stop, LampPanel::clear, LampPanel::set, LampPanel::update},
    {CUSTOMDEVICE_TYPE_MCS_BOTH_AFDS, "CAUTION + AFDS", "737", McsPanel::initBothAfds, LampPanel::stop, LampPanel::clear, LampPanel::set, LampPanel::update},
    {CUSTOMDEVICE_TYPE_MCS_L_AFDS, "CAUTION L + AFDS", "737", McsPanel::initLeftAfds, LampPanel::stop, LampPanel::clear, LampPanel::set, LampPanel::update},
    {CUSTOMDEVICE_TYPE_AIR, "AIR CONDITIONING", "737", AirPanel::init, LampPanel::stop, LampPanel::clear, LampPanel::set, LampPanel::update},
    {CUSTOMDEVICE_TYPE_FCTL, "FLIGHT CONTROLS", "737", FctlPanel::init, LampPanel::stop, LampPanel::clear, LampPanel::set, LampPanel::update},
    {CUSTOMDEVICE_TYPE_FCTL_SW, "FLT CTRL SWITCH", "737", FctlPanel::initSwitches, LampPanel::stop, LampPanel::clear, LampPanel::set, LampPanel::update},
    {CUSTOMDEVICE_TYPE_ISDU, "IRS DISPLAY UNIT", "737", IsduPanel::init, IsduPanel::stop, IsduPanel::clear, IsduPanel::set, IsduPanel::update},
    {CUSTOMDEVICE_TYPE_A320_WARN_L, "WARNING CAPT", "A320", WarnPanel::initLeft, LampPanel::stop, LampPanel::clear, LampPanel::set, LampPanel::update},
    {CUSTOMDEVICE_TYPE_A320_WARN_R, "WARNING F/O", "A320", WarnPanel::initRight, LampPanel::stop, LampPanel::clear, LampPanel::set, LampPanel::update},
    {CUSTOMDEVICE_TYPE_A320_ECP, "ECAM CONTROL", "A320", EcpPanel::init, LampPanel::stop, LampPanel::clear, LampPanel::set, LampPanel::update},
    {CUSTOMDEVICE_TYPE_A320_EXT_LT, "EXT LIGHTS", "A320", LightsPanel::initExt, LampPanel::stop, LampPanel::clear, LampPanel::set, LampPanel::update},
    {CUSTOMDEVICE_TYPE_A320_INT_LT, "INT LIGHTS", "A320", LightsPanel::initInt, LampPanel::stop, LampPanel::clear, LampPanel::set, LampPanel::update},
};

uint8_t count() { return (uint8_t)(sizeof(PANELS) / sizeof(PANELS[0])); }

const Ops &at(uint8_t index) { return PANELS[index < count() ? index : 0]; }

int8_t find(const char *type)
{
    for (uint8_t i = 0; i < count(); ++i)
        if (type && strcmp(type, PANELS[i].type) == 0) return (int8_t)i;
    return -1;
}

} // namespace Panels
