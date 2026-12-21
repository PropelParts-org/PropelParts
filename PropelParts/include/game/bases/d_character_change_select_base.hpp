#pragma once
#include <game/bases/d_base.hpp>

class dCharacterChangeSelectBase_c : public dBase_c {
public:
    u8 pad[0x22C];
    bool mIsEasyPairingDisp;
};
