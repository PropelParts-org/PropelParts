#pragma once
#include <game/bases/d_actor_state.hpp>

/// @unofficial
class daBGpolygon_c : public dActorState_c {
public:
    enum POLY_TYPE_e {
        TYPE_00 = 0,
        TYPE_WATER = 1,
        TYPE_LAVA = 2,
        TYPE_POISON = 3,
        TYPE_SAND = 4,
        TYPE_CLOUD = 5,
        TYPE_MOYA = 6
    };
};
