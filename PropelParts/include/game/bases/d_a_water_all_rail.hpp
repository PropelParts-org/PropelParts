#pragma once
#include <game/bases/d_actor_state.hpp>

/// @unofficial
class daWaterAllRail_c : public dActorState_c {
public:
    enum WAVE_TYPE_e {
        TYPE_WATER = 0,
        TYPE_LAVA = 1,
        TYPE_POISON = 2,
        TYPE_SAND = 4
    };

    void liquidInit();

    u8 mPad[0x1A0E0];
    u8 mWaveType;
    u8 mPolyType;
};
