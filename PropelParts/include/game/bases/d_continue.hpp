#pragma once
#include <game/bases/d_base.hpp>

class dContinue_c : public dBase_c {
public:
    u8 pad[0x248];
    int mRestNum[4];
    u8 pad2[0xC];
    bool mHasLayoutLoaded;
    bool mIsVisible;
    bool mDoOpen;
    bool mIsExit;
    u8 pad3[0x8];
    bool mIsGameOver;
};
