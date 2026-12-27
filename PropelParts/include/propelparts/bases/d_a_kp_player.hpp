#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_s_koopatlas.hpp>
#include <game/bases/d_base_actor.hpp>
#include <game/bases/d_player_model_manager.hpp>
#include <game/mLib/m_effect.hpp>

class daWMPlayer_c : public dBaseActor_c {
public:
    enum SCALE_MODE_e {
        MODE_NONE,
        MODE_GROW,
        MODE_SHRINK
    };

    int create();
    int doDelete();
    int execute();
    int draw();

    void createMdl();
    void refreshMdl();
    void calcMdl();

    void bindPats();
    void startAnimation(int id, float frame, float unk, float updateRate);

    void initCourseLoseDemo();
    void procCourseLoseDemo();

    void initCourseClearDemo();
    void procCourseClearDemo();

    void setTargetRotY(s16 value) {
        mTargetAngle = value;
        mIsSpinning = false;
    }

    void setSpinning() {
        mIsSpinning = true;
    }

    dPyMdlMng_c *mpMdlMng;
    mHeapAllocator_c mAllocator;
    m3d::anmTexPat_c mAnmTexPats[4];

    mEf::levelEffect_c mEffect;

    int mCurrAnim;
    float mCurrFrame;
    float mCurrUnk;
    float mCurrRate;
    float mJumpOffset;
    float mOriginPosY;

    int mSoundID;
    int mTimer;
    int mPlayerType;

    const char *mpEffectName;

    bool mIsEffect;
    bool mIsSound;
    bool mIsStep;
    bool mIsSpinning;
    bool mIsSpinningZ;
    u8 mScaleMode; // See SCALE_MODE_e

    bool mIsCourseMiss;
    bool mIsCourseClear;

    s16 mTargetAngle;

    static daWMPlayer_c *m_instance;
    static const char *sc_modelName[];
    static const char *sc_anmPatName[];
    static const float sc_patFrames[];
};
#endif
