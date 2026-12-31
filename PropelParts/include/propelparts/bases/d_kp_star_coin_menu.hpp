#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_s_koopatlas.hpp>
#include <game/sLib/s_State.hpp>
#include <game/sLib/s_StateMethodUsr_FI.hpp>

class dKpStarCoinMenu_c : public dBase_c {
public:
    enum ANIMS_e {
        SHOW_ALL = 0,
        SHOW_SECTION,
        HIDE_SECTION,
        SHOW_LEFT_ARROW,
        HIDE_LEFT_ARROW,
        SHOW_RIGHT_ARROW,
        HIDE_RIGHT_ARROW
    };

    enum CONSTANTS_e {
        ROW_NUM = 9,
        COLUMN_NUM = 2,
        SHINE_NUM = 5,
        MAX_SECTION_NUM = 64,
    };

    dKpStarCoinMenu_c();

    int create();
    int doDelete();
    int execute();
    int draw();

    void openWindow();

    void setLeftArrowDisp(bool value);
    void setRightArrowDisp(bool value);

    bool chkAllowLeftScroll() const;
    bool chkAllowRightScroll() const;

    void setInfo();
    void setSectionInfo();

    STATE_FUNC_DECLARE(dKpStarCoinMenu_c, Hidden);
    STATE_FUNC_DECLARE(dKpStarCoinMenu_c, ShowWait);
    STATE_FUNC_DECLARE(dKpStarCoinMenu_c, ShowSectionWait);
    STATE_FUNC_DECLARE(dKpStarCoinMenu_c, Wait);
    STATE_FUNC_DECLARE(dKpStarCoinMenu_c, HideSectionWait);
    STATE_FUNC_DECLARE(dKpStarCoinMenu_c, HideWait);

    LytBase_c mLayout;
    sFStateMgr_c<dKpStarCoinMenu_c, sStateMethodUsr_FI_c> mStateMgr;

    nw4r::lyt::Picture
        *Shine[COLUMN_NUM][SHINE_NUM],
        *CoinOutline[COLUMN_NUM][ROW_NUM][3],
        *Coin[COLUMN_NUM][ROW_NUM][3],
        *DPadLeft, *DPadRight;

    LytTextBox_c
        *LevelName[COLUMN_NUM][ROW_NUM],
        *LeftTitle, *RightTitle,
        *TotalCoinCount, *UnspentCoinCount,
        *EarnedCoinCount, *EarnedCoinMax;

    int mCurrSection;
    int mCurrSectionIdx;
    int mAvailableSectionNum;
    u8 mSectionIndices[MAX_SECTION_NUM];

    bool mHasLayoutLoaded;
    bool mIsVisible;

    bool mIsArrowVisibleL;
    bool mIsArrowVisibleR;
    bool mDoExit;

    static dKpStarCoinMenu_c *m_instance;
};
#endif
