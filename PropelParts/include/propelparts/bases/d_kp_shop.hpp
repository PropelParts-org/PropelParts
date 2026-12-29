#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_s_koopatlas.hpp>
#include <propelparts/bases/d_tex_map_colouriser.hpp>
#include <game/bases/d_base_actor.hpp>
#include <game/bases/d_lytbase.hpp>
#include <game/mLib/m_3d/anm_tex_pat.hpp>
#include <constants/game_constants.h>

// TODO: Move this somewhere else
// And allow for it to be changed without needing to fix the item lists
#define SHOP_ITEM_COUNT 12

class dWMShop_c : public dBaseActor_c {
public:
    enum ANIMS_e {
        SHOW_ALL = 0,
        HIDE_ALL = 1,
        ACTIVATE_BUTTON = 2,
        DEACTIVATE_BUTTON = 8,
        COUNT_COIN = 14,
    };

    enum ITEM_TYPE_e {
        MUSHROOM,
        FIRE_FLOWER,
        PROPELLER,
        ICE_FLOWER,
        PENGUIN,
        MINI_SHROOM,
        STARMAN,
        // Temporary until the Hammer Suit is completed
        HAMMER = 0,

        ONE_UP = 8,

        ITEM_TYPE_COUNT
    };

    class ShopModel_c {
    public:
        dHeapAllocator_c mAllocator;

        nw4r::g3d::ResFile mResFile;
        m3d::mdl_c mModel;
        m3d::anmChr_c mAnmChr;
        m3d::anmTexPat_c mAnmTexPat;

        mVec2_c mPos;
        float mScaleFactor;
        float mScaleEase;
        bool mIsLakitu;
        bool mIsNotEnoughAnime;

        void setupItem(float x, float y, ITEM_TYPE_e type);
        void setupLakitu(int id);
        void execute();
        void draw();
        void playAnim(const char *name, float rate, m3d::playMode_e playMode);
    };

    struct ItemInfo_s {
        const char *mpArcName;
        const char *mpResName;
        const char *mpModelName;
        const char *mpAnmArcName;
        const char *mpAnmPatName;
        float mPatFrame;
    };

    struct PurchaseData_s {
        int mCost;
        int mStartIdx;
        int mItemNum;
    };

    dWMShop_c();

    int create();
    int doDelete();
    int execute();
    int draw();
    void draw2D();

    void show(int shopNumber);

    void loadInfo();
    void loadModels();
    void deleteModels();

    void buyItem(int item);

    STATE_FUNC_DECLARE(dWMShop_c, Hidden);
    STATE_FUNC_DECLARE(dWMShop_c, ShowWait);
    STATE_FUNC_DECLARE(dWMShop_c, ButtonActivateWait);
    STATE_FUNC_DECLARE(dWMShop_c, CoinCountdown);
    STATE_FUNC_DECLARE(dWMShop_c, Wait);
    STATE_FUNC_DECLARE(dWMShop_c, HideWait);

    LytBase_c mLayout;
    sFStateMgr_c<dWMShop_c, sStateMethodUsr_FI_c> mStateMgr;

    nw4r::lyt::Pane *Buttons[6], *Btn1Base, *Btn2Base;
#ifdef RETAIL_STYLE_SHOP
    nw4r::lyt::Picture *P_SBBase[6];
#else
    nw4r::lyt::Picture *BtnLeft[6], *BtnMid[6], *BtnRight[6];
#endif
    LytTextBox_c
        *Title, *TitleShadow,
        *CoinCount, *CoinCountShadow,
        *BackText, *BuyText;

    dTexMapColouriser_c mButtonColorL;
    dTexMapColouriser_c mButtonColorM;
    dTexMapColouriser_c mButtonColorR;

    ShopModel_c *mpItems;
    ShopModel_c *mpLakitu;

    int mWorldNo;
    int mCurrButton;
    int mTopRowButton;
    int mCoinsRemaining;

    int mTimer;
    int mCoinCountTimer;
    float mScaleEase;

    bool mHasLayoutLoaded;
    bool mIsVisible;

    static dWMShop_c *m_instance;
    static const ITEM_TYPE_e sc_inventory[WORLD_COUNT][SHOP_ITEM_COUNT];
};
#endif
