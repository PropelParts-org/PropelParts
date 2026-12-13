#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_s_koopatlas.hpp>
#include <lib/egg/gfxe/eggScreen.h>
#include <lib/egg/gfxe/eggLookAtCamera.h>
#include <lib/egg/gfxe/eggOrthoData.h>

#define STD_ZOOM 2.8f

class dWorldCamera_c : public dBase_c {
public:
    dWorldCamera_c();

    int create();
    int execute();
    int draw();

    void calculateScreenGeometry();

    void panToBounds(float left, float top, float right, float bottom);
    void panToPosition(float x, float y, float zoom=STD_ZOOM);

    void setPosTarget(float posZ);
    void generateCameraMatrices();
    void updateCameras();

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

    static dWorldCamera_c *m_instance;
};
#endif
