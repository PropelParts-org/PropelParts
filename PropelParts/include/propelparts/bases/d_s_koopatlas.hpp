#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <game/bases/d_dvd.hpp>
#include <game/bases/d_continue.hpp>
#include <game/bases/d_course_select_menu.hpp>
#include <game/bases/d_easy_pairing.hpp>
#include <game/bases/d_number_of_people_change.hpp>
#include <game/bases/d_scene.hpp>
#include <game/bases/d_SelectCursor.hpp>
#include <game/bases/d_stock_item.hpp>
#include <game/bases/d_yes_no_window.hpp>
#include <game/sLib/s_State.hpp>
#include <game/sLib/s_StateMethodUsr_FI.hpp>
#include <nw4r/ut/ut_CharStrmReader.h>

#include <propelparts/bases/d_level_info.hpp>
#include <propelparts/bases/d_kp_camera.hpp>
#include <propelparts/bases/d_kp_map_data.hpp>
#include <propelparts/bases/d_kp_map.hpp>
#include <propelparts/bases/d_a_kp_player.hpp>
#include <propelparts/bases/d_kp_shop.hpp>
#include <propelparts/bases/d_kp_star_coin_menu.hpp>
#include <propelparts/bases/d_kp_hud.hpp>
#include <propelparts/bases/d_kp_path_manager.hpp>
#include <propelparts/bases/d_kp_music.hpp>

#define WM_DEBUGGING
//#define WM_SPAMMY_DEBUGGING

#ifdef WM_DEBUGGING
#define MapReport OSReport
#else
#define MapReport(...)
#endif

#ifdef WM_SPAMMY_DEBUGGING
#define SpammyReport OSReport
#else
#define SpammyReport(...)
#endif

void dScKoopatlas_c_painter();

void startNandSave(void *, bool isQuickNandSave);

class daWMPlayer_c;
class dWMMap_c;
class dKpMapHud_c;
class dWMShop_c;
class dKpStarCoinMenu_c;
class dKpCamera_c;

class dScKoopatlas_c : public dScene_c {
public:
    dScKoopatlas_c();

    virtual int create();
    virtual int doDelete();
    virtual int execute();

    bool chkExecute(bool doStateCheck);

    void startGame(dLevelInfo_c::entry_s *level);

    void parseMapList(nw4r::ut::CharStrmReader *reader, void *bufEnd);
    const char *getMapNameForIndex(int index);
    int getIndexForMapName(const char *name);

    void initLightScene();

    void openWindow(int soundID);
    void closeWindow();

    void showSaveWindow();
    void startMusic();

    STATE_FUNC_DECLARE(dScKoopatlas_c, ContinueWait);
    STATE_FUNC_DECLARE(dScKoopatlas_c, KeyWait);
    STATE_FUNC_DECLARE(dScKoopatlas_c, CourseSelectMenu);
    STATE_FUNC_DECLARE(dScKoopatlas_c, TitleConfirmOpenWait);
    STATE_FUNC_DECLARE(dScKoopatlas_c, TitleConfirmSelect);
    STATE_FUNC_DECLARE(dScKoopatlas_c, TitleConfirmHitWait);
    STATE_FUNC_DECLARE(dScKoopatlas_c, PlayerChangeWait);
    STATE_FUNC_DECLARE(dScKoopatlas_c, EasyPairingWait);
    STATE_FUNC_DECLARE(dScKoopatlas_c, StockItemWait);
    STATE_FUNC_DECLARE(dScKoopatlas_c, ShopWait);
    STATE_FUNC_DECLARE(dScKoopatlas_c, CoinsWait);
    STATE_FUNC_DECLARE(dScKoopatlas_c, CompletionMsg);
    STATE_FUNC_DECLARE(dScKoopatlas_c, CompletionMsgHideWait);
    STATE_FUNC_DECLARE(dScKoopatlas_c, SaveWindowOpen);
    STATE_FUNC_DECLARE(dScKoopatlas_c, SaveSelect);
    STATE_FUNC_DECLARE(dScKoopatlas_c, SaveWindowClose);
    STATE_FUNC_DECLARE(dScKoopatlas_c, SaveDo);
    STATE_FUNC_DECLARE(dScKoopatlas_c, SaveEndWindow);
    STATE_FUNC_DECLARE(dScKoopatlas_c, SaveEndCloseWait);
    STATE_FUNC_DECLARE(dScKoopatlas_c, SaveError);
    STATE_FUNC_DECLARE(dScKoopatlas_c, NextSceneWait);

    sPhase_c mInitPhase;
    sFStateMgr_c<dScKoopatlas_c, sStateMethodUsr_FI_c> mStateMgr;

    dCourseSelectMenu_c *mpCourseSelectMenu;
    dSelectCursor_c *mpSelectCursor;
    dNumberOfPeopleChange_c *mpNumberPeopleChange;
    dYesNoWindow_c *mpYesNoWindow;
    dContinue_c *mpContinue;
    dStockItem_c *mpStockItem;
    dStockItemShadow_c *mpStockItemShadow;
    dEasyPairing_c *mpEasyPairing;

    daWMPlayer_c *mpPlayer;
    dKpMapHud_c *mpMapHud;
    dWMMap_c *mpMap;
    dWMShop_c *mpShop;
    dKpStarCoinMenu_c *mpStarCoins;

    int mCurrMapID;
    const char *mpMapPath;
    dKPMapData_c mMapData;
    dWMPathManager_c mPathManager;

    dDvd::loader_c mListLoader;

    bool mIsFirstPlay;
    bool mAfterKamekCutscene;
    bool mAfterW8Castle;
    bool mIsEndingScene;

    bool mIsWarpZone;
    bool mMusicPersist;
    bool mIsLoadFromGameSetup;
    bool mIsQuickSave;

    bool mSetCompletionMessage;

    static dScKoopatlas_c *m_instance;

    static int sc_mapPathNum;
    static const char *sc_mapPaths[64];

    ACTOR_PARAM_CONFIG(NewGame, 31, 1);
    ACTOR_PARAM_CONFIG(AfterKamekCS, 30, 1);
    ACTOR_PARAM_CONFIG(EndingScene, 29, 1);
    ACTOR_PARAM_CONFIG(MapChange, 28, 1);
    ACTOR_PARAM_CONFIG(ExitDestID, 20, 8);
    ACTOR_PARAM_CONFIG(PromptSave, 19, 1);
    ACTOR_PARAM_CONFIG(CheckedForAutoWalk, 18, 1);
    ACTOR_PARAM_CONFIG(IsAutoWalk, 17, 1);
};
#endif
