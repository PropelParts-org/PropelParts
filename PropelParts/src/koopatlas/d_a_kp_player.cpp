#include <kamek.h>
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_a_kp_player.hpp>
#include <constants/sound_list.h>
#include <constants/game_constants.h>
#include <game/bases/d_a_player_manager.hpp>
#include <game/bases/d_player_model.hpp>
#include <game/sLib/s_lib.hpp>
#include <game/snd/snd_audio_mgr.hpp>

const char *daWMPlayer_c::sc_modelName[] = {"MB_model", "SMB_model", "PLMB_model", "PMB_model"};
const char *daWMPlayer_c::sc_anmPatName[] = {"PB_switch_swim", "PB_switch_swim", "PLMB_switch_swim", "PLB_switch_swim"};
const float daWMPlayer_c::sc_patFrames[] = {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 2.0f, 3.0f};

daWMPlayer_c *daWMPlayer_c::m_instance = nullptr;

daWMPlayer_c *daWMPlayer_c_classInit() {
    daWMPlayer_c *c = new daWMPlayer_c;
    daWMPlayer_c::m_instance = c;
    return c;
}

// Replace WORLD_MAP actor
kmWritePointer(0x80988DDC, &daWMPlayer_c_classInit);

int daWMPlayer_c::create() {
    createMdl();
    bindPats();
    startAnimation(dPyMdlBase_c::WAIT_SELECT, 1.2f, 10.0f, 0.0f);

    mpMdlMng->mpMdl->setPlayerMode(daPyMng_c::mPlayerMode[daPyMng_c::mPlayerType[0]]);

    mVec3_c pos(0.0f, 100.0f, -100.0f);
    mAng3_c angle(0, 0, 0);
    mVec3_c scale(2.0f, 2.0f, 2.0f);
    mpMdlMng->calc(pos, angle, scale);

    mPos = mVec3_c(0.0f, 0.0f, 3000.0f);
    mAngle = mAng3_c(0x1800, 0, 0);
    mScale = mVec3_c(1.6f, 1.6f, 1.6f);

    mIsEffect = false;
    mIsSound = false;
    mIsStep = false;
    mpEffectName = "";
    mSoundID = 0;
    mTimer = 0;
    mJumpOffset = 0.0f;
    return SUCCEEDED;
}

int daWMPlayer_c::doDelete() {
    delete mpMdlMng;
    return SUCCEEDED;
}

int daWMPlayer_c::execute() {
    u32 createItem = daPyMng_c::mCreateItem[daPyMng_c::mPlayerType[0]];
    if (mVisible && (createItem & CREATE_ITEM_STAR_POWER)) {
        mpMdlMng->mpMdl->onStarAnm();
        mpMdlMng->mpMdl->onStarEffect();
        dKPMusic::playStarMusic();
    } else {
        mpMdlMng->mpMdl->offStarAnm();
        mpMdlMng->mpMdl->offStarEffect();
        dKPMusic::stopStarMusic();
    }

    if (mIsSpinning) {
        mAngle.y += 0xC00;
    } else {
        sLib::chaseAngle(&mAngle.y.mAngle, mTargetAngle, 0xC00);
    }

    if (mIsSpinningZ) {
        mAngle.z += 0xC00;
    }

    if (mIsCourseMiss) {
        procCourseLoseDemo();
    } else if (mIsCourseClear) {
        procCourseClearDemo();
    }

    dScKoopatlas_c *wm = dScKoopatlas_c::m_instance;
    if (wm->chkExecute(true)) {
        wm->mPathManager.execute();
    }

    if (mScaleMode != MODE_NONE) {
        mVisible = true;
        float step = (mScaleMode == MODE_GROW) ? 0.2f : -0.2f;
        float scale = mScale.x + step;

        if ((mScaleMode == MODE_SHRINK) && scale <= 0.0f) {
            scale = 0.0f;
            mScaleMode = MODE_NONE;
            mVisible = false;
        } else if (scale >= 1.6f) {
            scale = 1.6f;
            mScaleMode = MODE_NONE;
        }

        mScale.x = mScale.y = mScale.z = scale;
    }

    calcMdl();

    if (wm->chkExecute(true)) {
        if (mIsEffect) { 
            mVec3_c effPos(mPos.x, mPos.y, 3300.0f);
            mEffect.createEffect(mpEffectName, 0, &effPos, &mAngle, &mScale);
        }

        if (mIsSound) {
            mTimer++;
            if (mTimer == 12) {
                if (mIsStep) {
                    SndAudioMgr::sInstance->startSystemSe(mSoundID, 1);
                    mIsStep = false;
                } else {
                    SndAudioMgr::sInstance->startSystemSe(mSoundID + 1, 1);
                    mIsStep = true;
                }

                mTimer = 0;
            }

            if (mTimer > 12) {
                mTimer = 0;
            }
        }
    }

    return SUCCEEDED;
}

int daWMPlayer_c::draw() {
    if (mVisible && !dScKoopatlas_c::m_instance->mIsEndingScene) {
        mpMdlMng->draw();
    }
    
    return SUCCEEDED;
}

void daWMPlayer_c::createMdl() {
    PLAYER_TYPE_e type = daPyMng_c::mPlayerType[0];
    mPlayerType = type;

    mpMdlMng = new dPyMdlMng_c((dPyMdlMng_c::ModelType_e)type);
    dPlayerMdl_c *pyMdl = (dPlayerMdl_c*)mpMdlMng->mpMdl;

    pyMdl->mSceneType = 1; // World Map
    pyMdl->mPlayerNo = type;
    pyMdl->mAllocator.createFrmHeap(0xC000, mHeap::g_gameHeaps[0], 0, 0x20);
    pyMdl->createModel();

    // Setup the TexPAT anims
    /*for (int i = 0; i < 4; i++) {
        nw4r::g3d::ResMdl resMdl = pyMdl->mModelResFile.GetResMdl(sc_modelName[i]);
        nw4r::g3d::ResAnmTexPat resPat = pyMdl->mModelResFile.GetResAnmTexPat(sc_anmPatName[i]);

        mAnmTexPats[i].create(resMdl, resPat, &pyMdl->mAllocator, 0, 1);
    }*/

    pyMdl->mAllocator.adjustFrmHeap();
    pyMdl->initialize();
}

void daWMPlayer_c::refreshMdl() {
    delete mpMdlMng;

    createMdl();
    mpMdlMng->mpMdl->setAnm(mCurrAnim, mCurrFrame, mCurrUnk, mCurrRate);
    mpMdlMng->mpMdl->setPlayerMode(daPyMng_c::mPlayerMode[daPyMng_c::mPlayerType[0]]);
}

void daWMPlayer_c::calcMdl() {
    mpMdlMng->play();

    // Process the current swimming animation
    //int modelID = ((dPlayerMdl_c*)mpMdlMng->mpMdl)->mModelIdx;
    //mAnmTexPats[modelID].play();

    mMtx_c matrix;
    PSMTXScale(matrix, mScale.x, mScale.y, mScale.z);
    PSMTXTransApply(matrix, matrix, mPos.x, mPos.y + mJumpOffset, mPos.z);

    // Adjust Z Position for Warp Zone
    // This allows the player to appear above the blue pipe overlays when jumping onto them
    if (dScKoopatlas_c::m_instance->mIsWarpZone && ((mCurrAnim == dPyMdlBase_c::JUMP) || (mCurrAnim == dPyMdlBase_c::JUMPED))) {
        PSMTXTransApply(matrix, matrix, 0.0f, 0.0f, 600.0f);
    }

    matrix.XrotM(mAngle.x);
    matrix.YrotM(mAngle.y);
    matrix.ZrotM(mAngle.z);

    mpMdlMng->calc(matrix);
}

void daWMPlayer_c::startAnimation(int id, float frame, float unk, float rate) {
    if ((id == mCurrAnim) && (frame == mCurrFrame) && (unk == mCurrUnk) && (rate == mCurrRate)) {
        return;
    }

    bool isOldSwimming = (mCurrAnim == dPyMdlBase_c::SWIM_WAIT);
    bool isNewSwimming = (id == dPyMdlBase_c::SWIM_WAIT);

    mCurrAnim = id;
    mCurrFrame = frame;
    mCurrUnk = unk;
    mCurrRate = rate;
    mpMdlMng->mpMdl->setAnm(id, frame, unk, rate);

    if (isOldSwimming != isNewSwimming) {
        bindPats();
    }
}

void daWMPlayer_c::bindPats() {
    return;

    dPlayerMdl_c *pyMdl = (dPlayerMdl_c*)mpMdlMng->mpMdl;
    int modelID = pyMdl->mModelIdx;
    int powerup = pyMdl->mPowerupID;

    float frame = sc_patFrames[powerup];
    if (mCurrAnim == dPyMdlBase_c::SWIM_WAIT) {
        frame += ((powerup == 4) || (powerup == 5)) ? 1.0f : 4.0f;
    }

    nw4r::g3d::ResAnmTexPat resPat = pyMdl->mModelResFile.GetResAnmTexPat(sc_anmPatName[modelID]);
    mAnmTexPats[modelID].setAnm(pyMdl->mModels[modelID].mBody, resPat, 0, m3d::PLAYMODE_INHERIT);
    mAnmTexPats[modelID].setRate(0.0f, 0);
    mAnmTexPats[modelID].setFrame(frame, 0);

    pyMdl->mModels[modelID].mBody.setAnm(mAnmTexPats[modelID]);
}

void daWMPlayer_c::initCourseLoseDemo() {
    mOriginPosY = mPos.y;
    mScale.x = mScale.y = mScale.z = 0.0f;
    mVisible = true;

    mIsCourseMiss = true;
    startAnimation(dPyMdlBase_c::WAIT_SELECT, 1.0f, 20.0f, 0.0f);
    dWorldCamera_c::m_instance->mFollowPlayer = false;
}

void daWMPlayer_c::procCourseLoseDemo() {
    if (mTimer > 60) {
        mTimer = 0;
        mIsCourseMiss = false;
        mPos.y = mOriginPosY;
        dWorldCamera_c::m_instance->mFollowPlayer = true;
        return;
    }

    bool isLanding = false;
    bool setNewAnm = false;

    if (mTimer < 10) {
        if (mTimer == 2) {
            setNewAnm = true;
        }
        mScaleMode = MODE_GROW;
        mPos.y += 1.7f;
    } else if (mTimer < 20) {
        mPos.y -= 1.7f;
    } else if (mTimer == 22) {
        isLanding = true;
    } else if (mTimer > 22 && mTimer < 28) {
        mPos.y += 1.3f;
    } else if (mTimer > 27 && mTimer < 32) {
        mPos.y -= 1.3f;
    } else if (mTimer == 32) {
        isLanding = true;
    }

    if (isLanding) {
        mVec3_c effScale(0.8f, 0.8f, 0.8f);
        mEf::createEffect("Wm_cs_mrlandsmoke", 0, &mPos, &mAngle, &effScale);
        SndAudioMgr::sInstance->startSystemSe(SE_PLY_CS_LAND_POINT, 1);
    }

    if (setNewAnm) {
        startAnimation(dPyMdlBase_c::HIPAT, 1.0f, 5.0f, 0.0f);
    }

    mTimer++;
}

void daWMPlayer_c::initCourseClearDemo() {
    mOriginPosY = mPos.y;

    mIsCourseClear = true;
    startAnimation(dPyMdlBase_c::WAIT_SELECT, 1.0f, 20.0f, 0.0f);
    dWorldCamera_c::m_instance->mFollowPlayer = false;
}

void daWMPlayer_c::procCourseClearDemo() {
    if (mTimer > 80) {
        mTimer = 0;
        mIsCourseClear = false;
        mPos.y = mOriginPosY;
        dWorldCamera_c::m_instance->mFollowPlayer = true;
        return;
    }

    if (mTimer < 14) {
        if (mTimer == 2) {
            mVisible = true;
            startAnimation(dPyMdlBase_c::JUMP, 1.0f, 10.0f, 0.0f);
        }

        mPos.y += 2.6f;
    } else if (mTimer > 16 && mTimer < 31) {
        if (mTimer == 28) {
            mVec3_c effScale(0.8f, 0.8f, 0.8f);
            mEf::createEffect("Wm_cs_mrlandsmoke", 0, &mPos, &mAngle, &effScale);
            startAnimation(dPyMdlBase_c::WAIT_SELECT, 1.0f, 20.0f, 0.0f);
        }

        mPos.y -= 2.6f;
    } else if (mTimer == 34) {
        SndAudioMgr::sInstance->startSystemSe(SE_PLY_CS_LAND_POINT, 1);
    }

    mTimer++;
}
#endif
