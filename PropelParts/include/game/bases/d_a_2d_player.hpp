#pragma once
#include <game/bases/d_base_actor.hpp>

class da2DPlayer_c : public dBaseActor_c {
public:
    u8 pad[0x13F];
    bool mIsEasyPairingDisp;
};
