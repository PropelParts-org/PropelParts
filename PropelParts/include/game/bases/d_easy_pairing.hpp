#pragma once
#include <game/bases/d_base.hpp>

class dEasyPairing_c : public dBase_c {
public:
    u8 pad[0x208];
    bool mHasLayoutLoaded;
    bool mIsVisible;
};
