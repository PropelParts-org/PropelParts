#pragma once
#include <game/bases/d_stock_item_shadow.hpp>

class dStockItem_c : public dBase_c {
public:
    u8 pad[0x274];
    void *mpPlayers[4];
    void *mpItems[7];
    dStockItemShadow_c *mpShadow;
    u8 pad2[0x5C8];
    bool mHasLayoutLoaded;
    bool mIsVisible;
};
