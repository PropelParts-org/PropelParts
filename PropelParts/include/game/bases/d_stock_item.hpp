#pragma once
#include <game/bases/d_a_2d_player.hpp>
#include <game/bases/d_stock_item_shadow.hpp>

class dStockItem_c : public dBase_c {
public:
    u8 pad[0x274];
    da2DPlayer_c *mpPlayers[4];
    void *mpItems[7];
    dStockItemShadow_c *mpShadow;
    u8 pad2[0x5A0];
    int mItemNum[7];
    u8 pad3[0xC];
    bool mHasLayoutLoaded;
    bool mIsVisible;
};
