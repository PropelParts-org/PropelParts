#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_s_koopatlas.hpp>
#include <game/sLib/s_State.hpp>
#include <game/sLib/s_StateMethodUsr_FI.hpp>

class dWMStarCoin_c : public dBase_c {
public:
    enum Animation {
        SHOW_ALL = 0,
        SHOW_SECTION,
        HIDE_SECTION,
        SHOW_LEFT_ARROW,
        HIDE_LEFT_ARROW,
        SHOW_RIGHT_ARROW,
        HIDE_RIGHT_ARROW
    };

    enum _Constants {
        ROW_COUNT = 9,
        COLUMN_COUNT = 2,
        SHINE_COUNT = 5,
        MAX_SECTION_COUNT = 16,
    };

    dWMStarCoin_c();

    int create();
    int doDelete();
    int execute();
    int draw();

    void show();

    bool canScrollLeft() const;
    bool canScrollRight() const;
    void loadInfo();
    void loadSectionInfo();

    void showLeftArrow();
    void showRightArrow();
    void hideLeftArrow();
    void hideRightArrow();
    void setLeftArrowVisible(bool value);
    void setRightArrowVisible(bool value);

    void showSecretMessage(const wchar_t *title, const wchar_t **body, int lineCount, const wchar_t **body2 = 0, int lineCount2 = 0);

    STATE_FUNC_DECLARE(dWMStarCoin_c, Hidden);
    STATE_FUNC_DECLARE(dWMStarCoin_c, ShowWait);
    STATE_FUNC_DECLARE(dWMStarCoin_c, ShowSectionWait);
    STATE_FUNC_DECLARE(dWMStarCoin_c, Wait);
    STATE_FUNC_DECLARE(dWMStarCoin_c, HideSectionWait);
    STATE_FUNC_DECLARE(dWMStarCoin_c, HideWait);

    LytBase_c mLayout;
    sFStateMgr_c<dWMStarCoin_c, sStateMethodUsr_FI_c> mStateMgr;

    nw4r::lyt::Picture
        *Shine[COLUMN_COUNT][SHINE_COUNT],
        *CoinOutline[COLUMN_COUNT][ROW_COUNT][3],
        *Coin[COLUMN_COUNT][ROW_COUNT][3],
        *DPadLeft, *DPadRight;

    LytTextBox_c
        *LevelName[COLUMN_COUNT][ROW_COUNT],
        *LeftTitle, *RightTitle,
        *TotalCoinCount, *UnspentCoinCount,
        *EarnedCoinCount, *EarnedCoinMax,
        *BtnBackText;

    int mCurrSection;
    int mCurrSectionIdx;
    int mSectionIndices[MAX_SECTION_COUNT];
    int mAvailableSectionNum;
    
    bool mHasLayoutLoaded;
    bool mIsVisible;

    bool mIsArrowVisibleL;
    bool mIsArrowVisibleR;
    bool mDoExit;

    static dWMStarCoin_c *m_instance;
};
#endif
