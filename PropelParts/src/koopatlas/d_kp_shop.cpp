#include <kamek.h>
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_kp_shop.hpp>
#include <propelparts/bases/d_kp_lib.hpp>
#include <propelparts/constants/message_list.h>
#include <constants/sound_list.h>
#include <game/bases/d_a_player_manager.hpp>
#include <game/bases/d_game_com.hpp>
#include <game/bases/d_game_key.hpp>
#include <game/bases/d_res_mng.hpp>
#include <game/bases/d_save_mng.hpp>
#include <game/snd/snd_audio_mgr.hpp>
#include <lib/MSL/math.h>

STATE_DEFINE(dWMShop_c, Hidden);
STATE_DEFINE(dWMShop_c, ShowWait);
STATE_DEFINE(dWMShop_c, ButtonActivateWait);
STATE_DEFINE(dWMShop_c, CoinCountdown);
STATE_DEFINE(dWMShop_c, Wait);
STATE_DEFINE(dWMShop_c, HideWait);

void dWMShop_c::ShopModel_c::setupItem(float x, float y, ITEM_TYPE_e type) {
    static const ItemInfo_s sc_items[ITEM_TYPE_COUNT] = {
        {"I_kinoko",     "g3d/I_kinoko.brres",     "I_kinoko",          "SI_kinoko",     "I_kinoko_switch", 0.0f},
        {"I_fireflower", "g3d/I_fireflower.brres", "I_fireflower",      "SI_fireflower", nullptr,           0.0f},
        {"I_propeller",  "g3d/I_propeller.brres",  "I_propeller_model", "SI_propeller",  nullptr,           0.0f},
        {"I_iceflower",  "g3d/I_iceflower.brres",  "I_iceflower",       "SI_iceflower",  nullptr,           0.0f},
        {"I_penguin",    "g3d/I_penguin.brres",    "I_penguin",         "SI_penguin",    nullptr,           0.0f},
        {"I_kinoko",     "g3d/I_kinoko.brres",     "I_kinoko",          "SI_kinoko",     "I_kinoko_switch", 2.0f}, // Mini mushroom
        {"I_star",       "g3d/I_star.brres",       "I_star",            "SI_star",       nullptr,           0.0f},
        {"I_hammer",     "g3d/I_fireflower.brres", "I_fireflower",      "SI_hammer",     nullptr,           0.0f},
        {"I_kinoko",     "g3d/I_kinoko.brres",     "I_kinoko",          "SI_kinoko",     "I_kinoko_switch", 1.0f}  // 1-Up
    };

    mPos = mVec2_c(x, y);
    if (type == MINI_SHROOM) {
        mScaleFactor = (dGameCom::GetAspectRatio()) ? 1.625f : 1.15f;
    } else {
        mScaleFactor = (dGameCom::GetAspectRatio()) ? 2.3f : 1.6f;
    }

    ItemInfo_s item = sc_items[type];
    mIsLakitu = false;

    mAllocator.createFrmHeap(-1, mHeap::g_gameHeaps[0], 0, 0x20);

    mResFile = dResMng_c::m_instance->getRes(item.mpArcName, item.mpResName);
    nw4r::g3d::ResMdl resMdl = mResFile.GetResMdl(item.mpModelName);
    mModel.create(resMdl, &mAllocator, 0x227, 1, 0);

    nw4r::g3d::ResFile stockRes = dResMng_c::m_instance->getRes(item.mpAnmArcName, "g3d/model.brres");
    nw4r::g3d::ResAnmChr resChr = stockRes.GetResAnmChr("stok_wait");
    mAnmChr.create(resMdl, resChr, &mAllocator, 0);
    mAnmChr.setAnm(mModel, resChr, m3d::FORWARD_LOOP);
    mModel.setAnm(mAnmChr, 0.0f);

    if (item.mpAnmPatName != nullptr) {
        nw4r::g3d::ResAnmTexPat resPat = mResFile.GetResAnmTexPat(item.mpAnmPatName);
        mAnmTexPat.create(resMdl, resPat, &mAllocator);
        mAnmTexPat.setAnm(mModel, resPat, 0, m3d::FORWARD_ONCE);
        mModel.setAnm(mAnmTexPat);

        mAnmTexPat.setRate(0.0f, 0);
        mAnmTexPat.setFrame(item.mPatFrame, 0);
    }

    dGameCom::SetSoftLight_Item(mModel, 1);
    mAllocator.adjustFrmHeap();
}

void dWMShop_c::ShopModel_c::setupLakitu(int id) {
    static const char *sc_modelName[10] = { 
        "g3d/yoshi.brres",
        "g3d/desert.brres",
        "g3d/mountain.brres",
        "g3d/sakura.brres",
        "g3d/santa.brres", 
        "g3d/ghost.brres",
        "g3d/space.brres",
        "g3d/yoshi.brres",
        "g3d/yoshi.brres",
        "g3d/goldwood.brres"
    };

    mScaleFactor = (dGameCom::GetAspectRatio()) ? 1.0f : 0.77f;
    mScaleEase = 0.0f;
    mIsLakitu = true;

    mAllocator.createFrmHeap(-1, mHeap::g_gameHeaps[0], 0, 0x20);

    mResFile = dResMng_c::m_instance->getRes("lakitu", sc_modelName[id]);
    nw4r::g3d::ResMdl resMdl = mResFile.GetResMdl("lakitu");
    mModel.create(resMdl, &mAllocator, 0x224, 1, 0);

    nw4r::g3d::ResAnmChr resChr = mResFile.GetResAnmChr("idle");
    mAnmChr.create(resMdl, resChr, &mAllocator, 0);

    playAnim("idle", 1.0f, m3d::FORWARD_LOOP);
    mIsNotEnoughAnime = false;

    dGameCom::SetSoftLight_Item(mModel, 1);
    mAllocator.adjustFrmHeap();
}

void dWMShop_c::ShopModel_c::playAnim(const char *name, float rate, m3d::playMode_e playMode) {
    nw4r::g3d::ResAnmChr resChr = mResFile.GetResAnmChr(name);
    mAnmChr.setAnm(mModel, resChr, playMode);
    mModel.setAnm(mAnmChr, 10.0f);
    mAnmChr.setRate(rate);
}

void dWMShop_c::ShopModel_c::execute() {
    mModel.play();

    if (mAnmChr.isStop()) {
        if (mIsLakitu) {
            playAnim("idle", 1.0f, m3d::FORWARD_LOOP);
            if (mIsNotEnoughAnime) {
                mIsNotEnoughAnime = false;
            }
        }
    }
}

void dWMShop_c::ShopModel_c::draw() {
    mMtx_c matrix;
    PSMTXTrans(matrix, mPos.x, mPos.y, 1000.0f);

    float scl = mScaleFactor * mScaleEase;
    mVec3_c scale(scl, scl, scl);

    mModel.setLocalMtx(&matrix);
    mModel.setScale(scale);
    mModel.calc(false);

    mModel.entry();
}



dWMShop_c *dWMShop_c::m_instance = nullptr;

dWMShop_c *dWMShop_c_classInit() {
    dWMShop_c *c = new dWMShop_c;
    dWMShop_c::m_instance = c;
    return c;
}

// Replace WM_TOGEZO actor
kmWritePointer(0x80986074, &dWMShop_c_classInit);

dWMShop_c::dWMShop_c() : mStateMgr(*this, StateID_Hidden) {
    mHasLayoutLoaded = false;
    mIsVisible = false;
}

int dWMShop_c::create() {
    static const char *AnmNameTbl[] = {
        "shop_Show.brlan",
        "shop_Hide.brlan",
        "shop_ActivateButton.brlan",
        "shop_DeactivateButton.brlan",
        "shop_CountCoin.brlan"
    };

    static const char *GROUP_NAME_DT[] = {
        "BaseGroup", "BaseGroup",
        "GBtn00", "GBtn01", "GBtn02", "GBtn03", "GBtn1", "GBtn2",
        "GBtn00", "GBtn01", "GBtn02", "GBtn03", "GBtn1", "GBtn2",
        "GCoinCount"
    };

    static const int ANIME_INDEX_TBL[] = {
        0, 1,
        2, 2, 2, 2, 2, 2,
        3, 3, 3, 3, 3, 3,
        4,
    };

    static const char *N_PANE_TBL[] = {
        "Btn00", "Btn01", "Btn02",
        "Btn03", "Btn1", "Btn2",
        "Btn1_Base", "Btn2_Base"
    };

    static const char *P_PANE_TBL[] = {
#ifdef RETAIL_STYLE_SHOP
        "P_SBBase_00", "P_SBBase_01", "P_SBBase_02", 
        "P_SBBase_03", "P_SBBase_04", "P_SBBase_05", 
#else
        "BtnLeft00", "BtnLeft01", "BtnLeft02", "BtnLeft03", "BtnLeft1", "BtnLeft2",
        "BtnMid00", "BtnMid01", "BtnMid02", "BtnMid03", "BtnMid1", "BtnMid2",
        "BtnRight00", "BtnRight01", "BtnRight02", "BtnRight03", "BtnRight1", "BtnRight2"
#endif
    };

    static const char *T_PANE_TBL[] = {
        "Title", "TitleShadow",
        "CoinCount", "CoinCountShadow",
        "BackText", "BuyText",
    };

    if (!mHasLayoutLoaded) {
#ifdef RETAIL_STYLE_SHOP
        const char *shopName = "shop_retail.arc";
#else
        const char *shopName = "shop.arc";
#endif
        if (!mLayout.ReadResource(shopName, false)) {
            return NOT_READY;
        }

        mLayout.build("shop.brlyt", nullptr);

        nw4r::lyt::Pane *rootPane = mLayout.getRootPane();

        if (dGameCom::GetAspectRatio()) {
            rootPane->SetSRTElement(6, 0.735f);
        } else {
            mLayout.mScissorMask.mEnabled = true;
            mLayout.mScissorMask.mPos.x = 0;
            mLayout.mScissorMask.mPos.y = 52;
            mLayout.mScissorMask.mSize.x = 640;
            mLayout.mScissorMask.mSize.y = 352;

            rootPane->SetSRTElement(6, 0.731f);
            rootPane->SetSRTElement(7, 0.7711f);
        }

        mLayout.AnimeResRegister(AnmNameTbl, ARRAY_SIZE(AnmNameTbl));
        mLayout.GroupRegister(GROUP_NAME_DT, ANIME_INDEX_TBL, ARRAY_SIZE(GROUP_NAME_DT));
        mLayout.AllAnimeEndSetup();

        mLayout.mDrawOrder = 1;

        mLayout.NPaneRegister(N_PANE_TBL, Buttons, ARRAY_SIZE(N_PANE_TBL));
#ifdef RETAIL_STYLE_SHOP
        mLayout.PPaneRegister(P_PANE_TBL, P_SBBase, ARRAY_SIZE(P_PANE_TBL));
#else
        mLayout.PPaneRegister(P_PANE_TBL, BtnLeft, ARRAY_SIZE(P_PANE_TBL));
#endif
        mLayout.TPaneRegister(T_PANE_TBL, &Title, ARRAY_SIZE(T_PANE_TBL));

#ifndef RETAIL_STYLE_SHOP
        mButtonColorL.setTexMap(BtnLeft[0]->GetMaterial()->GetTexMapAry());
        mButtonColorM.setTexMap(BtnMid[0]->GetMaterial()->GetTexMapAry());
        mButtonColorR.setTexMap(BtnRight[0]->GetMaterial()->GetTexMapAry());

        for (int i = 1; i < 6; i++) {
            mButtonColorL.copyTexMap(BtnLeft[i]->GetMaterial()->GetTexMapAry());
            mButtonColorM.copyTexMap(BtnMid[i]->GetMaterial()->GetTexMapAry());
            mButtonColorR.copyTexMap(BtnRight[i]->GetMaterial()->GetTexMapAry());
        }
#endif

        mHasLayoutLoaded = true;
        mCurrButton = 0;
        mTopRowButton = 0;
    }

    return SUCCEEDED;
}


int dWMShop_c::doDelete() {
    deleteModels();
    return mLayout.doDelete();
}


int dWMShop_c::execute() {
    mStateMgr.executeState();

    if (mIsVisible) {
        mpLakitu->execute();

        for (int i = 0; i < SHOP_ITEM_COUNT; i++) {
            mpItems[i].execute();
        }
    }

    mLayout.AnimePlay();
    mLayout.calc();
    return SUCCEEDED;
}

int dWMShop_c::draw() {
    if (mIsVisible) {
        mLayout.entry();
    }

    return SUCCEEDED;
}

void dWMShop_c::draw2D() {
    if (mIsVisible) {
        mpLakitu->mScaleEase = mScaleEase;
        mpLakitu->draw();

        for (int i = 0; i < SHOP_ITEM_COUNT; i++) {
            mpItems[i].mScaleEase = mScaleEase;
            mpItems[i].draw();
        }
    }
}

void dWMShop_c::show(int shopNumber) {
    mWorldNo = shopNumber;
    mStateMgr.changeState(StateID_ShowWait);
}


// Hidden
void dWMShop_c::initializeState_Hidden() { }
void dWMShop_c::executeState_Hidden() { }
void dWMShop_c::finalizeState_Hidden() { }

// ShowWait
void dWMShop_c::initializeState_ShowWait() {
    SndAudioMgr::sInstance->startSystemSe(SE_SYS_DIALOGUE_IN, 1);

    mLayout.AllAnimeEndSetup();
    mLayout.AnimeStartSetup(SHOW_ALL, false);
    mIsVisible = true;
    mScaleEase = 0.0f;

    loadInfo();
    loadModels();
}

void dWMShop_c::executeState_ShowWait() {
    if (!mLayout.isAnime(SHOW_ALL)) {
        mCurrButton = 0;
        mLayout.AnimeStartSetup(ACTIVATE_BUTTON, false);
        mStateMgr.changeState(StateID_ButtonActivateWait);
    }
}

void dWMShop_c::finalizeState_ShowWait() {
    SndAudioMgr::sInstance->startSystemSe(SE_OBJ_CLOUD_BLOCK_TO_JUGEM, 1);
    mTimer = 1;
}

// ButtonActivateWait
void dWMShop_c::initializeState_ButtonActivateWait() { }

void dWMShop_c::executeState_ButtonActivateWait() {
    if (!mLayout.isAllAnime()) {
        mStateMgr.changeState(StateID_Wait);
    }
}

void dWMShop_c::finalizeState_ButtonActivateWait() { }

// Wait
void dWMShop_c::initializeState_Wait() {
#ifdef DISPLAY_SHOP_CURSOR
    dGameCom::SelectCursorSetup(Buttons[mCurrButton], 0, false);
#endif
}

void dWMShop_c::executeState_Wait() {
    if (mTimer < 90) {
        mScaleEase = -((cos(mTimer * M_PI / 20) - 0.9f) / mTimer * 10) + 1;
        mTimer++;
        return;
    }

    int pressed = dGameKey_c::m_instance->mRemocon[0]->mTriggeredButtons;
    int newButton = -1;

    // Hide the thing
    if (pressed & WPAD_BUTTON_1) {
        mStateMgr.changeState(StateID_HideWait);

    // Move up
    } else if (pressed & WPAD_BUTTON_RIGHT) {
        if (mCurrButton == 4) {
            newButton = mTopRowButton;
        } else if (mCurrButton == 5) {
            newButton = 4;
        }

    // Move down
    } else if (pressed & WPAD_BUTTON_LEFT) {
        if (mCurrButton <= 3) {
            newButton = 4;
        } else if (mCurrButton == 4) {
            newButton = 5;
        }

    // Just use the previous choice
    } else if (pressed & WPAD_BUTTON_UP) {
        if (mCurrButton > 0) {
            newButton = mCurrButton - 1;
        }

    // Just use the next choice
    } else if (pressed & WPAD_BUTTON_DOWN) {
        if (mCurrButton < 5) {
            newButton = mCurrButton + 1;
        }

    // Try to buy something
    } else if (pressed & WPAD_BUTTON_2) {
        if (!mpLakitu->mIsNotEnoughAnime) {
            buyItem(mCurrButton);
        }
    }

    if (newButton > -1) {
        SndAudioMgr::sInstance->startSystemSe(SE_SYS_CURSOR, 1);

        mLayout.AnimeStartSetup(DEACTIVATE_BUTTON + mCurrButton, false);
        mLayout.AnimeStartSetup(ACTIVATE_BUTTON + newButton, false);

        mCurrButton = newButton;
        if (newButton <= 3) {
            mTopRowButton = newButton;
        }

#ifdef DISPLAY_SHOP_CURSOR
        dGameCom::SelectCursorSetup(Buttons[mCurrButton], 0, false);
#endif
    }
}

void dWMShop_c::finalizeState_Wait() { }

// HideWait
void dWMShop_c::initializeState_HideWait() {
    SndAudioMgr::sInstance->startSystemSe(SE_SYS_DIALOGUE_OUT_AUTO, 1);
    mLayout.AnimeStartSetup(HIDE_ALL, false);
    mLayout.AnimeStartSetup(DEACTIVATE_BUTTON + mCurrButton, false);

    mTimer = 26;
    SndAudioMgr::sInstance->startSystemSe(SE_OBJ_CS_KINOHOUSE_DISAPP, 1);
    dSelectCursor_c::m_instance->Cancel(0);
}

void dWMShop_c::executeState_HideWait() {
    if (mTimer > 0) {
        mTimer--;
        mScaleEase = -((cos(mTimer * M_PI / 13.5f) - 0.9f) / mTimer * 10) + 1;
        if (mScaleEase < 0.0f) {
            mScaleEase = 0.0f;
        }
    }

    if (!mLayout.isAnime(HIDE_ALL)) {
        mStateMgr.changeState(StateID_Hidden);
    }
}

void dWMShop_c::finalizeState_HideWait() {
    deleteModels();
    mIsVisible = false;
}

const dWMShop_c::ITEM_TYPE_e dWMShop_c::sc_inventory[WORLD_COUNT][SHOP_ITEM_COUNT] = { 
    // Falling leaf item set
    /*{
        MUSHROOM, FIRE_FLOWER, ICE_FLOWER, PROPELLER,
        FIRE_FLOWER, HAMMER, PROPELLER,
        PENGUIN, MUSHROOM, MINI_SHROOM, FIRE_FLOWER, PROPELLER
    },*/

    { // Yoshi's Island
        MUSHROOM, FIRE_FLOWER, ICE_FLOWER, PROPELLER,
        FIRE_FLOWER, ICE_FLOWER, FIRE_FLOWER,
        MUSHROOM, MUSHROOM, ONE_UP, PROPELLER, PROPELLER
    },
    { // Desert
        MUSHROOM, FIRE_FLOWER, ICE_FLOWER, PROPELLER,
        FIRE_FLOWER, STARMAN, FIRE_FLOWER,
        MUSHROOM, FIRE_FLOWER, FIRE_FLOWER, PROPELLER, PROPELLER
    },
    { // Mountain
        MUSHROOM, FIRE_FLOWER, MINI_SHROOM, PROPELLER,
        MUSHROOM, MINI_SHROOM, PROPELLER,
        MUSHROOM, MINI_SHROOM, PROPELLER, PROPELLER, HAMMER
    },
    { // Japan
        MUSHROOM, FIRE_FLOWER, ONE_UP, HAMMER,
        ONE_UP, ONE_UP, ONE_UP,
        PROPELLER, ICE_FLOWER, ONE_UP, FIRE_FLOWER, PROPELLER
    },
    { // FreezeFlame
        MUSHROOM, FIRE_FLOWER, ICE_FLOWER, PENGUIN,
        ICE_FLOWER, PENGUIN, ICE_FLOWER,
        ICE_FLOWER, PENGUIN, PENGUIN, PENGUIN, ICE_FLOWER
    },
    { // Ghost
        MUSHROOM, FIRE_FLOWER, STARMAN, PROPELLER,
        MINI_SHROOM, PROPELLER, MINI_SHROOM,
        PROPELLER, PROPELLER, MUSHROOM, PROPELLER, PROPELLER
    },
    { // Space
        MUSHROOM, STARMAN, ONE_UP, HAMMER,
        STARMAN, STARMAN, STARMAN,
        HAMMER, HAMMER, ONE_UP, HAMMER, HAMMER
    },
    { // Koopa
        MUSHROOM, ONE_UP, PROPELLER, HAMMER,
        HAMMER, PROPELLER, HAMMER,
        PROPELLER, HAMMER, PROPELLER, HAMMER, PROPELLER
    },
    { // Unused
        MUSHROOM, MUSHROOM, MUSHROOM, MUSHROOM,
        MUSHROOM, MUSHROOM, MUSHROOM,
        MUSHROOM, MUSHROOM, MUSHROOM, MUSHROOM, MUSHROOM
    },
    { // Goldwood
        MUSHROOM, FIRE_FLOWER, ONE_UP, PENGUIN,
        FIRE_FLOWER, PROPELLER, FIRE_FLOWER,
        FIRE_FLOWER, FIRE_FLOWER, STARMAN, FIRE_FLOWER, FIRE_FLOWER
    }
};

void dWMShop_c::loadModels() {
    mpLakitu = new ShopModel_c;
    mpLakitu->setupLakitu(mWorldNo);
    mpLakitu->mPos = mVec2_c(240.0f, 220.0f);
    if (!dGameCom::GetAspectRatio()) {
        mpLakitu->mPos.x = (0.731f * (mpLakitu->mPos.x + 416.0f)) - 292.0f;
        mpLakitu->mPos.y *= 0.7711f;
        mpLakitu->mPos.y += 52.0f;
    }

    static const float sc_itemPos[SHOP_ITEM_COUNT][2] = {
        {357.0f, 276.0f},
        {450.0f, 276.0f},
        {543.0f, 276.0f},
        {636.0f, 276.0f},

        {380.0f, 190.0f},
        {462.0f, 190.0f},
        {544.0f, 190.0f},

        {363.0f, 104.0f},
        {413.0f, 104.0f},
        {463.0f, 104.0f},
        {513.0f, 104.0f},
        {563.0f, 104.0f},
    };

    mpItems = new ShopModel_c[SHOP_ITEM_COUNT];
    for (int i = 0; i < SHOP_ITEM_COUNT; i++) {
        float effectiveX = sc_itemPos[i][0];
        float effectiveY = sc_itemPos[i][1];
        if (!dGameCom::GetAspectRatio()) {
            effectiveX = (0.731f * (effectiveX + 416.0f)) - 296.0f;
            effectiveY *= 0.7711f;
            effectiveY += 50.0f;
        }

        mpItems[i].setupItem(effectiveX, effectiveY, sc_inventory[mWorldNo][i]);
    }
}
void dWMShop_c::deleteModels() {
    if (mpLakitu) {
        delete mpLakitu;
    }

    mpLakitu = nullptr;

    if (mpItems) {
        delete[] mpItems;
    }

    mpItems = nullptr;
}


void dWMShop_c::loadInfo() {
    dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);

#ifdef RETAIL_STYLE_SHOP
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 2; j++) {
            P_SBBase[i]->SetVtxColor(j * 2, save->mFileBackColors[!j]);
            P_SBBase[i]->SetVtxColor(j * 2 + 1, save->mFileBackColors[!j]);
        }
    }
#else
    mButtonColorL.setColorHSL(save->mHudHue, save->mHudSat, save->mHudLight);
    mButtonColorM.setColorHSL(save->mHudHue, save->mHudSat, save->mHudLight);
    mButtonColorR.setColorHSL(save->mHudHue, save->mHudSat, save->mHudLight);
#endif

    // Find out the shop name
    dLevelInfo_c::entry_s *shopNameEntry = dLevelInfo_c::s_info.searchBySlot(mWorldNo, 98);

    wchar_t shopName[100];
    const char *sourceName = dLevelInfo_c::s_info.getNameForLevel(shopNameEntry);
    mbstowcs(shopName, sourceName, 100);

    Title->SetString(shopName, 0);
    TitleShadow->SetString(shopName, 0);

    // Get the coin count
    int coinCount = dKpLib::getUnspentCollectionCoin();
    dGameCom::LayoutDispNumberDigit(coinCount, CoinCount, false);
    dGameCom::LayoutDispNumberDigit(coinCount, CoinCountShadow, false);

    MsgRes_c *msg = dMessage_c::getPropelMsgRes();
    BackText->setMessage(msg, BMG_CATEGORY_KP_SHOP, 0, 0);
    BuyText->setMessage(msg, BMG_CATEGORY_KP_SHOP, 1, 0);
}


void dWMShop_c::buyItem(int item) {
    static PurchaseData_s itemDefs[6] = {
        {1, 0, 1},
        {2, 1, 1},
        {2, 2, 1},
        {3, 3, 1},
        {5, 4, 3},
        {8, 7, 5}
    };

    int cost = itemDefs[item].mCost;
    int cash = dKpLib::getUnspentCollectionCoin();

    if (cost > cash) {
        mpLakitu->mIsNotEnoughAnime = true;
        mpLakitu->playAnim("notenough", 1.0f, m3d::FORWARD_ONCE);
        SndAudioMgr::sInstance->startSystemSe(SE_SYS_INVALID, 1);
        return;
    }

    SndAudioMgr::sInstance->startSystemSe(SE_SYS_DECIDE, 1);

    dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);
    mCoinsRemaining = cost;

    // Work out what we need to apply
    int appliedItems[ITEM_TYPE_COUNT];

    for (int i = 0; i < ITEM_TYPE_COUNT; i++) {
        appliedItems[i] = 0;
    }

    int invStartIndex = itemDefs[item].mStartIdx;
    int invCount = itemDefs[item].mItemNum;

    for (int i = 0; i < invCount; i++) {
        appliedItems[(int)sc_inventory[mWorldNo][invStartIndex + i]]++;
    }

    // Update all of the item counts
    for (int i = 0; i < 7; i++) {
        u8 count = save->getStockItem(i) + appliedItems[i];
        save->setStockItem(i, count);

        if (count > MAX_STOCK_ITEM) {
            count = MAX_STOCK_ITEM;
        }

        dScKoopatlas_c::m_instance->mpStockItem->mItemNum[i] = count;
    }

    // Apply lives to everyone
    for (int i = 0; i < 4; i++) {
        if (daPyMng_c::mPlayerEntry[i]) {
            // Sound must be set to false or else the game will crash
            // due to referencing dBgParameter_c
            daPyMng_c::addRest(i, appliedItems[(int)ONE_UP], false);
        }
    }

    if (appliedItems[(int)ONE_UP] > 0) {
        dKpMapHud_c::m_instance->mSetRest = true;
        SndAudioMgr::sInstance->startSystemSe(SE_SYS_100COIN_ONE_UP, 1);
    }

    mStateMgr.changeState(StateID_CoinCountdown);
    dSelectCursor_c::m_instance->Cancel(0);
}


void dWMShop_c::initializeState_CoinCountdown() {
    mCoinCountTimer = 8;
}

void dWMShop_c::finalizeState_CoinCountdown() {
    // Update the coin counter
    dKpMapHud_c::m_instance->mSetCoinNum = true;
}

void dWMShop_c::executeState_CoinCountdown() {
    if (mCoinCountTimer != 0) {
        mCoinCountTimer--;
        return;
    }

    dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);
    save->mSpentCollectionCoin++;

    // Write the coin count
    int coinCount = dKpLib::getUnspentCollectionCoin();
    dGameCom::LayoutDispNumberDigit(coinCount, CoinCount, false);
    dGameCom::LayoutDispNumberDigit(coinCount, CoinCountShadow, false);

    mLayout.AnimeStartSetup(COUNT_COIN, false);
    mVec3_c effPos(CoinCount->GetGlobalMtx()[0][3], CoinCount->GetGlobalMtx()[1][3], 0.0f);

    // Adjust the effect position depending
    if (dGameCom::GetAspectRatio()) {
        float div = 5.0f;
        if (coinCount < 100) {
            div = 3.6f;
        }

        if (coinCount < 10) {
            div = 2.7f;
        }

        effPos.x -= (CoinCount->GetSize().width / div);
        effPos.y -= (CoinCount->GetSize().height / 2.0f);
    } else {
        float div = 5.8f;
        if (coinCount < 100) {
            div = 8.2f;
        }

        if (coinCount < 10) {
            div = 14.5f;
        }

        effPos.x += (CoinCount->GetSize().width / div);
        effPos.y -= (CoinCount->GetSize().height / 2.8f);
    }

    mVec3_c effScale(0.7f, 0.7f, 0.7f);
    mEf::createEffect("Wm_2d_moviecoinvanish", 0, &effPos, 0, &effScale);

    mCoinsRemaining--;
    if (mCoinsRemaining <= 0) {
        SndAudioMgr::sInstance->startSystemSe(SE_PLY_GET_ITEM_AGAIN, 1);
        mStateMgr.changeState(StateID_Wait);
    } else {
        SndAudioMgr::sInstance->startSystemSe(SE_SYS_STAR_COIN_PAY, 1);
        mCoinCountTimer = 8;
    }
}
#endif
