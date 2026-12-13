#include <kamek.h>
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_kp_camera.hpp>
#include <game/bases/d_game_com.hpp>
#include <game/bases/d_screen.hpp>
#include <game/mLib/m_3d/global.hpp>
#include <game/mLib/m_video.hpp>
#include <lib/revolution/VI.h>

#define SMOOTHSTEP(x) ((x) * (x) * (3 - 2 * (x)))

template <typename T>
inline T max(T one, T two) { return (one > two) ? one : two; }

dWorldCamera_c *dWorldCamera_c::m_instance = nullptr;

dWorldCamera_c *dWorldCamera_c_classInit() {
    dWorldCamera_c *c = new dWorldCamera_c;
    dWorldCamera_c::m_instance = c;
    return c;
}

// Replace WORLD_CAMERA actor
kmWritePointer(0x8098EEC8, &dWorldCamera_c_classInit);

dWorldCamera_c::dWorldCamera_c() {
    mVec3_c camPos(0.0f, 10.0f, 0.0f);
    mVec3_c target(0.0f, 10.0f, 0.0f);
    mVec3_c camUp(0.0f, 10.0f, 0.0f);
    
    mCamera0.mCamPos = camPos;
    mCamera0.mTarget = target;
    mCamera0.mCamUp = camUp;

    mCamera1.mCamPos = camPos;
    mCamera1.mTarget = target;
    mCamera1.mCamUp = camUp;

    mCamPos = nw4r::math::VEC3(0.0f, 0.0f, 1.0f);
    mCamUp = nw4r::math::VEC3(0.0f, 1.0f, 0.0f);

    mOrtho.mOrthoNear = -20000.0f;
    mOrtho.mOrthoFar = 20000.0f;

    mPosX = 416;
    mPosY = -224;
    mZoomLevel = STD_ZOOM;

    mFollowPlayer = true;
}

int dWorldCamera_c::create() {
    mScreen.mProjType = EGG::Frustum::PROJ_ORTHO;
    mScreen.mFlags |= 1;

    EGG::Screen::TVModeInfo *tvMode = &EGG::Screen::sTVModeInfo[EGG::Screen::sTVMode];
    mScreen.mSize.x = tvMode->height;
    mScreen.mSize.y = tvMode->width;
    mScreen.mNearZ = 1.0f;
    mScreen.mFarZ = 20000.0f;

    if (mScreen.mCanvasMode != EGG::Frustum::CANVASMODE_1) {
        mScreen.mFlags |= 1;
        mScreen.mCanvasMode = EGG::Frustum::CANVASMODE_1;
    }

    setPosTarget(10000.0);
    generateCameraMatrices();
    updateCameras();

    return true;
}

int dWorldCamera_c::execute() {
    if (dScKoopatlas_c::m_instance->mIsWarpZone) {
        mPosX = 2040.0f;
        mPosY = -1460.0f;
        mZoomLevel = 3.4f;

    } else if (mIsPanning) {
        // Calculate where we are
        float stepRatio = mPanCurrStep / mPanStepNum;
        stepRatio = 1.0f - SMOOTHSTEP(stepRatio);
        //OSReport("PAN: Step %f / %f ---- Ratio: %f", panCurrentStep, panTotalSteps, stepRatio);
        //OSReport("From %f, %f to %f, %f --- Zoom: %f to %f\n", mPanFrom.x, mPanFrom.y, mPanTo.x, mPanTo.y, mPanFromZoom, mPanToZoom);

        mPosX = (mPanFrom.x * stepRatio) + (mPanTo.x * (1.0f - stepRatio));
        mPosY = (mPanFrom.y * stepRatio) + (mPanTo.y * (1.0f - stepRatio));
        mZoomLevel = (mPanFromZoom * stepRatio) + (mPanToZoom * (1.0f - stepRatio));
        //OSReport("Calculated: %f, %f with zoom %f\n", mPosX, mPosY, mZoomLevel);

        mPanCurrStep += 1.0f;

        if (mPanCurrStep > mPanStepNum) {
            // YAY, we reached the end
            mIsPanning = false;
            mPosX = mPanTo.x;
            mPosY = mPanTo.y;
            mZoomLevel = mPanToZoom;
        }

    } else if (mFollowPlayer) {
        /*daWMPlayer_c *player = daWMPlayer_c::instance;
        mPosX = player->pos.x;
        mPosY = player->pos.y;*/
    }

    calculateScreenGeometry();
    setPosTarget(10000.0f);
    generateCameraMatrices();
    updateCameras(); 
    return true;
}

void dWorldCamera_c::panToBounds(float left, float top, float right, float bottom) {
    // Pad it a bit
    left -= 64.0f;
    right += 64.0f;
    top -= 48.0f;
    bottom += 48.0f;

    //OSReport("Panning camera to bounds %f,%f to %f,%f\n", left, top, right, bottom);

    // Figure out the centre x/y we want
    float width = right - left;
    float height = bottom - top;

    float desiredCentreX = left + (width * 0.5f);
    float desiredCentreY = -(top + (height * 0.5f));

    //OSReport("Size: %f x %f ; Desired Centre: %f, %f\n", width, height, desiredCentreX, desiredCentreY);

    // Our default zoom is 2.8
    float minScreenWidth = mVideo::l_rayoutWidthF * 1.2f;
    float minScreenHeight = mVideo::l_rayoutHeightF * 1.2f;
    float maxScreenWidth = mVideo::l_rayoutWidthF * 4.0f;
    float maxScreenHeight = mVideo::l_rayoutHeightF * 4.0f;

    //OSReport("Screen Sizes: Minimum possible %f x %f ; Maximum possible %f x %f\n", minScreenWidth, minScreenHeight, maxScreenWidth, maxScreenHeight);

    // First off, gotta cap it to the ratio
    float screenRatio = mVideo::l_rayoutWidthF / mVideo::l_rayoutHeightF;
    float boundsRatio = width / height;
    float correctedWidth = width, correctedHeight = height;
    float desiredZoomLevel;
    //OSReport("Actual screen size is %f x %f --- Screen Ratio: %f, Bounds Ratio: %f\n", mVideo::l_rayoutWidthF, mVideo::l_rayoutHeightF, screenRatio, boundsRatio);

    float widthScale = width / mVideo::l_rayoutWidthF;
    float heightScale = height / mVideo::l_rayoutHeightF;

    if (heightScale > widthScale) {
        // Thing is constrained on the top/bottom
        desiredZoomLevel = heightScale;
    } else {
        // Thing is constrained on the left/right
        desiredZoomLevel = widthScale;
    }

    //OSReport("Desired zoom level is %f\n", desiredmZoomLevel);

    // Cap the zoom
    if (desiredZoomLevel < 2.0f) {
        desiredZoomLevel = 2.0f;
    }

    if (desiredZoomLevel > 4.5f) {
        desiredZoomLevel = 4.5f;
    }
    //OSReport("After capping: %f\n", desiredmZoomLevel);

    // And we're almost there YAY
    panToPosition(desiredCentreX, desiredCentreY, desiredZoomLevel);
}


void dWorldCamera_c::panToPosition(float x, float y, float zoom) {
    mPanFrom.x = mPosX;
    mPanFrom.y = mPosY;
    mPanFromZoom = mZoomLevel;

    mPanTo.x = x;
    mPanTo.y = y;
    mPanToZoom = zoom;

    float xDiff = abs(mPanTo.x - mPanFrom.x);
    float yDiff = abs(mPanTo.y - mPanFrom.y);

    float panLength = sqrtf((xDiff*xDiff) + (yDiff*yDiff));
    float panSteps = panLength / 2.3f;
    float scaleSteps = abs(mPanToZoom - mPanFromZoom) / 0.1f;
    float stepCount = max(panSteps, scaleSteps);

    //OSReport("Pan length: %f over %f steps\n", panLength, panSteps);
    //OSReport("Scale steps: %f\n", scaleSteps);
    //OSReport("Step Count: %f\n", stepCount);

    mPanCurrStep = 0.0f;
    mPanStepNum = stepCount;

    mIsPanning = true;
    mFollowPlayer = false;
}


int dWorldCamera_c::draw() {
    const GXRenderModeObj *renderMode = nw4r::g3d::G3DState::GetRenderModeObj();

    nw4r::g3d::Camera cam(m3d::getCamera(0));
    nw4r::g3d::Camera cam2d(m3d::getCamera(1));

    if (renderMode->field_rendering != GX_FALSE) {
        cam.SetViewportJitter(VIGetNextField());
        cam2d.SetViewportJitter(VIGetNextField());
    }

    return true;
}


void dWorldCamera_c::calculateScreenGeometry() {
    mZoomDivisor = 1.0 / mZoomLevel;

    mScreenWidth = mVideo::l_rayoutWidthF / mZoomDivisor;
    mScreenHeight = mVideo::l_rayoutHeightF / mZoomDivisor;

    mScreenLeft = mPosX - (mScreenWidth * 0.5f);
    mScreenTop = mPosY + (mScreenHeight * 0.5f);
}


void dWorldCamera_c::setPosTarget(float posZ) {
    float tX = mScreenLeft + (mScreenWidth * 0.5);
    float tY = (mScreenTop - mScreenHeight) + (mScreenHeight * 0.5f);

    mTarget = nw4r::math::VEC3(tX, tY, 0.0f);
    mCamPos = nw4r::math::VEC3(mTarget.x, mTarget.y, posZ);
}

void dWorldCamera_c::generateCameraMatrices() {
    float orthoTop = mScreenHeight * 0.5f;
    float orthoLeft = -mScreenWidth * 0.5f;
    float orthoBottom = -orthoTop;
    float orthoRight = -orthoLeft;

    mCamera0.mCamPos = mCamPos;
    mCamera0.mTarget = mTarget;
    mCamera0.mCamUp = mCamUp;
    mCamera0.doUpdateMatrix();

    mScreen.ResetOrthographic(orthoTop, orthoBottom, orthoLeft, orthoRight, -100000.0f, 100000.0f);

    nw4r::math::VEC2 screenSize = dScreen::GetScreenSize();
    nw4r::math::VEC3 screenScale = dScreen::GetScreenScale(orthoTop, orthoBottom, orthoLeft, orthoRight);
    mScreen.mPosition.y = dScreen::GetScreenPosY();

    mScreen.mSize = screenSize;
    mScreen.mFlags |= 1;
    mScreen.mScale = screenScale;

    mCamera1.mCamPos = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    mCamera1.mTarget = nw4r::math::VEC3(0.0f, 0.0f, -100.0f);
    mCamera1.mCamUp = mCamUp;
    mCamera1.doUpdateMatrix();

    const GXRenderModeObj *renderMode = nw4r::g3d::G3DState::GetRenderModeObj();
    mOrtho.setTBLR(renderMode->efbHeight, 0.0f, 0.0f, renderMode->fbWidth * (dGameCom::GetAspectRatio() ? 1.3333334f : 1.0f));
}


void dWorldCamera_c::updateCameras() {
    nw4r::g3d::Camera cam0(m3d::getCamera(0));
    mCamera0.setG3DCamera(cam0);
    mScreen.CopyToG3D(cam0);

    nw4r::g3d::Camera cam1(m3d::getCamera(1));
    mOrtho.setG3DCamera(cam1);
    mCamera1.setG3DCamera(cam1);
}
#endif
