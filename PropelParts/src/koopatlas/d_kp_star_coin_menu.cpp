#include <kamek.h>
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_kp_star_coin_menu.hpp>
#include <propelparts/bases/d_kp_lib.hpp>
#include <propelparts/constants/message_list.h>
#include <game/bases/d_game_com.hpp>
#include <game/bases/d_game_key.hpp>
#include <game/bases/d_save_mng.hpp>
#include <game/mLib/m_pad.hpp>
#include <game/snd/snd_audio_mgr.hpp>
#include <constants/sound_list.h>

dWMStarCoin_c *dWMStarCoin_c::m_instance = nullptr;

dWMStarCoin_c *dWMStarCoin_c_classInit() {
    dWMStarCoin_c *c = new dWMStarCoin_c;
    dWMStarCoin_c::m_instance = c;
    return c;
}

// Replace WM_GHOST actor
kmWritePointer(0x80982D1C, &dWMStarCoin_c_classInit);

STATE_DEFINE(dWMStarCoin_c, Hidden);
STATE_DEFINE(dWMStarCoin_c, ShowWait);
STATE_DEFINE(dWMStarCoin_c, ShowSectionWait);
STATE_DEFINE(dWMStarCoin_c, Wait);
STATE_DEFINE(dWMStarCoin_c, HideSectionWait);
STATE_DEFINE(dWMStarCoin_c, HideWait);

dWMStarCoin_c::dWMStarCoin_c() : mStateMgr(*this, StateID_Hidden) {
    mHasLayoutLoaded = false;
    mIsVisible = false;
}

int dWMStarCoin_c::create() {
    static const char *AnmNameTbl[] = {
        "StarCoins_Show.brlan",
        "StarCoins_ShowSection.brlan",
        "StarCoins_HideSection.brlan",
        "StarCoins_ShowArrow.brlan",
        "StarCoins_HideArrow.brlan"
    };

    static const char *GROUP_NAME_DT[] = {
        "base",
        "section",
        "section",
        "leftArrow",
        "leftArrow",
        "rightArrow",
        "rightArrow"
    };

    static const int ANIME_INDEX_TBL[] = {
        0,
        1,
        2,
        3,
        4,
        3,
        4
    };

    static const char *P_PANE_TBL[] = {
        "DPadLeft",
        "DPadRight"
    };

    static const char *T_PANE_TBL[] = {
        "LeftTitle",
        "RightTitle",
        "TotalCoinCount",
        "UnspentCoinCount",
        "EarnedCoinCount",
        "EarnedCoinMax"
    };

    static const char *T_PANE_NAME_TBL[] = {
        "TotalCoinsTitle",
        "CollectedTitle",
        "UnspentTitle",
        "BtnBackText",
        "BtnWorldSelText",
        "EarnedCoinsTitle"
    };

    static const int MESSAGE_DATA_TBL[] = {
        0,
        1,
        2,
        3,
        4,
        5
    };

    if (!mHasLayoutLoaded) {
        if (!mLayout.ReadResource("StarCoins.arc", false)) {
            return NOT_READY;
        }

        mLayout.build("StarCoins.brlyt", nullptr);

        nw4r::lyt::Pane *rootPane = mLayout.getRootPane();
        rootPane->SetSRTElement(0, -112.0f);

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

        for (int col = 0; col < COLUMN_COUNT; col++) {
            for (int shine = 0; shine < SHINE_COUNT; shine++) {
                char name[8];
                sprintf(name, "Shine%d%d", col, shine);
                Shine[col][shine] = mLayout.findPictureByName(name);
            }

            for (int row = 0; row < ROW_COUNT; row++) {
                char lname[12];
                sprintf(lname, "LevelName%d%d", col, row);
                LevelName[col][row] = (LytTextBox_c*)mLayout.findTextBoxByName(lname);

                char coname[16], cname[8];
                for (int i = 0; i < 3; i++) {
                    sprintf(coname, "CoinOutline%d%d%d", col, row, i);
                    CoinOutline[col][row][i] = mLayout.findPictureByName(coname);

                    sprintf(cname, "Coin%d%d%d", col, row, i);
                    Coin[col][row][i] = mLayout.findPictureByName(cname);
                }
            }
        }

        mLayout.TPaneNameRegister2(T_PANE_NAME_TBL, MESSAGE_DATA_TBL, BMG_CATEGORY_KP_STAR_COIN_MENU, ARRAY_SIZE(MESSAGE_DATA_TBL));
        mLayout.PPaneRegister(P_PANE_TBL, &DPadLeft, ARRAY_SIZE(P_PANE_TBL));
        mLayout.TPaneRegister(T_PANE_TBL, &LeftTitle, ARRAY_SIZE(T_PANE_TBL));

        DPadLeft->SetVisible(false);
        DPadRight->SetVisible(false);

        mHasLayoutLoaded = true;
    }

    return SUCCEEDED;
}

int dWMStarCoin_c::doDelete() {
    return mLayout.doDelete();
}

int dWMStarCoin_c::execute() {
    mStateMgr.executeState();
    if (mIsVisible) {
        mLayout.AnimePlay();
        mLayout.calc();
    }

    return SUCCEEDED;
}

int dWMStarCoin_c::draw() {
    if (mIsVisible) {
        mLayout.entry();
    }

    return SUCCEEDED;
}

void dWMStarCoin_c::show() {
    if (mStateMgr.getStateID() == &StateID_Hidden) {
        mStateMgr.changeState(StateID_ShowWait);
    }
}

void dWMStarCoin_c::showLeftArrow() {
    if (!mIsArrowVisibleL) {
        mIsArrowVisibleL = true;
        mLayout.AnimeStartSetup(SHOW_LEFT_ARROW, false);
        DPadLeft->SetVisible(true);
    }
}

void dWMStarCoin_c::showRightArrow() {
    if (!mIsArrowVisibleR) {
        mIsArrowVisibleR = true;
        mLayout.AnimeStartSetup(SHOW_RIGHT_ARROW, false);
        DPadRight->SetVisible(true);
    }
}

void dWMStarCoin_c::hideLeftArrow() {
    if (mIsArrowVisibleL) {
        mIsArrowVisibleL = false;
        mLayout.AnimeStartSetup(HIDE_LEFT_ARROW, false);
        DPadLeft->SetVisible(false);
    }
}

void dWMStarCoin_c::hideRightArrow() {
    if (mIsArrowVisibleR) {
        mIsArrowVisibleR = false;
        mLayout.AnimeStartSetup(HIDE_RIGHT_ARROW, false);
        DPadRight->SetVisible(false);
    }
}

void dWMStarCoin_c::setLeftArrowVisible(bool value) {
    (value) ? showLeftArrow() : hideLeftArrow();
}

void dWMStarCoin_c::setRightArrowVisible(bool value) {
    (value) ? showRightArrow() : hideRightArrow();
}


bool dWMStarCoin_c::canScrollLeft() const {
    return (mCurrSectionIdx > 0);
}
bool dWMStarCoin_c::canScrollRight() const {
    return (mCurrSectionIdx < (mAvailableSectionNum - 1));
}

void dWMStarCoin_c::loadInfo() {
    int unspentCoins = dKpLib::getUnspentCollectionCoin();
    int coins = dKpLib::getTotalCollectionCoin();

    dGameCom::LayoutDispNumberDigit(unspentCoins, UnspentCoinCount, false);
    dGameCom::LayoutDispNumberDigit(coins, TotalCoinCount, false);

    mCurrSection = -1;
    mCurrSectionIdx = -1;
    mAvailableSectionNum = 0;

    dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);
    int wantedSection = save->mWorldID;

    // Figure out which sections should be available
    for (int i = 0; i < dLevelInfo_c::s_info.sectionCount(); i++) {
        dLevelInfo_c::section_s *section = dLevelInfo_c::s_info.getSectionByIndex(i);

        bool haveLevels = false;
        for (int j = 0; j < section->mLevelNum; j++) {
            dLevelInfo_c::entry_s *l = &section->mLevels[j];
            if (l->mFlags & dLevelInfo_c::HAS_STAR_COINS) {
                if (save->isCourseDataFlag(l->mWorldNo, l->mLevelNo, 0x200)) {
                    haveLevels = true;
                    break;
                }
            }
        }

        if (haveLevels) {
            if (i == wantedSection) {
                mCurrSection = wantedSection;
                mCurrSectionIdx = mAvailableSectionNum;
            }
            mSectionIndices[mAvailableSectionNum++] = i;
        }
    }

    // If we didn't find the wanted one, use the first one available
    if (mCurrSectionIdx == -1) {
        mCurrSectionIdx = 0;
        mCurrSection = mSectionIndices[0];
    }
}

void dWMStarCoin_c::loadSectionInfo() {
    dLevelInfo_c::entry_s *visibleLevels[COLUMN_COUNT][ROW_COUNT];

    // Reset everything
    for (int i = 0; i < COLUMN_COUNT; i++) {
        for (int j = 0; j < SHINE_COUNT; j++) {
            Shine[i][j]->SetVisible(false);
        }

        for (int j = 0; j < ROW_COUNT; j++) {
            visibleLevels[i][j] = nullptr;
            LevelName[i][j]->SetVisible(false);

            for (int k = 0; k < 3; k++) {
                CoinOutline[i][j][k]->SetVisible(false);
                Coin[i][j][k]->SetVisible(false);
            }
        }
    }

    // Get everything we'll need
    dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);
    dLevelInfo_c *linfo = &dLevelInfo_c::s_info;

    dLevelInfo_c::entry_s *names[COLUMN_COUNT];
    for (int i = 0; i < COLUMN_COUNT; i++) {
        names[i] = linfo->searchByDisplayNum(mCurrSection, 100 + i);
    }

    bool useSubworlds = (COLUMN_COUNT > 1) && names[1];

    int currentPosition[COLUMN_COUNT];
    int currentColumn = 0; // Only incremented in single-subworld mode

    for (int i = 0; i < COLUMN_COUNT; i++) {
        currentPosition[i] = 0;
    }

    dLevelInfo_c::section_s *section = linfo->getSectionByIndex(mCurrSection);

    // EarnedCoins is calculated later
    int earnedCoins = 0;
    int earnableCoins = 0;

    for (int i = 0; i < section->mLevelNum; i++) {
        dLevelInfo_c::entry_s *level = &section->mLevels[i];

        // Only pay attention to real levels
        if (!(level->mFlags & dLevelInfo_c::HAS_STAR_COINS)) {
            continue;
        }

        earnableCoins += 3;

        // Is this level unlocked?
        if (!save->isCourseDataFlag(level->mWorldNo, level->mLevelNo, 0x200)) {
            continue;
        }

        // Well, let's give it a slot
        if (useSubworlds) {
            currentColumn = (level->mFlags & dLevelInfo_c::IN_SUB_WORLD) ? 1 : 0;
        } else {
            if (currentPosition[currentColumn] >= ROW_COUNT) {
                currentColumn++;
            }
        }

        visibleLevels[currentColumn][currentPosition[currentColumn]++] = level;
    }

    // If the first column is empty, move the second one over
    if (currentPosition[0] == 0 && useSubworlds) {
        for (int i = 0; i < currentPosition[1]; i++) {
            visibleLevels[0][i] = visibleLevels[1][i];
            visibleLevels[1][i] = nullptr;
        }

        names[0] = names[1];
        names[1] = nullptr;
    }

    // If the second column is empty, remove its name
    if (currentPosition[1] == 0 && useSubworlds) {
        names[1] = nullptr;
    }

    // Work out the names
    wchar_t buffer[64];
    const char *name = linfo->getNameForLevel(names[0]);
    mbstowcs(buffer, name, 64);

    LeftTitle->SetString(buffer, 0);

/*#ifdef FALLING_LEAF
    LeftTitle->SetVisible(false);
#endif*/

    if (names[1] != nullptr) {
        name = linfo->getNameForLevel(names[1]);
        mbstowcs(buffer, name, 64);

        RightTitle->SetString(buffer, 0);
    }

    RightTitle->SetVisible(names[1] != nullptr);

    // Load all level info
    for (int col = 0; col < COLUMN_COUNT; col++) {
        for (int row = 0; row < ROW_COUNT; row++) {
            dLevelInfo_c::entry_s *level = visibleLevels[col][row];
            if (!level) {
                continue;
            }

            u32 conds = save->getCourseDataFlag(level->mWorldNo, level->mLevelNo);

            if (!(row & 1)) {
                int shineID = row / 2;
                if (shineID < SHINE_COUNT) {
                    Shine[col][shineID]->SetVisible(true);
                }
            }

            // Figure out visible coins
            for (int coin = 0; coin < 3; coin++) {
                bool hasCoin = conds & (dMj2dGame_c::COIN1_COLLECTED << coin);
                CoinOutline[col][row][coin]->SetVisible(!hasCoin);

                if (hasCoin) {
                    Coin[col][row][coin]->SetVisible(true);
                    earnedCoins++;
                }
            }

            LevelName[col][row]->SetVisible(true);

            // Write the level name
            name = linfo->getNameForLevel(level);
            mbstowcs(buffer, name, 64);
            LevelName[col][row]->SetString(buffer, 0);
        }
    }

    // Write coin counters
    dGameCom::LayoutDispNumberDigit(earnedCoins, EarnedCoinCount, false);
    dGameCom::LayoutDispNumberDigit(earnableCoins, EarnedCoinMax, false);
}

void dWMStarCoin_c::initializeState_Hidden() { }

void dWMStarCoin_c::executeState_Hidden() { }

void dWMStarCoin_c::finalizeState_Hidden() { }

void dWMStarCoin_c::initializeState_ShowWait() {
    mIsVisible = true;
    loadInfo();
    mLayout.AnimeStartSetup(SHOW_ALL, false);
    mLayout.ReverseAnimeStartSetup(SHOW_SECTION, false);
    mLayout.ReverseAnimeStartSetup(SHOW_LEFT_ARROW, false);
    mLayout.ReverseAnimeStartSetup(SHOW_RIGHT_ARROW, false);
}

void dWMStarCoin_c::executeState_ShowWait() {
    if (!mLayout.isAnime(SHOW_ALL)) {
        mStateMgr.changeState(StateID_ShowSectionWait);
    }
}

void dWMStarCoin_c::finalizeState_ShowWait() { }

void dWMStarCoin_c::initializeState_ShowSectionWait() {
    loadSectionInfo();
    mLayout.AnimeStartSetup(SHOW_SECTION, false);

    if (canScrollLeft()) {
        showLeftArrow();
    }

    if (canScrollRight()) {
        showRightArrow();
    }
}

void dWMStarCoin_c::executeState_ShowSectionWait() {
    if (!mLayout.isAnime(SHOW_SECTION)) {
        mStateMgr.changeState(StateID_Wait);
    }
}

void dWMStarCoin_c::finalizeState_ShowSectionWait() { }

void dWMStarCoin_c::initializeState_Wait() { }

void dWMStarCoin_c::executeState_Wait() {
    int pressed = dGameKey_c::m_instance->mRemocon[0]->mTriggeredButtons;

    if (pressed & WPAD_BUTTON_1) {
        SndAudioMgr::sInstance->startSystemSe(SE_SYS_DIALOGUE_OUT_AUTO, 1);
        mDoExit = true;
        mStateMgr.changeState(StateID_HideSectionWait);
        return;
    }
    
    if ((pressed & WPAD_BUTTON_UP) && canScrollLeft()) {
        mCurrSection = mSectionIndices[--mCurrSectionIdx];
        mDoExit = false;
        mStateMgr.changeState(StateID_HideSectionWait);
        return;
    }
    
    if ((pressed & WPAD_BUTTON_DOWN) && canScrollRight()) {
        mCurrSection = mSectionIndices[++mCurrSectionIdx];
        mDoExit = false;
        mStateMgr.changeState(StateID_HideSectionWait);
    }
}

void dWMStarCoin_c::finalizeState_Wait() { }

void dWMStarCoin_c::initializeState_HideSectionWait() {
    mLayout.AnimeStartSetup(HIDE_SECTION, false);
    if (mDoExit) {
        hideLeftArrow();
        hideRightArrow();
    } else {
        SndAudioMgr::sInstance->startSystemSe(SE_SYS_PAGE, 1);
        setLeftArrowVisible(canScrollLeft());
        setRightArrowVisible(canScrollRight());
    }
}

void dWMStarCoin_c::executeState_HideSectionWait() {
    if (!mLayout.isAnime(HIDE_SECTION)) {
        mStateMgr.changeState((mDoExit) ? StateID_HideWait : StateID_ShowSectionWait);
    }
}

void dWMStarCoin_c::finalizeState_HideSectionWait() { }

void dWMStarCoin_c::initializeState_HideWait() {
    mLayout.AnimeStartSetup(SHOW_ALL, true);
    mLayout.getAnmGroup(SHOW_ALL).mFrameCtrl.mFlags = m2d::FrameCtrl_c::REVERSE | m2d::FrameCtrl_c::NO_LOOP;
}

void dWMStarCoin_c::executeState_HideWait() {
    if (!mLayout.isAnime(SHOW_ALL)) {
        mStateMgr.changeState(StateID_Hidden);
    }
}

void dWMStarCoin_c::finalizeState_HideWait() {
    mIsVisible = false;
}
#endif
