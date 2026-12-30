#pragma once
#include <kamek.h>
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_kp_hud.hpp>
#include <propelparts/bases/d_kp_lib.hpp>
#include <game/bases/d_a_player_manager.hpp>
#include <game/bases/d_game_com.hpp>
#include <game/bases/d_game_key.hpp>
#include <game/bases/d_info.hpp>
#include <game/bases/d_save_mng.hpp>
#include <constants/message_list.h>

dWMHud_c *dWMHud_c::m_instance = nullptr;

dWMHud_c *dWMHud_c_classInit() {
    dWMHud_c *c = new dWMHud_c;
    dWMHud_c::m_instance = c;
    return c;
}

// Replace WM_DANCE_PAKKUN actor
kmWritePointer(0x80982844, &dWMHud_c_classInit);

dWMHud_c::dWMHud_c() {
    mHasLayoutLoaded = false;
    mCurrController = -1;
    mIsFooterVisible = false;
}

int dWMHud_c::create() {
    static const char *AnmNameTbl[] = {
        "MapHUD_ShowMain.brlan",
        "MapHUD_ShowHeader.brlan",
        "MapHUD_HideAll.brlan",
        "MapHUD_UnhideAll.brlan"
    };

    static const char *GROUP_NAME_DT[] = {
        "G_Lives",
        "G_Header",
        "G_Footer",
        "G_Hideables",
        "G_Hideables"
    };

    static const int ANIME_INDEX_TBL[] = {
        0,
        1,
        0,
        2,
        3
    };

    static const char *N_PANE_TBL[] = {
        "N_IconPos1P_00", "N_IconPos2P_00",
        "N_IconPos3P_00", "N_IconPos4P_00"
    };

    static const char *P_PANE_TBL[] = {
        "Header_Centre", "Header_Right", "Footer",
        "NormalExitFlag", "SecretExitFlag",
        "StarCoinOff0", "StarCoinOff1", "StarCoinOff2",
        "StarCoinOn0", "StarCoinOn1", "StarCoinOn2",
        "P_marioFace_00", "P_luigiFace_00",
        "P_BkinoFace_00", "P_YkinoFace_00",
        "Star0", "Star1", "Star2"
    };

    static const char *T_PANE_TBL[] = {
        "LevelName", "LevelNameS",
        "LevelNumber", "LevelNumberS",
        "WorldName", "WorldNameS",
        "StarCoinCounter",
        "T_lifeNumber_00", "T_lifeNumber_01",
        "T_lifeNumber_02", "T_lifeNumber_03",
        "ItemsButtonInfo"
    };

    static const char *T_PANE_NAME_TBL[] = {
        "MenuButtonInfo",
        "ItemsButtonInfo"
    };

    static const int MESSAGE_DATA_TBL[] = {
        12,
        15
    };

    if (!mHasLayoutLoaded) {
        if (!mLayout.ReadResource("mapHUD.arc", false)) {
            return NOT_READY;
        }

        mLayout.build("maphud.brlyt", nullptr);

        // Layout is built for widescreen so we need
        // to manually adjust for that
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

        mLayout.AnimeStartSetup(SHOW_LIVES, false);
        mLayout.ReverseAnimeStartSetup(SHOW_FOOTER, false);
        mLayout.ReverseAnimeStartSetup(SHOW_HEADER, false);
        mLayout.ReverseAnimeStartSetup(HIDE_ALL, false);

        mLayout.TPaneNameRegister(T_PANE_NAME_TBL, MESSAGE_DATA_TBL, BMG_CATEGORY_COURSE_SELECT_GUIDE, ARRAY_SIZE(MESSAGE_DATA_TBL));
        mLayout.NPaneRegister(N_PANE_TBL, &N_IconPosXP_00[0], ARRAY_SIZE(N_PANE_TBL));
        mLayout.PPaneRegister(P_PANE_TBL, &Header_Centre, ARRAY_SIZE(P_PANE_TBL));
        mLayout.TPaneRegister(T_PANE_TBL, &LevelName, ARRAY_SIZE(T_PANE_TBL));

        mHeaderColor.setTexMap(Header_Right->GetMaterial()->GetTexMapAry());
        mHeaderColor.copyTexMap(Header_Centre->GetMaterial()->GetTexMapAry());
        mFooterColor.setTexMap(Footer->GetMaterial()->GetTexMapAry());

        mHasLayoutLoaded = true;
        mLayout.mDrawOrder = 0;

        mDispHeader = false;
        mDispFooter = false;

        loadFooterInfo();
        setupLives();
        mSetCoinNum = true;
    }

    return SUCCEEDED;
}


void dWMHud_c::loadInitially() {
    if (mAfterInitialLoad) {
        return;
    }

    mAfterInitialLoad = true;

    dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);
    mDispFooter = (save->mWorldName[0] != 0) && (save->mHudHue != 2000);

    if (!dScKoopatlas_c::m_instance->mPathManager.mIsMoving) {
        enteredNode();
    }
}


int dWMHud_c::doDelete() {
    dWMHud_c::m_instance = nullptr;
    return mLayout.doDelete();
}


int dWMHud_c::execute() {
    if (!mHasLayoutLoaded) {
        return SUCCEEDED;
    }

    if (mDispHeader && (!mLayout.isAnime(SHOW_HEADER))) {
        mDispHeader = false;
        loadHeaderInfo();
        playShowAnim(SHOW_HEADER);
    }

    if (mDispFooter && (!mLayout.isAnime(SHOW_FOOTER))) {
        mDispFooter = false;
        mIsFooterVisible = true;
        loadFooterInfo();
        playShowAnim(SHOW_FOOTER);
    }

    if (mSetRest) {
        setupLives();
    }

    if (mSetCoinNum) {
        int coinCount = dKpLib::getUnspentCollectionCoin();
        dGameCom::LayoutDispNumber(coinCount, 3, StarCoinCounter, false);
        mSetCoinNum = false;
    }

    controllerConnectCheck();

    mLayout.AnimePlay();
    mLayout.calc();
    return SUCCEEDED;
}

int dWMHud_c::draw() {
    if (mHasLayoutLoaded) {
        mLayout.entry();
    }

    return SUCCEEDED;
}


void dWMHud_c::hideAll() {
    if (!mLayout.isAnime(HIDE_ALL)) {
        mLayout.AnimeStartSetup(HIDE_ALL, false);
    }

    mLayout.getAnmGroup(HIDE_ALL).mFrameCtrl.mFlags = m2d::FrameCtrl_c::NO_LOOP;
}

void dWMHud_c::unhideAll() {
    if (!mLayout.isAnime(HIDE_ALL)) {
        mLayout.AnimeStartSetup(HIDE_ALL, true);
    }

    mLayout.getAnmGroup(HIDE_ALL).mFrameCtrl.mFlags = m2d::FrameCtrl_c::NO_LOOP | m2d::FrameCtrl_c::REVERSE;
}




void dWMHud_c::playShowAnim(int animID) {
    if (!mHasLayoutLoaded) {
        return;
    }

    mLayout.AnimeStartSetup(animID, false);
}

void dWMHud_c::playHideAnim(int animID) {
    if (!mHasLayoutLoaded) {
        return;
    }

    if (!mLayout.isAnime(animID)) {
        mLayout.AnimeStartSetup(animID, true);
    }

    mLayout.getAnmGroup(animID).mFrameCtrl.mFlags = m2d::FrameCtrl_c::NO_LOOP | m2d::FrameCtrl_c::REVERSE;
    if (animID == SHOW_FOOTER) {
        mIsFooterVisible = false;
    }
}


void dWMHud_c::loadHeaderInfo() {
    dLevelInfo_c *levelInfo = &dLevelInfo_c::s_info;

    int world = mpHeaderNode->mLevelNo[0] - 1;
    int level = mpHeaderNode->mLevelNo[1] - 1;
    dLevelInfo_c::entry_s *infEntry = levelInfo->searchBySlot(world, level);

    dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);
    mHeaderColor.setColorHSL(save->mHudHue % 1000, save->mHudSat, save->mHudLight);

    // Show some dummy info
    if (infEntry == nullptr) {
        LevelName->SetString(L"Unknown Level Name!", 0);
        LevelNameS->SetString(L"Unknown Level Name!", 0);

        char buffer[16];
        wchar_t levelID[16];
        sprintf(buffer, "%02d-%02d", world + 1, level + 1);
        mbstowcs(levelID, buffer, 16);

        LevelNumber->SetString(levelID, 0);
        LevelNumberS->SetString(levelID, 0);
        return;
    }

    // LEVEL NAME
    wchar_t convLevelName[100];
    const char *levelName = levelInfo->getNameForLevel(infEntry);
    mbstowcs(convLevelName, levelName, 100);

    LevelName->SetString(convLevelName, 0);
    LevelNameS->SetString(convLevelName, 0);

    // LEVEL NUMBER
    wchar_t levelID[16];
    dKpLib::getNewerStyleCourseID(infEntry->mDisplayWorld, infEntry->mDisplayLevel, levelID);

    LevelNumber->SetString(levelID, 0);

    // Make PictureFont icons shadowed
    // TODO: Use BMG string with a dummy tag to make it
    // (maybe) automatically apply the shadow effect
    int sidx = 0;
    while (levelID[sidx]) {
        if (levelID[sidx] == 11) {
            levelID[sidx + 1] = 0x200 | (levelID[sidx + 1] & 0xFF);
            sidx += 2;
        }

        sidx++;
    }

    LevelNumberS->SetString(levelID, 0);

    // Figure out the length of the Level ID
    // to offset the goal flags and Star Coins
    nw4r::ut::WideTextWriter textWriter;
    nw4r::lyt::Size size = LevelNumber->GetFontSize();

    textWriter.SetFont(*LevelNumber->GetFont());
    textWriter.SetFontSize(size.width, size.height);
    textWriter.SetLineSpace(LevelNumber->GetLineSpace());
    textWriter.SetCharSpace(LevelNumber->GetCharSpace());
    if (LevelNumber->GetTagProcessor() != nullptr) {
        textWriter.SetTagProcessor(LevelNumber->GetTagProcessor());
    }

    float currentPos = textWriter.CalcStringWidth(levelID, wcslen(levelID));
    currentPos += LevelNumber->GetTranslate().x + 12.0f;

    // GOAL FLAGS
    u32 conds = dSaveMng_c::m_instance->getSaveGame(-1)->getCourseDataFlag(world, level);
    int normalState = HIDDEN;
    int secretState = HIDDEN;

    if ((conds & dMj2dGame_c::GOAL_MASK) && (infEntry->mFlags & dLevelInfo_c::GOAL_NORMAL) == 0x30) {
        // If this level has two exits and one of them is already collected,
        // then show the faded flags
        normalState = FADED;
        secretState = FADED;
    }

    if ((conds & dMj2dGame_c::GOAL_NORMAL) && (infEntry->mFlags & dLevelInfo_c::GOAL_NORMAL)) {
        normalState = VISIBLE;
    }

    if ((conds & dMj2dGame_c::GOAL_SECRET) && (infEntry->mFlags & dLevelInfo_c::GOAL_SECRET)) {
        secretState = VISIBLE;
    }

    NormalExitFlag->SetSRTElement(0, currentPos);
    NormalExitFlag->SetAlpha((normalState == 2) ? 80 : 255);
    NormalExitFlag->SetVisible(normalState > 0);
    if (normalState > 0) {
        currentPos += NormalExitFlag->GetSize().width;
    }

    SecretExitFlag->SetSRTElement(0, currentPos);
    SecretExitFlag->SetAlpha((secretState == 2) ? 80 : 255);
    SecretExitFlag->SetVisible(secretState > 0);
    if (secretState > 0) {
        currentPos += SecretExitFlag->GetSize().width;
    }

    // STAR COINS
    bool haveSC = (infEntry->mFlags & dLevelInfo_c::HAS_STAR_COINS);

    for (int i = 0; i < 3; i++) {
        StarCoinOff[i]->SetVisible(haveSC);

        if (conds & (dMj2dGame_c::COIN1_COLLECTED << i)) {
            // Star coin is collected and saved
            StarCoinOn[i]->SetVisible(true);
        } else if (dInfo_c::m_instance->mCyuukan.mCoinCollection[i] != PLAYER_COUNT) {
            // Star coin is collected before a checkpoint
            StarCoinOn[i]->SetVisible(true);
            StarCoinOn[i]->SetAlpha(100);
        } else {
            // Not collected
            StarCoinOn[i]->SetVisible(false);
        }

        // Fixes a visual issue where the outlines can be
        // seen during show/hide animations
        StarCoinOff[i]->SetAlpha((StarCoinOn[i]->IsVisible() ? 0 : 255));

        if (haveSC) {
            StarCoinOff[i]->SetSRTElement(0, currentPos);
            currentPos += StarCoinOff[i]->GetSize().width + 4.0f;
        }
    }

    // Figure out the width of the level's name
    size = LevelName->GetFontSize();
    textWriter.SetFont(*LevelName->GetFont());
    textWriter.SetFontSize(size.width, size.height);
    textWriter.SetLineSpace(LevelName->GetLineSpace());
    textWriter.SetCharSpace(LevelName->GetCharSpace());
    if (LevelName->GetTagProcessor() != nullptr) {
        textWriter.SetTagProcessor(LevelName->GetTagProcessor());
    }

    float width = textWriter.CalcStringWidth(convLevelName, wcslen(convLevelName));
    float totalWidth = width + LevelName->GetTranslate().x - 20.0f;
    if (totalWidth < currentPos) {
        totalWidth = currentPos;
    }

    Header_Centre->SetSRTElement(8, totalWidth);
    Header_Right->SetSRTElement(0, totalWidth);
}


void dWMHud_c::loadFooterInfo() {
    dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);

    wchar_t convWorldName[32];
    mbstowcs(convWorldName, save->mWorldName, 32);

    WorldName->SetString(convWorldName, 0);
    WorldNameS->SetString(convWorldName, 0);

    WorldName->SetVtxColor(0, save->mHudTextColors[0]);
    WorldName->SetVtxColor(2, save->mHudTextColors[1]);

    mFooterColor.setColorHSL(save->mHudHue % 1000, save->mHudSat, save->mHudLight);

    // Figure out if stars are needed
    // Star 0: World is complete
    // Star 1: All exits complete
    // Star 2: All Star Coins obtained
    
    bool starVisible[3];
    starVisible[0] = false;

    dLevelInfo_c *linfo = &dLevelInfo_c::s_info;
    dLevelInfo_c::entry_s *lastLevel = linfo->searchByDisplayNum(save->mWorldID, dKpLib::sc_lastCourse[save->mWorldID]);
    if (lastLevel != nullptr) {
        starVisible[0] = save->isCourseDataFlag(lastLevel->mWorldNo, lastLevel->mLevelNo, dMj2dGame_c::GOAL_NORMAL);
    }

    // Now calculate the other two
    starVisible[1] = true;
    starVisible[2] = true;

    dLevelInfo_c::section_s *sect = linfo->getSectionByIndex(save->mWorldID);

    for (int i = 0; i < sect->mLevelNum; i++) {
        dLevelInfo_c::entry_s *entry = &sect->mLevels[i];

        if (entry->mFlags & dLevelInfo_c::HAS_STAR_COINS) {
            u32 conds = save->getCourseDataFlag(entry->mWorldNo, entry->mLevelNo);
            bool noGoalNormal = ((entry->mFlags & dLevelInfo_c::GOAL_NORMAL) && !(conds & dMj2dGame_c::GOAL_NORMAL));
            bool noGoalSecret = ((entry->mFlags & dLevelInfo_c::GOAL_SECRET) && !(conds & dMj2dGame_c::GOAL_SECRET));
    
            if (noGoalNormal || noGoalSecret) {
                starVisible[1] = false;
            }

            if ((conds & dMj2dGame_c::COIN_MASK) != dMj2dGame_c::COIN_MASK) {
                starVisible[2] = false;
            }
        }
    }

    // Hide stars for the unused "Cutland" map
    if (save->mWorldID == 15) {
        starVisible[0] = false;
        starVisible[1] = false;
        starVisible[2] = false;
    }

    // Now offset the world name to make room for stars
    float startX = Star[0]->GetTranslate().x;
    for (int i = 0; i < 3; i++) {
        Star[i]->SetVisible(starVisible[i]);
        Star[i]->SetSRTElement(0, startX);
        if (starVisible[i]) {
            startX += Star[i]->GetSize().width + 4.0f;
        }
    }

    WorldName->SetSRTElement(0, startX + 4.0f);
    WorldNameS->SetSRTElement(0, startX + 6.0f);
}



void dWMHud_c::enteredNode(dKPNode_s *node) {
    if (node == nullptr) {
        node = dScKoopatlas_c::m_instance->mPathManager.mpCurrNode;
    }

    if ((node->mNodeType == dKPNode_s::LEVEL) && mAfterInitialLoad) {
        mDispHeader = true;
        mpHeaderNode = node;
    }
}

void dWMHud_c::leftNode() {
    // Not hidden
    if (mLayout.getAnmGroup(SHOW_HEADER).mFrameCtrl.mCurrFrame > 0.1f) {
        bool isReverse = mLayout.getAnmGroup(SHOW_HEADER).mFrameCtrl.mFlags & m2d::FrameCtrl_c::REVERSE;
        if ((mLayout.isAnime(SHOW_HEADER) && !isReverse) || (!mLayout.isAnime(SHOW_HEADER))) {
            // Currently being shown, OR fully shown already
            playHideAnim(SHOW_HEADER);
        }
    }
}


void dWMHud_c::hideFooter() {
    if (mIsFooterVisible) {
        playHideAnim(SHOW_FOOTER);
    }
}

void dWMHud_c::showFooter() {
    if (!mAfterInitialLoad) {
        return;
    }

    mDispFooter = true;
    if (mIsFooterVisible) {
        playHideAnim(SHOW_FOOTER);
    }
}


void dWMHud_c::setupLives() {
    static const PLAYER_TYPE_e sc_playerType[] = {PLAYER_MARIO, PLAYER_LUIGI, PLAYER_BLUE_TOAD, PLAYER_YELLOW_TOAD};

    P_marioFace_00->SetVisible(false);
    P_luigiFace_00->SetVisible(false);
    P_BkinoFace_00->SetVisible(false);
    P_YkinoFace_00->SetVisible(false);

    int playerCount = 0;

    for (int i = 0; i < 4; i++) {
        int plyIdx = daPyMng_c::getPlayerIndex(sc_playerType[i]);
        int lives = daPyMng_c::mRest[plyIdx];
        dGameCom::LayoutDispNumber(lives, 2, T_lifeNumber[plyIdx], true);

        if (dGameCom::PlayerEnterCheck(plyIdx)) {
            playerCount++;

            nw4r::lyt::Pane *facePane = (&P_marioFace_00)[sc_playerType[i]];
            facePane->SetTranslate(N_IconPosXP_00[playerCount - 1]->GetTranslate());
            facePane->SetVisible(true);
        }
    }

    // Hide the life boxes and only show the relevant one
    for (int i = 0; i < 4; i++) {
        N_IconPosXP_00[i]->SetVisible(false);
    }

    N_IconPosXP_00[playerCount - 1]->SetVisible(true);
    mSetRest = false;
}

void dWMHud_c::controllerConnectCheck() {
    int type = dGameKey_c::m_instance->mRemocon[0]->mAttachedExtension;
    if (type != mCurrController) {
        mCurrController = type;
        dInfo_c::m_instance->mExtensionAttached = type;

        ItemsButtonInfo->setMessage(dMessage_c::getMesRes(), BMG_CATEGORY_COURSE_SELECT_GUIDE, MSG_CS_ITEMS, 0);
    }
}
#endif
