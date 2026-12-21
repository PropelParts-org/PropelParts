#include <kamek.h>
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_s_koopatlas.hpp>
#include <propelparts/bases/d_kp_lib.hpp>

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

dScKoopatlas_c *dScKoopatlas_c_classInit() {
    dScKoopatlas_c *c = new dScKoopatlas_c;
    dScKoopatlas_c::m_instance = c;
    return c;
}

// Replace WORLD_MAP actor
kmWritePointer(0x8098DCF0, &dScKoopatlas_c_classInit);

// Reset m_exitMode after a Game Over
kmBranchDefCpp(0x809216EC, NULL, void) {
    dScStage_c::m_exitMode = dScStage_c::EXIT_CLEAR;
}

// Fix crash when equipping stars
kmWriteNop(0x807B0110);

// Fix star effects on maps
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

STATE_DEFINE(dScKoopatlas_c, Limbo);
STATE_DEFINE(dScKoopatlas_c, ContinueWait);
STATE_DEFINE(dScKoopatlas_c, Normal);
STATE_DEFINE(dScKoopatlas_c, CompletionMsg);
STATE_DEFINE(dScKoopatlas_c, CompletionMsgHideWait);
STATE_DEFINE(dScKoopatlas_c, CSMenu);
STATE_DEFINE(dScKoopatlas_c, TitleConfirmOpenWait);
STATE_DEFINE(dScKoopatlas_c, TitleConfirmSelect);
STATE_DEFINE(dScKoopatlas_c, TitleConfirmHitWait);
STATE_DEFINE(dScKoopatlas_c, PlayerChangeWait);
STATE_DEFINE(dScKoopatlas_c, EasyPairingWait);
STATE_DEFINE(dScKoopatlas_c, PowerupsWait);
STATE_DEFINE(dScKoopatlas_c, ShopWait);
STATE_DEFINE(dScKoopatlas_c, CoinsWait);
STATE_DEFINE(dScKoopatlas_c, SaveOpen);
STATE_DEFINE(dScKoopatlas_c, SaveSelect);
STATE_DEFINE(dScKoopatlas_c, SaveWindowClose);
STATE_DEFINE(dScKoopatlas_c, SaveDo);
STATE_DEFINE(dScKoopatlas_c, SaveEndWindow);
STATE_DEFINE(dScKoopatlas_c, SaveEndCloseWait);
#ifndef REMOVE_QUICK_SAVE
STATE_DEFINE(dScKoopatlas_c, QuickSaveOpen);
STATE_DEFINE(dScKoopatlas_c, QuickSaveSelect);
STATE_DEFINE(dScKoopatlas_c, QuickSaveWindowClose);
STATE_DEFINE(dScKoopatlas_c, QuickSaveDo);
STATE_DEFINE(dScKoopatlas_c, QuickSaveEndWindow);
STATE_DEFINE(dScKoopatlas_c, QuickSaveEndCloseWait);
#endif
STATE_DEFINE(dScKoopatlas_c, SaveError);

sPhase_c::METHOD_RESULT_e WMInit_StartLoading(void *);
sPhase_c::METHOD_RESULT_e WMInit_LoadStaticFiles(void *);
sPhase_c::METHOD_RESULT_e StockWMInit_LoadEffects(void *);
sPhase_c::METHOD_RESULT_e WMInit_LoadSIAnims(void *);
sPhase_c::METHOD_RESULT_e WMInit_EndLoading(void *);
sPhase_c::METHOD_RESULT_e WMInit_LoadResources1(void *);
sPhase_c::METHOD_RESULT_e WMInit_LoadResources2(void *);
sPhase_c::METHOD_RESULT_e WMInit_SetupWait(void *);
sPhase_c::METHOD_RESULT_e WMInit_SetupExtra(void *);
sPhase_c::METHOD_RESULT_e WMInit_SetupWipe(void *);

sPhase_c::phaseMethod *sc_phaseMethod[] = {
    WMInit_StartLoading,
    WMInit_LoadStaticFiles,
    StockWMInit_LoadEffects,
    WMInit_LoadSIAnims,
    WMInit_EndLoading,
    WMInit_LoadResources1,
    WMInit_LoadResources2,
    WMInit_SetupWait,
    WMInit_SetupExtra,
    WMInit_SetupWipe
};

dScKoopatlas_c::dScKoopatlas_c() : mInitPhase(sc_phaseMethod, ARRAY_SIZE(sc_phaseMethod)), mStateMgr(*this, StateID_Normal) {
    mpPhase = &mInitPhase;
}

#define EASYP_SETUP_DONE(ep) (*((bool*)(((u32)(ep))+0x278)))
#define EASYP_ACTIVE(ep) (*((bool*)(((u32)(ep))+0x279)))

#define CSMENU_SETUP_DONE(csm) (*((bool*)(((u32)(csm))+0x270)))
#define CSMENU_ACTIVE(csm) (*((bool*)(((u32)(csm))+0x271)))
#define CSMENU_CHOICE_OK(csm) (*((bool*)(((u32)(csm))+0x272)))
#define CSMENU_UNK(csm) (*((bool*)(((u32)(csm))+0x273)))
#define CSMENU_CURRENT(csm) (*((int*)(((u32)(csm))+0x268)))

#define NPCHG_SETUP_DONE(npc) (*((bool*)(((u32)(npc))+0x67C)))
#define NPCHG_ACTIVE(npc) (*((bool*)(((u32)(npc))+0x67E)))
#define NPCHG_HIDE_FOR_EASYP(npc) (*((bool*)(((u32)(npc))+0x67F)))
#define NPCHG_READY(npc) (*((bool*)(((u32)(npc))+0x680)))
#define NPCHG_CCSB(npc,idx) (((void**)(((u32)(npc))+0x74))[(idx)])
#define NPCHG_CCSC(npc,idx) (((void**)(((u32)(npc))+0x84))[(idx)])
#define NPCHG_CCSA(npc,idx) (((void**)(((u32)(npc))+0x94))[(idx)])
#define NPCHG_CCI(npc,idx) (((void**)(((u32)(npc))+0xA4))[(idx)])
#define NPCHG_2DPLAYER(npc,idx) (((void**)(((u32)(npc))+0x64C))[(idx)])

#define CCSB_ACTIVE(ccsb) (*((bool*)(((u32)(ccsb))+0x29C)))

#define CCSC_ACTIVE(ccsc) (*((bool*)(((u32)(ccsc))+0x2A1)))

#define PLAYER2D_SHOW_EASY_PAIRING(p2d) (*((bool*)(((u32)(p2d))+0x264)))

#define CONT_LIVES(cont,idx) (((int*)(((u32)(cont))+0x2B8))[(idx)])
#define CONT_SETUP_DONE(cont) (*((bool*)(((u32)(cont))+0x2D4)))
#define CONT_UNK1(cont) (*((bool*)(((u32)(cont))+0x2D5)))
#define CONT_UNK2(cont) (*((bool*)(((u32)(cont))+0x2D6)))
#define CONT_DONE(cont) (*((bool*)(((u32)(cont))+0x2D7)))
#define CONT_UNK3(cont) (*((bool*)(((u32)(cont))+0x2E0)))

sPhase_c::METHOD_RESULT_e WMInit_StartLoading(void *ptr) {
    SpammyReport("WMInit_StartLoading called\n");
    dAudio::loadSceneSnd();
    return sPhase_c::OK;
}

sPhase_c::METHOD_RESULT_e WMInit_LoadStaticFiles(void *ptr) {
    return (sPhase_c::METHOD_RESULT_e)dKPMusic::loadInfo();
}

sPhase_c::METHOD_RESULT_e WMInit_LoadSIAnims(void *ptr) {
    SpammyReport("WMInit_LoadSIAnims called\n");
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

sPhase_c::METHOD_RESULT_e WMInit_EndLoading(void *ptr) {
    SpammyReport("WMInit_EndLoading called\n");
    if (dResMng_c::m_instance->syncAllRes() || !dAudio::isLoadedSceneSnd()) {
        SpammyReport("WMInit_EndLoading returning false\n");
        return sPhase_c::WAIT;
    }

    SpammyReport("WMInit_EndLoading returning true\n");
    return sPhase_c::OK;
}

sPhase_c::METHOD_RESULT_e WMInit_LoadResources1(void *ptr) {
    SpammyReport("WMInit_LoadResources1 returning true\n");

    dScKoopatlas_c *wm = (dScKoopatlas_c*)ptr;
    if (!wm->mListLoader.request("/Maps/List.txt", 0, nullptr)) {
        return sPhase_c::WAIT;
    }

    return sPhase_c::OK;
}

sPhase_c::METHOD_RESULT_e WMInit_LoadResources2(void *ptr) {
    SpammyReport("WMInit_LoadResources2 returning true\n");

    dScKoopatlas_c *wm = (dScKoopatlas_c*)ptr;

    if (wm->mpMapPath == nullptr) {
        wm->mpMapPath = wm->getMapNameForIndex(wm->mCurrMapID);
        if (wm->mpMapPath == nullptr) {
            wm->mpMapPath = wm->getMapNameForIndex(0);
        }

        wm->mIsWarpZone = !strcmp(wm->mpMapPath, "/Maps/WSEL.kpbin");
        OSReport("Loading map: %s\n", wm->mpMapPath);
    }

    if (wm->mMapData.load(wm->mpMapPath)) {
        return sPhase_c::OK;
    } else {
        return sPhase_c::WAIT;
    }
}

sPhase_c::METHOD_RESULT_e WMInit_SetupWait(void *ptr) {
    SpammyReport("WMInit_SetupWait called\n");
    dScKoopatlas_c *wm = (dScKoopatlas_c*)ptr;

    bool success = true;
    success &= CSMENU_SETUP_DONE(wm->mpCourseSelectMenu);
    success &= wm->mpSelectCursor->mHasLoadedLayout;
    success &= NPCHG_SETUP_DONE(wm->mpNumberPeopleChange);
    success &= wm->mpYesNoWindow->getLayoutLoaded();
    success &= CONT_SETUP_DONE(wm->mpContinue);
    success &= wm->mpStockItem->mHasLayoutLoaded;
    success &= wm->mpStockItemShadow->mHasLayoutLoaded;
    success &= EASYP_SETUP_DONE(wm->mpEasyPairing);

    return (success) ? sPhase_c::OK : sPhase_c::WAIT;
}

sPhase_c::METHOD_RESULT_e WMInit_SetupExtra(void *ptr) {
    SpammyReport("WMInit_SetupExtra called\n");
    dScKoopatlas_c *wm = (dScKoopatlas_c*)ptr;

    // Check if we need to handle Continue
    if (dGameCom::chkContinue()) {
        SpammyReport("continue is activated\n");
        wm->mStateMgr.changeState(wm->StateID_ContinueWait);
    } else {
        SpammyReport("continue is not activated\n");
        wm->mStateMgr.changeState(wm->StateID_Normal);
    }

    // Layout players
    for (int i = 0; i < 4; i++) {
        void *ply = fBase_c::createChild(fProfile::WM_2D_PLAYER, wm, i, 2);
        wm->mpStockItem->mpPlayers[i] = ply;
        NPCHG_2DPLAYER(wm->mpNumberPeopleChange, i) = ply;
    }

    // Powerup items for StockItem
    for (int i = 0; i < 7; i++) {
        void *item = fBase_c::createChild(fProfile::WM_ITEM, wm, i, 2);
        wm->mpStockItem->mpItems[i] = item;
    }

    // Need a player before we can set up paths
    SpammyReport("Creating Player\n");
    wm->mpPlayer = (daWMPlayer_c*)fBase_c::createChild(fProfile::WM_PLAYER, wm, 0, 2);
    wm->mpPlayer->mpMdlMng->mpMdl->setPlayerMode(daPyMng_c::mPlayerMode[daPyMng_c::mPlayerType[0]]);
    wm->mpPlayer->bindPats();
    wm->mpPlayer->mpMdlMng->mpMdl->setAnm(dPyMdlBase_c::WAIT, 1.2f, 10.0f, 0.0f);

    // Since we've got all the resources, set up the path data too
    SpammyReport("Preparing path manager\n");
    wm->mPathManager.setup();

    // Put the player into position
    dKPNode_s *node = wm->mPathManager.mpCurrNode;
    wm->mpPlayer->mPos.x = node->mPosX;
    wm->mpPlayer->mPos.y = -node->mPosY;

    SpammyReport("creating MAP\n");
    wm->mpMap = (dWMMap_c*)fBase_c::createChild(fProfile::WM_MAP, wm, 0, 0);

    SpammyReport("creating HUD\n");
    wm->mpHud = (dWMHud_c*)fBase_c::createChild(fProfile::WM_DANCE_PAKKUN, wm, 0, 0);

    SpammyReport("creating SHOP\n");
    wm->mpShop = (dWMShop_c*)fBase_c::createChild(fProfile::WM_TOGEZO, wm, 0, 2);

    SpammyReport("creating Star Coin Menu\n");
    wm->mpStarCoins = (dWMStarCoin_c*)fBase_c::createChild(fProfile::WM_GHOST, wm, 0, 0);

    SpammyReport("SetupExtra done\n");
    return sPhase_c::OK;
}

sPhase_c::METHOD_RESULT_e WMInit_SetupWipe(void *ptr) {
    SpammyReport("WMInit_SetupWipe called\n");
    dScKoopatlas_c *wm = (dScKoopatlas_c*)ptr;

    if (wm->checkChildProcessCreateState()) {
        SpammyReport("WMInit_SetupWipe returning false\n");
        return sPhase_c::WAIT;
    }

    SpammyReport("WMInit_SetupWipe returning true\n");
    return sPhase_c::OK;
}


void dScKoopatlas_c::startMusic() {
    dKPMusic::play(dSaveMng_c::m_instance->getSaveGame(-1)->mTrackID);
}

int dScKoopatlas_c::create() {
    OSReport("KP scene settings: %08x\n", mParam);
    SpammyReport("onCreate() called\n");

    // These were formerly called by the File Selection screen
    if (dScene_c::m_oldScene == fProfile::GAME_SETUP) {
        dKpLib::resetCourseData();
        dKpLib::resetUnlockData();

        // Helper
        mIsLoadFromGameSetup = true;
    }

    SpammyReport("Freeing effects\n"); // Opening cutscene loads vs effects for some reason and fragments RAM too much for some maps
    EffectManager_c::resetResource(EffectManager_c::KIND_VS);
    EffectManager_c::freeBreff(EffectManager_c::KIND_VS);
    EffectManager_c::freeBreft(EffectManager_c::KIND_VS);

    SpammyReport("LoadMapScene()\n");
    LoadMapScene();

    SpammyReport("LoadLyt3DScene()\n");
    LoadLyt3DScene(nullptr); // Stolen from GAME_SETUP

    SpammyReport("Setting Active Players\n");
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
    mpCourseSelectMenu = fBase_c::createChild(fProfile::COURSE_SELECT_MENU, this, 0, 0);

    SpammyReport("YES_NO_WINDOW\n");
    mpYesNoWindow = (dYesNoWindow_c*)fBase_c::createChild(fProfile::YES_NO_WINDOW, this, 0, 0);

    SpammyReport("NUMBER_OF_PEOPLE_CHANGE\n");
    mpNumberPeopleChange = fBase_c::createChild(fProfile::NUMBER_OF_PEOPLE_CHANGE, this, 0, 0);

    for (int i = 0; i < 4; i++) {
        SpammyReport("SELECT_BASE %d\n", i);
        void *ccsb = fBase_c::createChild(fProfile::CHARACTER_CHANGE_SELECT_BASE, this, i, 0);
        
        SpammyReport("SELECT_CONTENTS %d\n", i);
        void *ccsc = fBase_c::createChild(fProfile::CHARACTER_CHANGE_SELECT_CONTENTS, this, i, 0);
        
        SpammyReport("SELECT_ARROW %d\n", i);
        void *ccsa = fBase_c::createChild(fProfile::CHARACTER_CHANGE_SELECT_ARROW, this, i, 0);
        
        SpammyReport("INDICATOR %d\n", i);
        void *cci = fBase_c::createChild(fProfile::CHARACTER_CHANGE_INDICATOR, this, i, 0);

        NPCHG_CCSB(mpNumberPeopleChange, i) = ccsb;
        NPCHG_CCSC(mpNumberPeopleChange, i) = ccsc;
        NPCHG_CCSA(mpNumberPeopleChange, i) = ccsa;
        NPCHG_CCI(mpNumberPeopleChange, i) = cci;
    }

    SpammyReport("CONTINUE\n");
    mpContinue = fBase_c::createChild(fProfile::CONTINUE, this, 0, 0);

    SpammyReport("STOCK_ITEM\n");
    mpStockItem = (dStockItem_c*)fBase_c::createChild(fProfile::STOCK_ITEM, this, 0, 0);

    SpammyReport("STOCK_ITEM_SHADOW\n");
    mpStockItemShadow = (dStockItemShadow_c*)fBase_c::createChild(fProfile::STOCK_ITEM_SHADOW, this, 0, 0);
    mpStockItem->mpShadow = mpStockItemShadow;

    SpammyReport("EASY_PAIRING\n");
    mpEasyPairing = fBase_c::createChild(fProfile::EASY_PAIRING, this, 0, 0);

    SpammyReport("WORLD_CAMERA\n");
    fBase_c::createChild(fProfile::WORLD_CAMERA, this, 0, 0);

    SpammyReport("setting NewerMapDrawFunc\n");
    dGraph_c::ms_Instance->mpPainterFunc = NewerMapDrawFunc;

    SpammyReport("onCreate() completed\n");

    // Prepare this first
    dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);
    mCurrMapID = save->getCurrentWorld();
    mIsFirstPlay = (mCurrMapID == 0) && (mParam & 0x80000000);

    // Are we coming from Kamek cutscene? If so, then do.. some stuff!
    mAfterKamekCutscene = (mParam & 0x40000000);
    if (mAfterKamekCutscene) {
        mCurrMapID = 6; // KoopaPlanet
        save->setCurrentWorld(6);
    }

    if ((dKpLib::mCurrWorld == 7) && (dKpLib::mCurrLevel == 24) && save->isCourseDataFlag(7, 24, dMj2dGame_c::GOAL_NORMAL)) {
        mCurrMapID = 7; // KoopaPlanetUnd
        save->setCurrentWorld(7);
        mAfterW8Castle = true;
    }

    mIsEndingScene = (mParam & 0x20000000);
    if (mIsEndingScene) {
        mCurrMapID = 0;
        save->setCurrentWorld(0);
        save->setCurrentPathNode(0);
    }

    SndSceneMgr::sInstance->closeWorldSelect();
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
    dResMng_c::m_instance->getResP()->deleteRes("star_coin");

    mListLoader.freeResouce();
    EffectManager_c::courseOut();
    return SUCCEEDED;
}

bool dScKoopatlas_c::canDoStuff() {
    if (dGameCom::isGameStop(0xFFFFFFFF)) {
        return false;
    }

    if (dWarningManager_c::m_instance->isError()) {
        return false;
    }

    if (mStateMgr.getStateID() == &StateID_Limbo) {
        return false;
    }

    return true;
}

bool dScKoopatlas_c::mapIsRunning() {
    if (dGameCom::isGameStop(0xFFFFFFFF)) {
        return false;
    }

    if (dWarningManager_c::m_instance->isError()) {
        return false;
    }

    if (mStateMgr.getStateID() != &StateID_Normal) {
        return false;
    }

    return true;
}


int dScKoopatlas_c::execute() {
    dKPMusic::execute();
    if (!canDoStuff()) {
        return true;
    }

    //SpammyReport("Executing state: %s\n", mStateMgr.getStateID()->getName());
    mStateMgr.executeState();
    return true;
}


void dScKoopatlas_c::initializeState_Limbo() { }

void dScKoopatlas_c::executeState_Limbo() { }

void dScKoopatlas_c::finalizeState_Limbo() { }

void dScKoopatlas_c::initializeState_ContinueWait() {
    dInfo_c::m_instance->mDrawEffectScene1 = true;
    CONT_UNK1(mpContinue) = true;
    CONT_UNK2(mpContinue) = true;
    CONT_UNK3(mpContinue) = false;
}

void dScKoopatlas_c::executeState_ContinueWait() {
    // Waiting for the Continue anim to finish
    if (CONT_DONE(mpContinue)) {
        CONT_UNK1(mpContinue) = 0;
        CONT_UNK2(mpContinue) = 0;
        CONT_UNK3(mpContinue) = 0;

        static const PLAYER_TYPE_e playerTypes[] = {PLAYER_MARIO, PLAYER_LUIGI, PLAYER_BLUE_TOAD, PLAYER_YELLOW_TOAD};
        for (int i = 0; i < 4; i++) {
            int idx = daPyMng_c::getPlayerIndex(playerTypes[i]);
            daPyMng_c::mRest[daPyMng_c::mPlayerType[idx]] = CONT_LIVES(mpContinue, i);
        }

        mStateMgr.changeState(StateID_Normal);
    }
}

void dScKoopatlas_c::finalizeState_ContinueWait() {
    dInfo_c::m_instance->mDrawEffectScene1 = false;
}

void dScKoopatlas_c::initializeState_Normal() { }

void dScKoopatlas_c::executeState_Normal() {
    if (mPathManager.mIsCompletionMessagePending) {
        OSReport("Going to set CompletionMsg\n");
        mStateMgr.changeState(StateID_CompletionMsg);
        return;
    }

    if (mPathManager.doingThings()) {
        return;
    }

    int pressed = dGameKey_c::m_instance->mRemocon[0]->mTriggeredButtons;

    if (pressed & WPAD_BUTTON_1) {
        mpPlayer->mScaleMode = daWMPlayer_c::MODE_SHRINK;
        mpStockItem->mIsVisible = true;
        mStateMgr.changeState(StateID_PowerupsWait);
        SndAudioMgr::sInstance->startSystemSe(SE_SYS_DECIDE, 1);
        mpHud->hideAll();
    } else if (pressed & WPAD_BUTTON_PLUS) {
        mpPlayer->mScaleMode = daWMPlayer_c::MODE_SHRINK;
        CSMENU_ACTIVE(mpCourseSelectMenu) = true;
        mStateMgr.changeState(StateID_CSMenu);
        SndAudioMgr::sInstance->startSystemSe(SE_SYS_PAUSE, 1);
        mpHud->hideAll();
#ifdef NEWER_DEBUG
    } else if (pressed & WPAD_BUTTON_MINUS) {
        mPathManager.unlockAllPaths(2);
    } else if (pressed & WPAD_BUTTON_A) {
        mPathManager.unlockAllPaths(0);
        dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);

        for (int w = 0; w < 6; w++) {
            for (int l = 0; l < 6; l++) {
                save->onCourseDataFlag(w, l, dMj2dGame_c::COIN_MASK);
            }
        }
#endif
    } 
}

void dScKoopatlas_c::finalizeState_Normal() { }

void dScKoopatlas_c::initializeState_CSMenu() { }

void dScKoopatlas_c::executeState_CSMenu() {
    // The course select menu is currently being shown

    // First off, check to see if it's been hidden
    if (!CSMENU_ACTIVE(mpCourseSelectMenu)) {
        // That means something happened
        if (CSMENU_CHOICE_OK(mpCourseSelectMenu)) {
            // Player pressed a button
            dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);

            switch (CSMENU_CURRENT(mpCourseSelectMenu)) {
                case 0:
                    // Star Coins
                    mpStarCoins->show();
                    mStateMgr.changeState(StateID_CoinsWait);
                    break;

                case 1:
                    // Add/Drop Players
                    MapReport("Add/Drop Players was pressed\n");
                    mStateMgr.changeState(StateID_PlayerChangeWait);
                    NPCHG_ACTIVE(mpNumberPeopleChange) = true;
                    mPad::setGetWPADInfoInterval(10);
                    break;

                case 2:
                    // Save or Quick Save
                    MapReport("Save or Quick Save was pressed\n");
#ifndef REMOVE_QUICK_SAVE
                    if (save->isGameDataFlag(dMj2dGame_c::FINAL_BOSS_BEATEN)) {
#endif
                        mStateMgr.changeState(StateID_SaveOpen);
                        mpYesNoWindow->setType(dYesNoWindow_c::SAVE);

#ifndef REMOVE_QUICK_SAVE
                    } else {
                        mStateMgr.changeState(StateID_QuickSaveOpen);
                        mpYesNoWindow->setType(dYesNoWindow_c::QUICK_SAVE);

                    }
#endif
                    break;

                case 3:
                    // Title Screen
                    MapReport("Title Screen was pressed\n");
                    mStateMgr.changeState(StateID_TitleConfirmOpenWait);
                    mpYesNoWindow->setType(dYesNoWindow_c::RETURN_TITLE);
                    break;
            }

        } else {
            mpHud->unhideAll();
            mpPlayer->mScaleMode = daWMPlayer_c::MODE_GROW;
            mStateMgr.changeState(StateID_Normal);
        }
    }
}

void dScKoopatlas_c::finalizeState_CSMenu() { }

void dScKoopatlas_c::initializeState_TitleConfirmOpenWait() { }

void dScKoopatlas_c::executeState_TitleConfirmOpenWait() {
    // Waiting for the "Go to Title Screen" YesNoWindow to finish opening
    if (!mpYesNoWindow->mIsAnimating) {
        mStateMgr.changeState(StateID_TitleConfirmSelect);
    }
}

void dScKoopatlas_c::finalizeState_TitleConfirmOpenWait() { }

/**********************************************************************/
// STATE_TitleConfirmSelect : Let the user choose an option on the
// 	"Go to Title Screen" YesNoWindow.
void dScKoopatlas_c::initializeState_TitleConfirmSelect() { }

void dScKoopatlas_c::executeState_TitleConfirmSelect() {
    int pressed = dGameKey_c::m_instance->mRemocon[0]->mTriggeredButtons;

    if (pressed & WPAD_BUTTON_UP) {
        // Select "OK!"
        mpYesNoWindow->setCursorPos(1);

    } else if (pressed & WPAD_BUTTON_DOWN) {
        // Select "Cancel"
        mpYesNoWindow->setCursorPos(0);

    } else if (pressed & (WPAD_BUTTON_A | WPAD_BUTTON_2)) {
        // Pick the current option
        mpYesNoWindow->mHitButton = true;
        if (mpYesNoWindow->getCursorPos() != 1) {
            mpYesNoWindow->mKeepOpen = true;
        }
        mStateMgr.changeState(StateID_TitleConfirmHitWait);

    } else {
        if (dGameCom::chkCancelButton(0)) {
            mpYesNoWindow->mCancel = true;
            mpYesNoWindow->setCursorPos(1);
            mStateMgr.changeState(StateID_TitleConfirmHitWait);
        }
    }
}

void dScKoopatlas_c::finalizeState_TitleConfirmSelect() { }

/**********************************************************************/
// STATE_TitleConfirmHitWait : Process the user's chosen option on
// 	the "Go to Title Screen" YesNoWindow. Also, wait for the
//  animation to be complete.
void dScKoopatlas_c::initializeState_TitleConfirmHitWait() { }

void dScKoopatlas_c::executeState_TitleConfirmHitWait() {
    if (!mpYesNoWindow->mIsAnimating) {
        if (mpYesNoWindow->getCursorPos() == 1) {
            mStateMgr.changeState(StateID_Normal);
            mpPlayer->mScaleMode = daWMPlayer_c::MODE_GROW;
            mpHud->unhideAll();
        } else {
            mStateMgr.changeState(StateID_Limbo);
            dScRestartCrsin_c::startTitle(0, false);
        }
    }
}

void dScKoopatlas_c::finalizeState_TitleConfirmHitWait() { }

/**********************************************************************/
// STATE_PlayerChangeWait : Wait for the user to do something on the
// 	Add/Drop Players screen.
void dScKoopatlas_c::initializeState_PlayerChangeWait() { }

void dScKoopatlas_c::executeState_PlayerChangeWait() {
    int pressed = dGameKey_c::m_instance->mRemocon[0]->mTriggeredButtons;

    if (NPCHG_READY(mpNumberPeopleChange)) {
        if (pressed & WPAD_BUTTON_PLUS) {
            // Activate easy pairing
            NPCHG_HIDE_FOR_EASYP(mpNumberPeopleChange) = 1;

            for (int i = 0; i < 4; i++) {
                void *obj = NPCHG_2DPLAYER(mpNumberPeopleChange, i);
                void *ccsb = NPCHG_CCSB(mpNumberPeopleChange, i);
                void *ccsc = NPCHG_CCSC(mpNumberPeopleChange, i);

                PLAYER2D_SHOW_EASY_PAIRING(obj) = 1;
                CCSB_ACTIVE(ccsb) = 1;
                CCSC_ACTIVE(ccsc) = 1;
            }

            EASYP_ACTIVE(mpEasyPairing) = 1;
            mStateMgr.changeState(StateID_EasyPairingWait);
        }
    } else {
        if (!NPCHG_ACTIVE(mpNumberPeopleChange)) {
            for (int i = 0; i < 4; i++) {
                bool isEntry = dGameCom::PlayerEnterCheck(i);
                daPyMng_c::mPlayerEntry[i] = isEntry ? 1 : 0;
            }

            if (mpPlayer->mPlayerType != daPyMng_c::mPlayerType[0]) {
                mpPlayer->refreshMdl();
            }

            mStateMgr.changeState(StateID_Normal);
            mpPlayer->mScaleMode = daWMPlayer_c::MODE_GROW;
            mpHud->unhideAll();
        }
    }

}

void dScKoopatlas_c::finalizeState_PlayerChangeWait() { }

/**********************************************************************/
// STATE_EasyPairingWait : Wait for the user to exit Easy Pairing.
void dScKoopatlas_c::initializeState_EasyPairingWait() { }

void dScKoopatlas_c::executeState_EasyPairingWait() {
    if (!EASYP_ACTIVE(mpEasyPairing)) {
        NPCHG_HIDE_FOR_EASYP(mpNumberPeopleChange) = 0;

        for (int i = 0; i < 4; i++) {
            void *obj = NPCHG_2DPLAYER(mpNumberPeopleChange, i);
            void *ccsb = NPCHG_CCSB(mpNumberPeopleChange, i);
            void *ccsc = NPCHG_CCSC(mpNumberPeopleChange, i);

            PLAYER2D_SHOW_EASY_PAIRING(obj) = 0;
            CCSB_ACTIVE(ccsb) = 0;
            CCSC_ACTIVE(ccsc) = 0;
        }

        mStateMgr.changeState(StateID_PlayerChangeWait);
        mPad::setGetWPADInfoInterval(10);
    }
}

void dScKoopatlas_c::finalizeState_EasyPairingWait() { }

/**********************************************************************/
// STATE_PowerupsWait : Wait for the user to exit the Powerups screen.
void dScKoopatlas_c::initializeState_PowerupsWait() { }

void dScKoopatlas_c::executeState_PowerupsWait() {
    if (!mpStockItem->mIsVisible) {
        mpPlayer->mpMdlMng->mpMdl->setPlayerMode(daPyMng_c::mPlayerMode[daPyMng_c::mPlayerType[0]]);
        mpPlayer->bindPats();

        mStateMgr.changeState(StateID_Normal);
        mpPlayer->mScaleMode = daWMPlayer_c::MODE_GROW;
        mpHud->unhideAll();
    }
}

void dScKoopatlas_c::finalizeState_PowerupsWait() { }


/**********************************************************************/
// STATE_ShopWait : Wait for the user to exit the Shop screen.
void dScKoopatlas_c::initializeState_ShopWait() { }

void dScKoopatlas_c::executeState_ShopWait() {
    if (!mpShop->mIsVisible) {
        mStateMgr.changeState(StateID_Normal);
        mpHud->unhideAll();
    }
}

void dScKoopatlas_c::finalizeState_ShopWait() { }


/**********************************************************************/
// STATE_StarCoin : Wait for the user to exit the Star Coin screen.
void dScKoopatlas_c::initializeState_CoinsWait() { }

void dScKoopatlas_c::executeState_CoinsWait() {
    if (!mpStarCoins->mIsVisible) {
        mStateMgr.changeState(StateID_Normal);
        mpPlayer->mScaleMode = daWMPlayer_c::MODE_GROW;
        mpHud->unhideAll();
    }
}

void dScKoopatlas_c::finalizeState_CoinsWait() { }

/**********************************************************************/
// STATE_SaveOpen : Waiting for the "Save?" YesNoWindow to open
void dScKoopatlas_c::initializeState_SaveOpen() { }

void dScKoopatlas_c::executeState_SaveOpen() {
    if (!mpYesNoWindow->mIsAnimating) {
        mStateMgr.changeState(StateID_SaveSelect);
    }
}

void dScKoopatlas_c::finalizeState_SaveOpen() { }

/**********************************************************************/
// STATE_SaveSelect : Let the user choose an option on the
// 	"Save?" YesNoWindow.
void dScKoopatlas_c::initializeState_SaveSelect() { }

void dScKoopatlas_c::executeState_SaveSelect() {
    int pressed = dGameKey_c::m_instance->mRemocon[0]->mTriggeredButtons;

    if (pressed & WPAD_BUTTON_UP) {
        // Select "OK!"
        mpYesNoWindow->setCursorPos(1);

    } else if (pressed & WPAD_BUTTON_DOWN) {
        // Select "Cancel"
        mpYesNoWindow->setCursorPos(0);

    } else if (pressed & (WPAD_BUTTON_A | WPAD_BUTTON_2)) {
        // Pick the current option
        mpYesNoWindow->mHitButton = true;

        if (mpYesNoWindow->getCursorPos() != 1) {
            mpYesNoWindow->mHideBG = true;
        }
        mStateMgr.changeState(StateID_SaveWindowClose);
    } else {
        // Cancel using B or 1
        if (dGameCom::chkCancelButton(0)) {
            mpYesNoWindow->mCancel = true;
            mpYesNoWindow->setCursorPos(1);
            mStateMgr.changeState(StateID_SaveWindowClose);
        }
    }
}

void dScKoopatlas_c::finalizeState_SaveSelect() { }

/**********************************************************************/
// STATE_SaveWindowClose : Process the user's chosen option on the
// 	"Save?" YesNoWindow. Also, wait for the animation to be complete.
void dScKoopatlas_c::initializeState_SaveWindowClose() { }

void dScKoopatlas_c::executeState_SaveWindowClose() {
    if (!mpYesNoWindow->getIsActive()) {
        if (mpYesNoWindow->getCursorPos() == 1) {
            mStateMgr.changeState(StateID_Normal);
            mpPlayer->mScaleMode = daWMPlayer_c::MODE_GROW;
            mpHud->unhideAll();
        } else {
            mStateMgr.changeState(StateID_SaveDo);
            startNandSave(nullptr, false);
        }
    }
}

void dScKoopatlas_c::finalizeState_SaveWindowClose() { }

/**********************************************************************/
// STATE_SaveDo : Save the game.
void dScKoopatlas_c::initializeState_SaveDo() { }

void dScKoopatlas_c::executeState_SaveDo() {
    if (!dSaveMng_c::m_instance->isNandBusy()) {
        if (dNandThread_c::m_instance->mError == 0) {
            mpYesNoWindow->setType(dYesNoWindow_c::SAVED);
            mStateMgr.changeState(StateID_SaveEndWindow);
        } else {
            mStateMgr.changeState(StateID_SaveError);
        }
    }
}

void dScKoopatlas_c::finalizeState_SaveDo() { }

/**********************************************************************/
// STATE_SaveEndWindow : Handle the Save End window.
void dScKoopatlas_c::initializeState_SaveEndWindow() { }

void dScKoopatlas_c::executeState_SaveEndWindow() {
    int pressed = dGameKey_c::m_instance->mRemocon[0]->mTriggeredButtons;

    if (!mpYesNoWindow->mIsAnimating) {
        if (pressed & (WPAD_BUTTON_A | WPAD_BUTTON_2)) {
            mpYesNoWindow->mHitButton = true;
            mStateMgr.changeState(StateID_SaveEndCloseWait);
        }
    }
}

void dScKoopatlas_c::finalizeState_SaveEndWindow() { }

/**********************************************************************/
// STATE_SaveEndCloseWait : Wait for the Save End window to close.
void dScKoopatlas_c::initializeState_SaveEndCloseWait() { }

void dScKoopatlas_c::executeState_SaveEndCloseWait() {
    if (!mpYesNoWindow->mIsAnimating) {
        mStateMgr.changeState(StateID_Normal);
        mpPlayer->mScaleMode = daWMPlayer_c::MODE_GROW;
        mpHud->unhideAll();
    }
}

void dScKoopatlas_c::finalizeState_SaveEndCloseWait() { }

#ifndef REMOVE_QUICK_SAVE
/**********************************************************************/
// STATE_QuickSaveOpen : Waiting for the "Save?" YesNoWindow to open
void dScKoopatlas_c::initializeState_QuickSaveOpen() { }

void dScKoopatlas_c::executeState_QuickSaveOpen() {
    if (!mpYesNoWindow->mIsAnimating) {
        mStateMgr.changeState(StateID_QuickSaveSelect);
    }
}

void dScKoopatlas_c::finalizeState_QuickSaveOpen() { }

/**********************************************************************/
// STATE_QuickSaveSelect : Let the user choose an option on the
// 	"Save?" YesNoWindow.
void dScKoopatlas_c::initializeState_QuickSaveSelect() { }

void dScKoopatlas_c::executeState_QuickSaveSelect() {
    int pressed = dGameKey_c::m_instance->mRemocon[0]->mTriggeredButtons;

    if (pressed & WPAD_BUTTON_UP) {
        // Select "OK!"
        mpYesNoWindow->setCursorPos(1);

    } else if (pressed & WPAD_BUTTON_DOWN) {
        // Select "Cancel"
        mpYesNoWindow->setCursorPos(0);

    } else if (pressed & (WPAD_BUTTON_A | WPAD_BUTTON_2)) {
        // Pick the current option
        mpYesNoWindow->mHitButton = true;

        if (mpYesNoWindow->getCursorPos() != 1) {
            mpYesNoWindow->mHideBG = true;
        }
        mStateMgr.changeState(StateID_QuickSaveWindowClose);
    } else {
        // Cancel using B or 1
        if (dGameCom::chkCancelButton(0)) {
            mpYesNoWindow->mCancel = true;
            mpYesNoWindow->setCursorPos(1);
            mStateMgr.changeState(StateID_QuickSaveWindowClose);
        }
    }
}

void dScKoopatlas_c::finalizeState_QuickSaveSelect() { }

/**********************************************************************/
// STATE_QuickSaveWindowClose : Process the user's chosen option on
// 	the "Save?" YesNoWindow. Also, wait for the animation to be complete
void dScKoopatlas_c::initializeState_QuickSaveWindowClose() { }

void dScKoopatlas_c::executeState_QuickSaveWindowClose() {
    if (!mpYesNoWindow->getIsActive()) {
        if (mpYesNoWindow->getCursorPos() == 1) {
            mStateMgr.changeState(StateID_Normal);
            mpPlayer->mScaleMode = daWMPlayer_c::MODE_GROW;
            mpHud->unhideAll();
        } else {
            mStateMgr.changeState(StateID_QuickSaveDo);
            startNandSave(nullptr, true);
        }
    }
}

void dScKoopatlas_c::finalizeState_QuickSaveWindowClose() { }

/**********************************************************************/
// STATE_QuickSaveDo : Save the game.
void dScKoopatlas_c::initializeState_QuickSaveDo() { }

void dScKoopatlas_c::executeState_QuickSaveDo() {
    if (!dSaveMng_c::m_instance->isNandBusy()) {
        if (dNandThread_c::m_instance->mError == 0) {
            mpYesNoWindow->setType(dYesNoWindow_c::QUICK_SAVED);
            mStateMgr.changeState(StateID_QuickSaveEndWindow);
        } else {
            mStateMgr.changeState(StateID_SaveError);
        }
    }
}

void dScKoopatlas_c::finalizeState_QuickSaveDo() { }

// STATE_QuickSaveEndWindow : Handle the Save End window.
void dScKoopatlas_c::initializeState_QuickSaveEndWindow() { }

void dScKoopatlas_c::executeState_QuickSaveEndWindow() {
    int pressed = dGameKey_c::m_instance->mRemocon[0]->mTriggeredButtons;

    if (!mpYesNoWindow->mIsAnimating) {
        if (pressed & (WPAD_BUTTON_A | WPAD_BUTTON_2)) {
            mpYesNoWindow->mHitButton = true;
            mpYesNoWindow->mKeepOpen = true;
            mStateMgr.changeState(StateID_QuickSaveEndCloseWait);
        }
    }
}

void dScKoopatlas_c::finalizeState_QuickSaveEndWindow() { }

void dScKoopatlas_c::initializeState_QuickSaveEndCloseWait() { }

void dScKoopatlas_c::executeState_QuickSaveEndCloseWait() {
    if (!mpYesNoWindow->mIsAnimating) {
        if (mpYesNoWindow->getCursorPos() == 1) {
            mStateMgr.changeState(StateID_Normal);
            mpPlayer->mScaleMode = daWMPlayer_c::MODE_GROW;
            mpHud->unhideAll();
        } else {
            mStateMgr.changeState(StateID_Limbo);
            dScRestartCrsin_c::startTitle(0, false);
        }
    }
}

void dScKoopatlas_c::finalizeState_QuickSaveEndCloseWait() { }
#endif

void dScKoopatlas_c::initializeState_SaveError() { }

void dScKoopatlas_c::executeState_SaveError() { }

void dScKoopatlas_c::finalizeState_SaveError() { }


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

// TODO: This could most likely be replaced with
// whatever the debug config parser uses
u32 dScKoopatlas_c::iterateMapList(mapListCallback callback, u32 userData, int *ptrIndex) {
    u8 *ptr = (u8*)mListLoader.getBuffer();
    u8 *strStart = ptr;
    u8 *end = ptr + mListLoader.getSize();
    int index = 0;

    while (true) {
        u8 chr = *ptr;
        if (chr == 13) {
            *ptr = 0;
            ++ptr;
            continue;
        }

        if (chr == 10 || chr == 0 || ptr >= end) {
            if (strStart == ptr) {
                // Blank string, ignore
                ++strStart;
                ++ptr;
                continue;
            }

            // Change the linefeed to a NUL so we can use the line as a C string later
            if (ptr < end)
                *ptr = 0;

            u32 ret = callback(userData, (const char*)strStart, ptr - strStart, index);
            if (ptrIndex)
                *ptrIndex = index;
            if (ret > 0)
                return ret;

            strStart = ++ptr;
            ++index;

            if (ptr >= end)
                break;

        } else {
            ++ptr;
        }
    }

    return 0;
}

static u32 _cb_getIndex(u32 userData, const char *str, int size, int index) {
    if (index == userData)
        return (u32)str;
    else
        return 0;
}

static u32 _cb_searchName(u32 userData, const char *str, int size, int index) {
    if (strncmp(str, (const char*)userData, size) == 0)
        return (u32)(index+1);
    else
        return 0;
}

const char *dScKoopatlas_c::getMapNameForIndex(int index) {
    return (const char *)iterateMapList(&_cb_getIndex, (u32)index, 0);
}

int dScKoopatlas_c::getIndexForMapName(const char *name) {
    return ((int)iterateMapList(&_cb_searchName, (u32)name, 0)) - 1;
}


void dScKoopatlas_c::showSaveWindow() {
    mpHud->hideAll();
    mStateMgr.changeState(StateID_SaveOpen);
    mpYesNoWindow->setType(dYesNoWindow_c::SAVE);
}

static const wchar_t *completionMsgs[] = {
    L"The most erudite of Buttocks",
    L"You've collected all of\nthe \x0B\x014F\xBEEF Star Coins in\n",
#ifdef FALLING_LEAF
    L"You've gotten all of the\nexits in Newer Falling Leaf!",
    L"You've done everything there\nis to do in the game!\nYou're a super player!\nThanks for playing!",
#else
    L"You have gotten every \x0B\x013B\xBEEF exit\nin",
    L"You have gotten everything\nin",
#endif
    L"You have collected all the\nnecessary \x0B\x014F\xBEEF coins to enter\nthe Special World!",
    L"You have collected all the \x0B\x014F\xBEEF Star\nCoins in the game!",
    L"You've found every \x0B\x013B\xBEEF exit in the\ngame!",
    L"You've completed everything in\nNEWER SUPER MARIO BROS. Wii!\n\nWe present to you a new quest.\nTry pressing \x0B\x0122\xBEEF and \x0B\x0125\xBEEF\n on the Star Coin menu."
};

void dScKoopatlas_c::initializeState_CompletionMsg() {
    OSReport("CompletionMsg beginning with type %d\n", mPathManager.mCompletionType);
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
    mAdjustYesNoText = 10; // hacky shit
}

void dScKoopatlas_c::finalizeState_CompletionMsg() {
    mPathManager.mIsCompletionMessagePending = false;
    mPathManager.mCompletionType = 0;
}

void dScKoopatlas_c::executeState_CompletionMsg() {
    // hacky shit
    if (mAdjustYesNoText > 0) {
        mAdjustYesNoText--;

        int type = mPathManager.mCompletionType;

        const wchar_t *baseText = completionMsgs[type];
        // Used when we assemble a dynamic message
        wchar_t text[512];

#ifndef FALLING_LEAF
        if (type >= CMP_MSG_COINS && type <= CMP_MSG_WORLD) {
            // Title
            int w = mPathManager.mCompletionWorldNo;
            int l = ((w == 5) || (w == 7)) ? 101 : 100;
            dLevelInfo_c::entry_s *titleEntry = dLevelInfo_c::s_info.searchByDisplayNum(w, l);
            const char *title = dLevelInfo_c::s_info.getNameForLevel(titleEntry);

            // Assemble the string
            wcscpy(text, baseText);
            int pos = wcslen(text);

            text[pos++] = ' ';

            while (*title) {
                char chr = *(title++);
                if (chr != '-') {
                    text[pos++] = chr;
                }
            }

            text[pos++] = '!';
            text[pos++] = 0;
            baseText = text;
        }
#endif
        mpYesNoWindow->getQuestion()->SetString(baseText, 0);
        mpYesNoWindow->getQuestionS()->SetString(baseText, 0);
    }

    if (!mpYesNoWindow->mIsAnimating) {
        if (dGameKey_c::m_instance->mRemocon[0]->mTriggeredButtons & (WPAD_BUTTON_A | WPAD_BUTTON_2)) {
            mpYesNoWindow->mCancel = true;
            mStateMgr.changeState(StateID_CompletionMsgHideWait);
        }
    }
}

void dScKoopatlas_c::initializeState_CompletionMsgHideWait() { }

void dScKoopatlas_c::executeState_CompletionMsgHideWait() {
    if (!mpYesNoWindow->getIsActive())
        mStateMgr.changeState(StateID_Normal);
}

void dScKoopatlas_c::finalizeState_CompletionMsgHideWait() { }

void LoadMapScene() {
    d3d::createLightMgr(EGG::Heap::sCurrentHeap, 36, 8, 2, false, 0);
    EGG::LightManager *lightMgr = m3d::getLightMgr(0);
    
    nw4r::g3d::ResFile file(dResMng_c::m_instance->getRes("Env_world", "scene/scene.brres"));
    nw4r::g3d::ResAnmScn anmScn = file.GetResAnmScn("MainSelect");
    anmScn.Bind(anmScn);

    lightMgr->LoadScnLightInner(anmScn, 0.0f, -1, 3);

    // Now get the lighting
    nw4r::g3d::ResFile resBlight(dResMng_c::m_instance->getRes("Env_world", "light/W8.blight"));
    lightMgr->LoadBinary(resBlight.ptr());

    nw4r::g3d::ResFile resBlmap(dResMng_c::m_instance->getRes("Env_world", "light/W8.blmap"));
    lightMgr->ltMgr->LoadBinary(resBlmap.ptr());
}

void NewerMapDrawFunc() {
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
