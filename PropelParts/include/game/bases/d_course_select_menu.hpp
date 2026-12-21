#pragma once
#include <game/bases/d_base.hpp>

class dCourseSelectMenu_c : public dBase_c {
public:
    u8 pad[0x1F8];
    int mCurrButton;
    int mPrevButton;
    bool mHasLayoutLoaded;
    bool mIsVisible;
    bool mButtonHit;
};
