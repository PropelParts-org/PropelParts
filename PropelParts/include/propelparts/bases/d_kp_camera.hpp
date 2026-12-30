#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_s_koopatlas.hpp>
#include <lib/egg/gfxe/eggScreen.h>
#include <lib/egg/gfxe/eggLookAtCamera.h>
#include <lib/egg/gfxe/eggOrthoData.h>

class dKpCamera_c : public dBase_c {
public:
    dKpCamera_c();

    int create();
    int execute();
    int draw();

    void calcScreen();
    void calcCamera();
    void setCamera();

    void setCamPosTarget(float posZ);

    void panToBounds(float left, float top, float right, float bottom);
    void panToPosition(float x, float y, float zoom);

    inline void setPos(float x, float y) {
        mPosX = x;
        mPosY = y;
    }

    EGG::Screen mScreen;
    EGG::LookAtCamera mCamera0;

    EGG::OrthoData mOrtho;
    EGG::LookAtCamera mCamera1;

    nw4r::math::VEC3 mCamPos;
    nw4r::math::VEC3 mTarget;
    nw4r::math::VEC3 mCamUp;

    float mPosX;
    float mPosY;
    float mZoomLevel;
    float mZoomDivisor;

    float mScreenLeft;
    float mScreenTop;
    float mScreenWidth;
    float mScreenHeight;

    bool mFollowPlayer;
    bool mIsPanning;

    mVec2_c mPanFrom;
    mVec2_c mPanTo;

    float mPanFromZoom;
    float mPanToZoom;
    float mPanCurrStep;
    float mPanStepNum;

    static dKpCamera_c *m_instance;
};
#endif
