#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_s_koopatlas.hpp>
#include <propelparts/bases/d_tex_map_color.hpp>
#include <game/bases/d_lytbase.hpp>

class dKpMapHud_c : public dBase_c {
public:
    enum FLAG_STATE_e {
        HIDDEN,
        VISIBLE,
        FADED
    };

    enum ANIMS_e {
        SHOW_LIVES,
        SHOW_HEADER,
        SHOW_FOOTER,
        HIDE_ALL,
        UNHIDE_ALL
    };

    dKpMapHud_c();

    int create();
    int doDelete();
    int execute();
    int draw();

    void initMapHud();

    void entryNode(dKPNode_s *node = nullptr);
    void exitNode();

    void onHudDisp();
    void offHudDisp();

    void onFooterDisp();
    void offFooterDisp();

private:
    void onAnimDisp(int animID);
    void offAnimDisp(int animID);

    void setHeaderInfo();
    void setFooterInfo();

    void setRestDisp();

    void controllerConnectCheck();

    LytBase_c mLayout;
    dTexMapColor_c mHeaderColor;
    dTexMapColor_c mFooterColor;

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
    bool mAfterInit;

    bool mSetRest;
    bool mSetCoinNum;

    static dKpMapHud_c *m_instance;
};
#endif
