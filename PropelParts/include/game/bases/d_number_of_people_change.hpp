#pragma once
#include <game/bases/d_a_2d_player.hpp>
#include <game/bases/d_character_change_select_base.hpp>
#include <game/bases/d_character_change_select_contents.hpp>

class dNumberOfPeopleChange_c : public dBase_c {
public:
    u32 _70;
    dCharacterChangeSelectBase_c *mpBases[4];
    dCharacterChangeSelectContents_c *mpContents[4];
    void *mpArrows[4];
    void *mpIndicators[4];
    u8 pad[0x598];
    da2DPlayer_c *mpPlayers[4];
    u8 pad2[0x20];
    bool mHasLayoutLoaded;
    bool _67D;
    bool mIsVisible;
    bool mIsEasyPairingDisp;
    bool mAllowEasyPairing;
};
