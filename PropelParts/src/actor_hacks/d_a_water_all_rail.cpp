#include <kamek.h>
#include <game/bases/d_a_bg_polygon.hpp>
#include <game/bases/d_a_water_all_rail.hpp>
#include <game/bases/d_bg.hpp>

static const char *l_WATERALL_RAIL_res[] = {
    "obj_waterfull",
    "obj_waterhalf",
    "obj_magma",
    "obj_magmawave",
    "obj_magmadeco",
    "obj_poisonwater",
    nullptr
};

// Fix res list to load lava/poison models
kmWritePointer(0x8031B120, l_WATERALL_RAIL_res);

// Allow the Flashlight Raft water to use different liquids
kmCallDefCpp(0x808C1964, void, daWaterAllRail_c *this_) {
    int type = this_->mParam & 3;

    if (type == 1) { // Lava
        dBg_c::m_bg_p->m_8ffbc = 3;
        this_->mWaveType = daWaterAllRail_c::TYPE_LAVA;
        this_->mPolyType = daBGpolygon_c::TYPE_LAVA;
    } else if (type == 2) { // Poison
        dBg_c::m_bg_p->m_8ffbc = 4;
        this_->mWaveType = daWaterAllRail_c::TYPE_POISON;
        this_->mPolyType = daBGpolygon_c::TYPE_POISON;
    } else { // Water
        dBg_c::m_bg_p->m_8ffbc = 1;
        this_->mWaveType = daWaterAllRail_c::TYPE_WATER;
        this_->mPolyType = daBGpolygon_c::TYPE_WATER;
    }

    // Original call
    this_->liquidInit();
}

// Prevent dBg_c liquid type from being overwritten
kmWriteNop(0x808C1C00);
