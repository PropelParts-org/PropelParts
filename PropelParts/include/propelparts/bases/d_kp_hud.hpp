#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_s_koopatlas.hpp>
#include <propelparts/bases/d_tex_map_colouriser.hpp>
#include <game/bases/d_lytbase.hpp>

class dWMHud_c : public dBase_c {
public:
    enum FLAG_STATE_e {
        HIDDEN = 0,
        VISIBLE,
        FADED
    };

    enum ANIMS_e {
        SHOW_LIVES = 0,
        SHOW_HEADER,
        SHOW_FOOTER,
        HIDE_ALL,
        UNHIDE_ALL,
    };

    dWMHud_c();

    int create();
    int doDelete();
    int execute();
    int draw();

    void loadInitially();

    void enteredNode(dKPNode_s *node = nullptr);
    void leftNode();

    void hideFooter();
    void showFooter();

    void setupLives();

    void hideAll();
    void unhideAll();

private:
    void playShowAnim(int animID);
    void playHideAnim(int animID);
    void loadHeaderInfo();

    void controllerConnectCheck();

    void loadFooterInfo();

public:
    LytBase_c mLayout;

private:
    dTexMapColouriser_c mHeaderColor;
    dTexMapColouriser_c mFooterColor;

    nw4r::lyt::Pane
        *N_IconPosXP_00[4];

    nw4r::lyt::Picture
        *Header_Centre, *Header_Right, *Footer,
        *NormalExitFlag, *SecretExitFlag,
        *StarCoinOff[3],
        *StarCoinOn[3],
        *P_marioFace_00, *P_luigiFace_00,
        *P_BkinoFace_00, *P_YkinoFace_00,
        *Star[3];

    LytTextBox_c
        *LevelName, *LevelNameS,
        *LevelNumber, *LevelNumberS,
        *WorldName, *WorldNameS,
        *StarCoinCounter,
        *T_lifeNumber[4],
        *ItemsButtonInfo;

    dKPNode_s *mpHeaderNode;

    int mCurrController;

    bool mDispHeader;
    bool mDispFooter;
    bool mIsFooterVisible;

public:
    bool mHasLayoutLoaded;
    bool mAfterInitialLoad;

    bool mSetRest;
    bool mSetCoinNum;

    static dWMHud_c *m_instance;
};
#endif
