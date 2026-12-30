#include <kamek.h>
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_s_koopatlas.hpp>
#include <propelparts/bases/d_kp_lib.hpp>
#include <propelparts/bases/d_yes_no_lib.hpp>
#include <propelparts/constants/koopatlas_constants.h>
#include <propelparts/constants/message_list.h>

#include <game/bases/d_3d.hpp>
#include <game/bases/d_a_player_manager.hpp>
#include <game/bases/d_audio.hpp>
#include <game/bases/d_effectmanager.hpp>
#include <game/bases/d_fader.hpp>
#include <game/bases/d_game_com.hpp>
#include <game/bases/d_game_key.hpp>
#include <game/bases/d_graph.hpp>
#include <game/bases/d_info.hpp>
#include <game/bases/d_nand_thread.hpp>
#include <game/bases/d_res_mng.hpp>
#include <game/bases/d_s_restart_crsin.hpp>
#include <game/bases/d_s_stage.hpp>
#include <game/bases/d_save_mng.hpp>
#include <game/bases/d_WarningManager.hpp>
#include <game/mLib/m_pad.hpp>
#include <game/snd/snd_scene_manager.hpp>
#include <lib/egg/gfxe/eggStateGX.h>
#include <constants/sound_list.h>

void LoadLyt3DScene(void *);

dScKoopatlas_c *dScKoopatlas_c::m_instance = nullptr;

const char *dScKoopatlas_c::sc_mapPaths[64];

int dScKoopatlas_c::sc_mapPathNum = 0;

dScKoopatlas_c *dScKoopatlas_c_classInit() {
    dScKoopatlas_c *c = new dScKoopatlas_c;
    dScKoopatlas_c::m_instance = c;
    return c;
}

// Replace WORLD_MAP actor
kmWritePointer(0x8098DCF0, &dScKoopatlas_c_classInit);

// Reset m_exitMode after a Game Over
kmBranchDefCpp(0x809216EC, NULL, bool, bool ret) {
    dScStage_c::m_exitMode = dScStage_c::EXIT_CLEAR;
    return ret;
}

// Fix crash when equipping stars
kmWriteNop(0x807B0110);

// Always use the "Stage" style of player star effects
kmWrite32(0x800D52F0, 0x41820010);

// Remove dScStage_c::setNextScene behavior(s) specific to the WORLD_MAP scene
kmWrite16(0x8010252A, 0xFFFF);

// Reset these in dGameCom::initGame()
kmBranchDefCpp(0x800B2FF0, NULL, void) {
    dKpLib::resetCourseData();
    dKpLib::resetUnlockData();
}

// Prevent retail music system from playing anything
// (This fixes a few edge-case bugs)
kmWrite32(0x800696CC, 0x38600020);

STATE_DEFINE(dScKoopatlas_c, KeyWait);
STATE_DEFINE(dScKoopatlas_c, CourseSelectMenu);
STATE_DEFINE(dScKoopatlas_c, TitleConfirmOpenWait);
STATE_DEFINE(dScKoopatlas_c, TitleConfirmSelect);
STATE_DEFINE(dScKoopatlas_c, TitleConfirmHitWait);
STATE_DEFINE(dScKoopatlas_c, PlayerChangeWait);
STATE_DEFINE(dScKoopatlas_c, EasyPairingWait);
STATE_DEFINE(dScKoopatlas_c, StockItemWait);
STATE_DEFINE(dScKoopatlas_c, ContinueWait);
STATE_DEFINE(dScKoopatlas_c, ShopWait);
STATE_DEFINE(dScKoopatlas_c, CoinsWait);
STATE_DEFINE(dScKoopatlas_c, CompletionMsg);
STATE_DEFINE(dScKoopatlas_c, CompletionMsgHideWait);
STATE_DEFINE(dScKoopatlas_c, SaveWindowOpen);
STATE_DEFINE(dScKoopatlas_c, SaveSelect);
STATE_DEFINE(dScKoopatlas_c, SaveWindowClose);
STATE_DEFINE(dScKoopatlas_c, SaveDo);
STATE_DEFINE(dScKoopatlas_c, SaveEndWindow);
STATE_DEFINE(dScKoopatlas_c, SaveEndCloseWait);
STATE_DEFINE(dScKoopatlas_c, SaveError);
STATE_DEFINE(dScKoopatlas_c, NextSceneWait);

sPhase_c::METHOD_RESULT_e KpInit_LoadAudioRes(void *);
sPhase_c::METHOD_RESULT_e WmInit_SetEffectRes(void *); // Taken from retail sPhase sequence
sPhase_c::METHOD_RESULT_e KpInit_SetRes(void *);
sPhase_c::METHOD_RESULT_e KpInit_SyncRes(void *);
sPhase_c::METHOD_RESULT_e KpInit_SetMapListRes(void *);
sPhase_c::METHOD_RESULT_e KpInit_SetMapRes(void *);
sPhase_c::METHOD_RESULT_e KpInit_LytCreateChk(void *);
sPhase_c::METHOD_RESULT_e KpInit_ActorCreate(void *);
sPhase_c::METHOD_RESULT_e KpInit_ActorCreateChk(void *);

sPhase_c::phaseMethod *sc_phaseMethod[] = {
    KpInit_LoadAudioRes,
    WmInit_SetEffectRes,
    KpInit_SetRes,
    KpInit_SyncRes,
    KpInit_SetMapListRes,
    KpInit_SetMapRes,
    KpInit_LytCreateChk,
    KpInit_ActorCreate,
    KpInit_ActorCreateChk
};

dScKoopatlas_c::dScKoopatlas_c() : mInitPhase(sc_phaseMethod, ARRAY_SIZE(sc_phaseMethod)), mStateMgr(*this, StateID_KeyWait) {
    mpPhase = &mInitPhase;
}

sPhase_c::METHOD_RESULT_e KpInit_LoadAudioRes(void *ptr) {
    SpammyReport("KpInit_LoadSceneSnd called\n");
    dAudio::loadSceneSnd();
    return (dKPMusic::loadInfo()) ? sPhase_c::OK : sPhase_c::WAIT;
}

sPhase_c::METHOD_RESULT_e KpInit_SetRes(void *ptr) {
    SpammyReport("KpInit_SetRes called\n");
    dResMng_c::m_instance->setRes("WorldMap", "SI_kinoko", nullptr);
    dResMng_c::m_instance->setRes("WorldMap", "SI_fireflower", nullptr);
    dResMng_c::m_instance->setRes("WorldMap", "SI_iceflower", nullptr);
    dResMng_c::m_instance->setRes("WorldMap", "SI_penguin", nullptr);
    dResMng_c::m_instance->setRes("WorldMap", "SI_propeller", nullptr);
    dResMng_c::m_instance->setRes("WorldMap", "SI_star", nullptr);
    dResMng_c::m_instance->setRes("Maps", "SI_hammer", nullptr);

    dResMng_c::m_instance->setRes("WorldMap", "cobCourse", nullptr);
    dResMng_c::m_instance->setRes("WorldMap", "lakitu", nullptr);
    dResMng_c::m_instance->setRes("WorldMap", "StarRing", nullptr);
    return sPhase_c::OK;
}

sPhase_c::METHOD_RESULT_e KpInit_SyncRes(void *ptr) {
    SpammyReport("KpInit_SyncRes called\n");
    if (dResMng_c::m_instance->syncAllRes() || !dAudio::isLoadedSceneSnd()) {
        SpammyReport("Waiting on resources...\n");
        return sPhase_c::WAIT;
    }

    SpammyReport("Loaded resources!\n");
    return sPhase_c::OK;
}

sPhase_c::METHOD_RESULT_e KpInit_SetMapListRes(void *ptr) {
    SpammyReport("KpInit_SetMapListRes called\n");

    dScKoopatlas_c *wm = (dScKoopatlas_c*)ptr;
    if (!wm->mListLoader.request("/Maps/List.txt", 0, nullptr)) {
        SpammyReport("Waiting for List.txt to load...\n");
        return sPhase_c::WAIT;
    }

    SpammyReport("Map list loaded!\n");
    
    // Prepare a stream reader to get our maps
    nw4r::ut::CharStrmReader reader(&nw4r::ut::CharStrmReader::ReadNextCharUTF8);
    void *buffer = wm->mListLoader.getBuffer();
    reader.Set((const char *)buffer);

    wm->parseMapList(&reader, (void*)((u32)buffer + wm->mListLoader.getSize()));

    // Unload the map list
    wm->mListLoader.freeResouce();
    return sPhase_c::OK;
}

sPhase_c::METHOD_RESULT_e KpInit_SetMapRes(void *ptr) {
    SpammyReport("KpInit_SetMapRes called\n");

    dScKoopatlas_c *wm = (dScKoopatlas_c*)ptr;

    if (wm->mpMapPath == nullptr) {
        wm->mpMapPath = wm->getMapNameForIndex(wm->mCurrMapID);
        if (wm->mpMapPath == nullptr) {
            wm->mpMapPath = wm->getMapNameForIndex(0);
        }

        wm->mIsWarpZone = !strcmp(wm->mpMapPath, "/Maps/WSEL.kpbin");
        OSReport("Loading map: %s\n", wm->mpMapPath);
    }

    return (wm->mMapData.load(wm->mpMapPath)) ? sPhase_c::OK : sPhase_c::WAIT;
}

sPhase_c::METHOD_RESULT_e KpInit_LytCreateChk(void *ptr) {
    SpammyReport("KpInit_LytCreateChk called\n");
    dScKoopatlas_c *wm = (dScKoopatlas_c*)ptr;

    bool success = true;
    success &= wm->mpCourseSelectMenu->mHasLayoutLoaded;
    success &= wm->mpSelectCursor->mHasLoadedLayout;
    success &= wm->mpNumberPeopleChange->mHasLayoutLoaded;
    success &= wm->mpYesNoWindow->getLayoutLoaded();
    success &= wm->mpContinue->mHasLayoutLoaded;
    success &= wm->mpStockItem->mHasLayoutLoaded;
    success &= wm->mpStockItemShadow->mHasLayoutLoaded;
    success &= wm->mpEasyPairing->mHasLayoutLoaded;

    return (success) ? sPhase_c::OK : sPhase_c::WAIT;
}

sPhase_c::METHOD_RESULT_e KpInit_ActorCreate(void *ptr) {
    SpammyReport("KpInit_ActorCreate called\n");
    dScKoopatlas_c *wm = (dScKoopatlas_c*)ptr;

    // Layout players
    for (int i = 0; i < PLAYER_COUNT; i++) {
        SpammyReport("WM_2D_PLAYER %d\n", i);
        da2DPlayer_c *ply = (da2DPlayer_c*)fBase_c::createChild(fProfile::WM_2D_PLAYER, wm, i, 2);
        wm->mpStockItem->mpPlayers[i] = ply;
        wm->mpNumberPeopleChange->mpPlayers[i] = ply;
    }

    // Powerup items for StockItem
    for (int i = 0; i < 7; i++) {
        SpammyReport("WM_ITEM %d\n", i);
        void *item = fBase_c::createChild(fProfile::WM_ITEM, wm, i, 2);
        wm->mpStockItem->mpItems[i] = item;
    }

    // Need a player before we can set up paths
    SpammyReport("WM_PLAYER\n");
    wm->mpPlayer = (daWMPlayer_c*)fBase_c::createChild(fProfile::WM_PLAYER, wm, 0, 2);

    // Since we've got all the resources, set up the path data too
    SpammyReport("Preparing path manager\n");
    wm->mPathManager.setup();

    // Put the player into position
    dKPNode_s *node = wm->mPathManager.mpCurrNode;
    wm->mpPlayer->mPos.x = node->mPosX;
    wm->mpPlayer->mPos.y = -node->mPosY;

    SpammyReport("WM_MAP\n");
    wm->mpMap = (dWMMap_c*)fBase_c::createChild(fProfile::WM_MAP, wm, 0, 0);

    SpammyReport("World Map HUD (WM_DANCE_PAKKUN)\n");
    wm->mpHud = (dWMHud_c*)fBase_c::createChild(fProfile::WM_DANCE_PAKKUN, wm, 0, 0);

    SpammyReport("Shop Menu (WM_TOGEZO)\n");
    wm->mpShop = (dWMShop_c*)fBase_c::createChild(fProfile::WM_TOGEZO, wm, 0, 2);

    SpammyReport("Star Coins Menu (WM_GHOST)\n");
    wm->mpStarCoins = (dWMStarCoin_c*)fBase_c::createChild(fProfile::WM_GHOST, wm, 0, 0);

    SpammyReport("Done creating actors\n");
    return sPhase_c::OK;
}

sPhase_c::METHOD_RESULT_e KpInit_ActorCreateChk(void *ptr) {
    SpammyReport("KpInit_ActorCreateChk called\n");
    dScKoopatlas_c *wm = (dScKoopatlas_c*)ptr;

    if (wm->checkChildProcessCreateState()) {
        SpammyReport("Waiting on child processes...\n");
        return sPhase_c::WAIT;
    }

    SpammyReport("All done, phase complete!\n");
    return sPhase_c::OK;
}


int dScKoopatlas_c::create() {
    OSReport("KP scene param: %08x\n", mParam);
    SpammyReport("create() called\n");

    // These were formerly called by the File Selection screen
    if (dScene_c::m_oldScene == fProfile::GAME_SETUP) {
        dKpLib::resetCourseData();
        dKpLib::resetUnlockData();

        // Helper
        mIsLoadFromGameSetup = true;
    }

    SpammyReport("Preparing scene 0 lighting\n");
    initLightScene();

    SpammyReport("Preparing scene 1 lighting\n");
    LoadLyt3DScene(nullptr); // Stolen from GAME_SETUP

    SpammyReport("Setting active players\n");
    for (int i = 0; i < 4; i++) {
        bool isEntry = dGameCom::PlayerEnterCheck(i);
        daPyMng_c::mPlayerEntry[i] = isEntry ? 1 : 0;
        if (!isEntry) {
            daPyMng_c::mCreateItem[i] = 0;
        }
    }

    SpammyReport("SELECT_CURSOR\n");
    mpSelectCursor = (dSelectCursor_c*)fBase_c::createChild(fProfile::SELECT_CURSOR, this, 0, 0);

    SpammyReport("COURSE_SELECT_MENU\n");
    mpCourseSelectMenu = (dCourseSelectMenu_c*)fBase_c::createChild(fProfile::COURSE_SELECT_MENU, this, 0, 0);

    SpammyReport("YES_NO_WINDOW\n");
    mpYesNoWindow = (dYesNoWindow_c*)fBase_c::createChild(fProfile::YES_NO_WINDOW, this, 0, 0);

    SpammyReport("NUMBER_OF_PEOPLE_CHANGE\n");
    mpNumberPeopleChange = (dNumberOfPeopleChange_c*)fBase_c::createChild(fProfile::NUMBER_OF_PEOPLE_CHANGE, this, 0, 0);

    for (int i = 0; i < 4; i++) {
        SpammyReport("SELECT_BASE %d\n", i);
        dCharacterChangeSelectBase_c *ccsb = (dCharacterChangeSelectBase_c*)fBase_c::createChild(fProfile::CHARACTER_CHANGE_SELECT_BASE, this, i, 0);

        SpammyReport("SELECT_CONTENTS %d\n", i);
        dCharacterChangeSelectContents_c *ccsc = (dCharacterChangeSelectContents_c*)fBase_c::createChild(fProfile::CHARACTER_CHANGE_SELECT_CONTENTS, this, i, 0);

        SpammyReport("SELECT_ARROW %d\n", i);
        void *ccsa = fBase_c::createChild(fProfile::CHARACTER_CHANGE_SELECT_ARROW, this, i, 0);

        SpammyReport("INDICATOR %d\n", i);
        void *cci = fBase_c::createChild(fProfile::CHARACTER_CHANGE_INDICATOR, this, i, 0);

        mpNumberPeopleChange->mpBases[i] = ccsb;
        mpNumberPeopleChange->mpContents[i] = ccsc;
        mpNumberPeopleChange->mpArrows[i] = ccsa;
        mpNumberPeopleChange->mpIndicators[i] = cci;
    }

    SpammyReport("CONTINUE\n");
    mpContinue = (dContinue_c*)fBase_c::createChild(fProfile::CONTINUE, this, 0, 0);

    SpammyReport("STOCK_ITEM\n");
    mpStockItem = (dStockItem_c*)fBase_c::createChild(fProfile::STOCK_ITEM, this, 0, 0);

    SpammyReport("STOCK_ITEM_SHADOW\n");
    mpStockItemShadow = (dStockItemShadow_c*)fBase_c::createChild(fProfile::STOCK_ITEM_SHADOW, this, 0, 0);
    mpStockItem->mpShadow = mpStockItemShadow;

    SpammyReport("EASY_PAIRING\n");
    mpEasyPairing = (dEasyPairing_c*)fBase_c::createChild(fProfile::EASY_PAIRING, this, 0, 0);

    SpammyReport("WORLD_CAMERA\n");
    fBase_c::createChild(fProfile::WORLD_CAMERA, this, 0, 0);

    SpammyReport("Setting screen painter\n");
    dGraph_c::ms_Instance->mpPainterFunc = dScKoopatlas_c_painter;

    // Check parameters
    dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);
    mCurrMapID = save->getCurrentWorld();

    mIsFirstPlay = ACTOR_PARAM(NewGame);

    // Are we coming from Kamek cutscene?
    mAfterKamekCutscene = ACTOR_PARAM(AfterKamekCS);
    if (mAfterKamekCutscene) {
        mCurrMapID = 6; // KoopaPlanet
        save->setCurrentWorld(6);
    }

    // Put player in Koopa Core if this is after the fake 8-Castle
    if ((dKpLib::mCurrWorld == 7) && (dKpLib::mCurrLevel == 24) && save->isCourseDataFlag(7, 24, dMj2dGame_c::GOAL_NORMAL)) {
        mCurrMapID = 7; // KoopaPlanetUnd
        save->setCurrentWorld(7);
        mAfterW8Castle = true;
    }

    mIsEndingScene = ACTOR_PARAM(EndingScene);
    if (mIsEndingScene) {
        mCurrMapID = 0;
        save->setCurrentWorld(0);
        save->setCurrentPathNode(0);
    }

    SndSceneMgr::sInstance->closeWorldSelect();

    SpammyReport("create() completed\n");
    return SUCCEEDED;
}

int dScKoopatlas_c::doDelete() {
    if (!mMusicPersist) {
        dKPMusic::stop();
    }

    m3d::removeLightMgr(0);
    m3d::removeLightMgr(1);

    EffectManager_c::courseOut();
    EffectManager_c::resetResource(EffectManager_c::KIND_MAP);
    EffectManager_c::freeBreff(EffectManager_c::KIND_MAP);
    EffectManager_c::freeBreft(EffectManager_c::KIND_MAP);

    dResMng_c::m_instance->getResP()->deleteRes("SI_kinoko");
    dResMng_c::m_instance->getResP()->deleteRes("SI_fireflower");
    dResMng_c::m_instance->getResP()->deleteRes("SI_iceflower");
    dResMng_c::m_instance->getResP()->deleteRes("SI_penguin");
    dResMng_c::m_instance->getResP()->deleteRes("SI_propeller");
    dResMng_c::m_instance->getResP()->deleteRes("SI_star");
    dResMng_c::m_instance->getResP()->deleteRes("SI_hammer");

    dResMng_c::m_instance->getResP()->deleteRes("cobCourse");
    dResMng_c::m_instance->getResP()->deleteRes("lakitu");
    dResMng_c::m_instance->getResP()->deleteRes("StarRing");

    for (int i = 0; i < sc_mapPathNum; i++) {
        delete[] sc_mapPaths[i];
    }

    sc_mapPathNum = 0;
    EffectManager_c::courseOut();
    return SUCCEEDED;
}

int dScKoopatlas_c::execute() {
    dKPMusic::execute();
    if (!chkExecute(false)) {
        return true;
    }

    mStateMgr.executeState();
    return true;
}

bool dScKoopatlas_c::chkExecute(bool doStateCheck) {
    if (dGameCom::isGameStop(0xFFFFFFFF)) {
        return false;
    }

    if (dWarningManager_c::m_instance->isError()) {
        return false;
    }

    if (doStateCheck && (mStateMgr.getStateID() != &StateID_KeyWait)) {
        return false;
    }

    return true;
}

void dScKoopatlas_c::startGame(dLevelInfo_c::entry_s *entry) {
    dInfo_c::StartGameInfo_s startGame;

    startGame.mReplayDuration = 0;
    startGame.mMovieType = 0;
    startGame.mEntrance = 0xFF;
    startGame.mArea = 0;
    startGame.mIsReplay = 0;
    startGame.mGameMode = dInfo_c::GAME_MODE_NORMAL;

    startGame.mWorld1 = entry->mWorldNo;
    startGame.mWorld2 = entry->mWorldNo;
    startGame.mLevel1 = entry->mLevelNo;
    startGame.mLevel2 = entry->mLevelNo;

    dFader_c::setFader(dFader_c::FADER_MARIO);
    dInfo_c::m_instance->startGame(startGame);
}

void dScKoopatlas_c::parseMapList(nw4r::ut::CharStrmReader *reader, void *bufEnd) {
    char pathBuffer[64];
    int pathLength = 0;
    bool isComment = false;

    memset(pathBuffer, 0, ARRAY_SIZE(pathBuffer));

    while (reader->GetCurrentPos() < bufEnd) {
        wchar_t nextChar = reader->Next();

        // Ignore non-ASCII characters
        if (nextChar >= 0x80) {
            OSReport("Warning: Non-ASCII char \"%lc\" (0x%02X) was read\n", nextChar, nextChar);
            continue;
        }

        u8 currChar = nextChar & 0x7F;

        // Ignore carriage returns, tabs, and whitespace
        if (currChar == ' ' || currChar == '\t' || currChar == '\r') {
            continue;
        }

        // Each newline is new map (also 0x00, so an ending newline isn't required)
        if (currChar == '\n' || currChar == '\0') {
            // Blank lines should not be considered as valid maps
            if (pathLength != 0) {
                char *mapBuf = new char[pathLength + 1];
                sc_mapPaths[sc_mapPathNum] = mapBuf;
                strcpy(mapBuf, pathBuffer);

                sc_mapPathNum++;
            }

            // Now reset everything and start over...
            memset(pathBuffer, 0, ARRAY_SIZE(pathBuffer));
            pathLength = 0;
            isComment = false;

        } else if (!isComment) {
            if (currChar == '#') {
                isComment = true;
                continue;
            }

            if (pathLength < ARRAY_MAX_STRLEN(pathBuffer)) {
                pathBuffer[pathLength] = currChar;
                pathLength++;
            }
        }
    }
}

const char *dScKoopatlas_c::getMapNameForIndex(int index) {
    if (sc_mapPathNum < index) {
        OSReport("Requested map with invalid index %d\n", index);
        return sc_mapPaths[0];
    }

    return sc_mapPaths[index];
}

int dScKoopatlas_c::getIndexForMapName(const char *name) {
    for (int i = 0; i < sc_mapPathNum; i++) {
        if (!strcmp(sc_mapPaths[i], name)) {
            return i;
        }
    }

    OSReport("Can't find ID for map \"%s\".\n", name);
    return 0;
}

void dScKoopatlas_c::initLightScene() {
    d3d::createLightMgr(EGG::Heap::sCurrentHeap, 36, 8, 2, false, 0);
    EGG::LightManager *lightMgr = m3d::getLightMgr(0);

    nw4r::g3d::ResFile file(dResMng_c::m_instance->getRes(GLOBAL_LIGHT_ARC, "scene/scene.brres"));
    nw4r::g3d::ResAnmScn anmScn = file.GetResAnmScn(GLOBAL_RES_ANM_SCN);
    anmScn.Bind(anmScn);

    lightMgr->LoadScnLightInner(anmScn, 0.0f, -1, 3);

    // Now get the lighting
    nw4r::g3d::ResFile resBlight(dResMng_c::m_instance->getRes(GLOBAL_LIGHT_ARC, GLOBAL_LIGHT_NAME));
    lightMgr->LoadBinary(resBlight.ptr());

    nw4r::g3d::ResFile resBlmap(dResMng_c::m_instance->getRes(GLOBAL_LIGHT_ARC, GLOBAL_LTMAP_NAME));
    lightMgr->ltMgr->LoadBinary(resBlmap.ptr());
}

void dScKoopatlas_c::openWindow(int soundID) {
    mpHud->hideAll();
    mpPlayer->mScaleMode = daWMPlayer_c::MODE_SHRINK;

    if (soundID > -1) {
        SndAudioMgr::sInstance->startSystemSe(soundID, 1);
    }
}

void dScKoopatlas_c::closeWindow() {
    mpHud->unhideAll();
    mpPlayer->mScaleMode = daWMPlayer_c::MODE_GROW;
    mStateMgr.changeState(StateID_KeyWait);
}

void dScKoopatlas_c::showSaveWindow() {
    mpHud->hideAll();
    mIsQuickSave = false;
    mStateMgr.changeState(StateID_SaveWindowOpen);
    mpYesNoWindow->setType(dYesNoWindow_c::SAVE);
}

void dScKoopatlas_c::startMusic() {
    dKPMusic::play(dSaveMng_c::m_instance->getSaveGame(-1)->mTrackID);
}


void dScKoopatlas_c::initializeState_KeyWait() { }

void dScKoopatlas_c::executeState_KeyWait() {
    // Check if we need to handle Continues
    if (dGameCom::chkContinue()) {
        mStateMgr.changeState(StateID_ContinueWait);
        return;
    }

    if (mPathManager.mIsCompletionMessagePending) {
        mStateMgr.changeState(StateID_CompletionMsg);
        return;
    }

    if (mPathManager.doingThings()) {
        return;
    }

    int pressed = dGameKey_c::m_instance->mRemocon[0]->mTriggeredButtons;

    if (pressed & WPAD_BUTTON_1) {
        openWindow(SE_SYS_DECIDE);
        mpStockItem->mIsVisible = true;
        mStateMgr.changeState(StateID_StockItemWait);
    } else if (pressed & WPAD_BUTTON_PLUS) {
        openWindow(SE_SYS_PAUSE);
        mpCourseSelectMenu->mIsVisible = true;
        mStateMgr.changeState(StateID_CourseSelectMenu);
#ifdef NEWER_DEBUG
    } else if (pressed & WPAD_BUTTON_MINUS) {
        mPathManager.unlockAllPaths(dWMPathManager_c::TYPE_CURR_NODE);
    } else if (pressed & WPAD_BUTTON_A) {
        mPathManager.unlockAllPaths(dWMPathManager_c::TYPE_ALL_NORMAL);
#endif
    }
}

void dScKoopatlas_c::finalizeState_KeyWait() { }

void dScKoopatlas_c::initializeState_CourseSelectMenu() { }

void dScKoopatlas_c::executeState_CourseSelectMenu() {
    if (mpCourseSelectMenu->mIsVisible) {
        return;
    }

    // Check if the menu was closed, as opposed to a button press
    if (!mpCourseSelectMenu->mButtonHit) {
        closeWindow();
        return;
    }

    dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);

    switch (mpCourseSelectMenu->mCurrButton) {
        case 0: // Star Coins Menu
            mpStarCoins->show();
            SndAudioMgr::sInstance->startSystemSe(SE_SYS_DIALOGUE_IN, 1);
            mStateMgr.changeState(StateID_CoinsWait);
            break;

        case 1: // Add/Drop Players
            mStateMgr.changeState(StateID_PlayerChangeWait);

            mpNumberPeopleChange->mIsVisible = true;
            SndAudioMgr::sInstance->startSystemSe(SE_SYS_DIALOGUE_IN, 1);
            mPad::setGetWPADInfoInterval(10);
            break;

        case 2: // Save or Quick Save
            mStateMgr.changeState(StateID_SaveWindowOpen);
            mIsQuickSave = !save->isGameDataFlag(dMj2dGame_c::FINAL_BOSS_BEATEN);
            mpYesNoWindow->setType((mIsQuickSave) ? dYesNoWindow_c::QUICK_SAVE : dYesNoWindow_c::SAVE);
            break;

        case 3: // Title Screen
            mStateMgr.changeState(StateID_TitleConfirmOpenWait);
            mpYesNoWindow->setType(dYesNoWindow_c::RETURN_TITLE);
            break;
    }
}

void dScKoopatlas_c::finalizeState_CourseSelectMenu() { }

void dScKoopatlas_c::initializeState_TitleConfirmOpenWait() { }

void dScKoopatlas_c::executeState_TitleConfirmOpenWait() {
    if (!mpYesNoWindow->mIsAnimating) {
        mStateMgr.changeState(StateID_TitleConfirmSelect);
    }
}

void dScKoopatlas_c::finalizeState_TitleConfirmOpenWait() { }

void dScKoopatlas_c::initializeState_TitleConfirmSelect() { }

void dScKoopatlas_c::executeState_TitleConfirmSelect() {
    dYesNoLib::USER_ACTION_e result = dYesNoLib::multiKeyPress(mpYesNoWindow);

    if (result == dYesNoLib::USER_CANCEL) {
        mpYesNoWindow->setCursorPos(1);
    }

    if (result == dYesNoLib::USER_CONFIRM) {
        mpYesNoWindow->mKeepOpen = true;
    }

    if (result != dYesNoLib::USER_WAIT) {
        mStateMgr.changeState(StateID_TitleConfirmHitWait);
    }
}

void dScKoopatlas_c::finalizeState_TitleConfirmSelect() { }

void dScKoopatlas_c::initializeState_TitleConfirmHitWait() { }

void dScKoopatlas_c::executeState_TitleConfirmHitWait() {
    if (!mpYesNoWindow->mIsAnimating) {
        if (mpYesNoWindow->getCursorPos() == 1) {
            closeWindow();
        } else {
            mStateMgr.changeState(StateID_NextSceneWait);
            dScRestartCrsin_c::startTitle(0, false);
        }
    }
}

void dScKoopatlas_c::finalizeState_TitleConfirmHitWait() { }

void dScKoopatlas_c::initializeState_PlayerChangeWait() { }

void dScKoopatlas_c::executeState_PlayerChangeWait() {
    int pressed = dGameKey_c::m_instance->mRemocon[0]->mTriggeredButtons;

    if (mpNumberPeopleChange->mAllowEasyPairing) {
        if (pressed & WPAD_BUTTON_PLUS) {
            // Activate easy pairing
            mpNumberPeopleChange->mIsEasyPairingDisp = true;

            for (int i = 0; i < 4; i++) {
                mpNumberPeopleChange->mpPlayers[i]->mIsEasyPairingDisp = true;
                mpNumberPeopleChange->mpBases[i]->mIsEasyPairingDisp = true;
                mpNumberPeopleChange->mpContents[i]->mIsEasyPairingDisp = true;
            }

            mpEasyPairing->mIsVisible = true;
            mStateMgr.changeState(StateID_EasyPairingWait);
        }
    } else {
        if (!mpNumberPeopleChange->mIsVisible) {
            for (int i = 0; i < 4; i++) {
                bool isEntry = dGameCom::PlayerEnterCheck(i);
                daPyMng_c::mPlayerEntry[i] = isEntry ? 1 : 0;
            }

            if (mpPlayer->mPlayerType != daPyMng_c::mPlayerType[0]) {
                mpPlayer->refreshMdl();
            }

            closeWindow();
            mpHud->mSetRest = true;
        }
    }

}

void dScKoopatlas_c::finalizeState_PlayerChangeWait() { }

void dScKoopatlas_c::initializeState_EasyPairingWait() { }

void dScKoopatlas_c::executeState_EasyPairingWait() {
    if (!mpEasyPairing->mIsVisible) {
        mpNumberPeopleChange->mIsEasyPairingDisp = false;

        for (int i = 0; i < 4; i++) {
            mpNumberPeopleChange->mpPlayers[i]->mIsEasyPairingDisp = false;
            mpNumberPeopleChange->mpBases[i]->mIsEasyPairingDisp = false;
            mpNumberPeopleChange->mpContents[i]->mIsEasyPairingDisp = false;
        }

        mStateMgr.changeState(StateID_PlayerChangeWait);
        mPad::setGetWPADInfoInterval(10);
    }
}

void dScKoopatlas_c::finalizeState_EasyPairingWait() { }

void dScKoopatlas_c::initializeState_ContinueWait() {
    dInfo_c::m_instance->mDrawEffectScene1 = true;
    mpContinue->mIsVisible = true;
    mpContinue->mDoOpen = true;
    mpContinue->mIsGameOver = false;
}

void dScKoopatlas_c::executeState_ContinueWait() {
    if (mpContinue->mIsExit) {
        mpContinue->mIsVisible = false;
        mpContinue->mDoOpen = false;
        mpContinue->mIsGameOver = false;

        static const PLAYER_TYPE_e playerTypes[] = {PLAYER_MARIO, PLAYER_LUIGI, PLAYER_BLUE_TOAD, PLAYER_YELLOW_TOAD};
        for (int i = 0; i < PLAYER_COUNT; i++) {
            int idx = daPyMng_c::getPlayerIndex(playerTypes[i]);
            daPyMng_c::mRest[daPyMng_c::mPlayerType[idx]] = mpContinue->mRestNum[i];
        }

        mStateMgr.changeState(StateID_KeyWait);
        mpHud->mSetRest = true;
    }
}

void dScKoopatlas_c::finalizeState_ContinueWait() {
    dInfo_c::m_instance->mDrawEffectScene1 = false;
}

void dScKoopatlas_c::initializeState_StockItemWait() { }

void dScKoopatlas_c::executeState_StockItemWait() {
    if (!mpStockItem->mIsVisible) {
        mpPlayer->mpMdlMng->mpMdl->setPlayerMode(daPyMng_c::mPlayerMode[daPyMng_c::mPlayerType[0]]);
        mpPlayer->bindPats();
        closeWindow();
    }
}

void dScKoopatlas_c::finalizeState_StockItemWait() { }

void dScKoopatlas_c::initializeState_ShopWait() { }

void dScKoopatlas_c::executeState_ShopWait() {
    if (!mpShop->mIsVisible) {
        closeWindow();
    }
}

void dScKoopatlas_c::finalizeState_ShopWait() { }

void dScKoopatlas_c::initializeState_CoinsWait() { }

void dScKoopatlas_c::executeState_CoinsWait() {
    if (!mpStarCoins->mIsVisible) {
        closeWindow();
    }
}

void dScKoopatlas_c::finalizeState_CoinsWait() { }

void dScKoopatlas_c::initializeState_CompletionMsg() {
    MapReport("CompletionMsg beginning with type %d\n", mPathManager.mCompletionType);
    static const int sc_yesNoType[8] = {
        /*NULL*/ -1,
        /*COINS*/ 14,
        /*EXITS*/ 7,
        /*WORLD*/ 8,
        /*COINS EXC W9*/ 9,
        /*GLOBAL COINS*/ 11,
        /*GLOBAL EXITS*/ 27,
        /*EVERYTHING*/ 21
    };
    mpYesNoWindow->setType((dYesNoWindow_c::WINDOW_TYPE_e)sc_yesNoType[mPathManager.mCompletionType]);
    mSetCompletionMessage = true;
}

void dScKoopatlas_c::executeState_CompletionMsg() {
    if (mSetCompletionMessage) {
        mSetCompletionMessage = false;
        MsgRes_c *msgRes = dMessage_c::getPropelMsgRes();
        wchar_t worldName[64];
        int type = mPathManager.mCompletionType;

#ifndef FALLING_LEAF
        // We need a world name
        if (type >= CMP_MSG_COINS && type <= CMP_MSG_WORLD) {
            int world = mPathManager.mCompletionWorldNo;
            int level = 100;

            // Figure out which section of the world we're currently in
            dKPNode_s *currNode = mPathManager.mpCurrNode;
            dLevelInfo_c::entry_s *entry = dLevelInfo_c::s_info.searchBySlot(currNode->mLevelNo[0] - 1, currNode->mLevelNo[1] - 1);
            if (entry != nullptr) {
                level = (entry->mFlags & dLevelInfo_c::IN_SUB_WORLD) ? 101 : 100;
            }

            dLevelInfo_c::entry_s *titleEntry = dLevelInfo_c::s_info.searchByDisplayNum(world, level);
            if (titleEntry != nullptr) {
                const char *title = dLevelInfo_c::s_info.getNameForLevel(titleEntry);
                mbstowcs(worldName, title, ARRAY_SIZE(worldName));
            }
        }
#endif
        mpYesNoWindow->getQuestion()->setMessage(msgRes, BMG_CATEGORY_KP_COMMON, type - 1, 1, worldName);
        mpYesNoWindow->getQuestionS()->setMessage(msgRes, BMG_CATEGORY_KP_COMMON, type - 1, 1, worldName);
    }

    if (dYesNoLib::singleKeyPress(mpYesNoWindow) == dYesNoLib::USER_CONFIRM) {
        mStateMgr.changeState(StateID_CompletionMsgHideWait);
    }
}

void dScKoopatlas_c::finalizeState_CompletionMsg() {
    mPathManager.mIsCompletionMessagePending = false;
    mPathManager.mCompletionType = CMP_MSG_NULL;
}

void dScKoopatlas_c::initializeState_CompletionMsgHideWait() { }

void dScKoopatlas_c::executeState_CompletionMsgHideWait() {
    if (!mpYesNoWindow->getIsActive()) {
        mStateMgr.changeState(StateID_KeyWait);
    }
}

void dScKoopatlas_c::finalizeState_CompletionMsgHideWait() { }

void dScKoopatlas_c::initializeState_SaveWindowOpen() { }

void dScKoopatlas_c::executeState_SaveWindowOpen() {
    if (!mpYesNoWindow->mIsAnimating) {
        mStateMgr.changeState(StateID_SaveSelect);
    }
}

void dScKoopatlas_c::finalizeState_SaveWindowOpen() { }

void dScKoopatlas_c::initializeState_SaveSelect() { }

void dScKoopatlas_c::executeState_SaveSelect() {
    dYesNoLib::USER_ACTION_e result = dYesNoLib::multiKeyPress(mpYesNoWindow);

    if (result == dYesNoLib::USER_CANCEL) {
        mpYesNoWindow->setCursorPos(1);
    }

    if (result == dYesNoLib::USER_CONFIRM) {
        mpYesNoWindow->mHideBG = true;
    }

    if (result != dYesNoLib::USER_WAIT) {
        mStateMgr.changeState(StateID_SaveWindowClose);
    }
}

void dScKoopatlas_c::finalizeState_SaveSelect() { }

void dScKoopatlas_c::initializeState_SaveWindowClose() { }

void dScKoopatlas_c::executeState_SaveWindowClose() {
    if (!mpYesNoWindow->getIsActive()) {
        if (mpYesNoWindow->getCursorPos() == 1) {
            closeWindow();
        } else {
            mStateMgr.changeState(StateID_SaveDo);
            startNandSave(nullptr, mIsQuickSave);
        }
    }
}

void dScKoopatlas_c::finalizeState_SaveWindowClose() { }

void dScKoopatlas_c::initializeState_SaveDo() { }

void dScKoopatlas_c::executeState_SaveDo() {
    if (!dSaveMng_c::m_instance->isNandBusy()) {
        if (dNandThread_c::m_instance->mError == 0) {
            mpYesNoWindow->setType((mIsQuickSave) ? dYesNoWindow_c::QUICK_SAVED : dYesNoWindow_c::SAVED);
            mStateMgr.changeState(StateID_SaveEndWindow);
        } else {
            mStateMgr.changeState(StateID_SaveError);
        }
    }
}

void dScKoopatlas_c::finalizeState_SaveDo() { }

void dScKoopatlas_c::initializeState_SaveEndWindow() { }

void dScKoopatlas_c::executeState_SaveEndWindow() {
    dYesNoLib::USER_ACTION_e result = dYesNoLib::singleKeyPress(mpYesNoWindow);

    if (result == dYesNoLib::USER_CONFIRM) {
        mpYesNoWindow->mKeepOpen = mIsQuickSave;
        mStateMgr.changeState(StateID_SaveEndCloseWait);
    }
}

void dScKoopatlas_c::finalizeState_SaveEndWindow() { }

void dScKoopatlas_c::initializeState_SaveEndCloseWait() { }

void dScKoopatlas_c::executeState_SaveEndCloseWait() {
    if (mpYesNoWindow->mIsAnimating) {
        return;
    }

    if (mIsQuickSave) {
        mStateMgr.changeState(StateID_NextSceneWait);
        dScRestartCrsin_c::startTitle(0, false);
    } else {
        closeWindow();
    }
}

void dScKoopatlas_c::finalizeState_SaveEndCloseWait() { }

void dScKoopatlas_c::initializeState_SaveError() {
    dWarningManager_c::m_instance->setError(dNandThread_c::m_instance->mError);
}

void dScKoopatlas_c::executeState_SaveError() {
    if (!dWarningManager_c::m_instance->m_b8f) {
        closeWindow();
    }
}

void dScKoopatlas_c::finalizeState_SaveError() { }

void dScKoopatlas_c::initializeState_NextSceneWait() { }

void dScKoopatlas_c::executeState_NextSceneWait() { }

void dScKoopatlas_c::finalizeState_NextSceneWait() { }

void dScKoopatlas_c_painter() {
    m3d::reset();
    m3d::setCurrentCamera(0);
    m3d::screenEffectReset(0, dWorldCamera_c::m_instance->mScreen);
    m3d::drawLightMapTexture(0);
    m3d::calcWorld(0);
    m3d::calcView(0);
    EGG::StateGX::GXSetAlphaUpdate_(false);
    m3d::drawOpa();
    m3d::drawXlu();
    m3d::drawDone(0);

    m2d::defaultSet();
    m2d::drawBefore(0x81);
    EffectManager_c::draw(0, 3);
    EffectManager_c::draw(0, 2);
    GXDrawDone();
    m3d::clear();
    m3d::reset();
    m3d::setCurrentCamera(1);
    dBaseActor_c::draw2DActorOnLyt1();
    m3d::drawLightMapTexture(1);
    m3d::calcWorld(1);
    m3d::calcView(1);
    m3d::calcMaterial();
    m3d::drawOpa();
    m3d::drawXlu();
    m3d::drawDone(1);
    for (int i = 0; i < 4; i++) {
        EffectManager_c::draw(0, 0xB + i);
    }
    for (int i = 0; i < 4; i++) {
        EffectManager_c::draw(0, 7 + i);
    }
    GXDrawDone();

    // Leaving out some stuff here
    m2d::drawAfter(0x80);
    m2d::reset();
    m3d::setCurrentCamera(0);
}
#endif
