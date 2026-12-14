#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_s_koopatlas.hpp>
#include <game/bases/d_base_actor.hpp>
#include <game/bases/d_player_model_manager.hpp>
#include <game/mLib/m_effect.hpp>

class daWMPlayer_c : public dBaseActor_c {
public:
    int create();
    int doDelete();
    int execute();
    int draw();

    void bindPats();
    void startAnimation(int id, float frame, float unk, float updateRate);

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

    int mSoundID;
    int mTimer;

    const char *mpEffectName;

    bool mIsEffect;
    bool mIsSound;
    bool mIsStep;
    bool mIsSpinning;

    s16 mTargetAngle;

    static daWMPlayer_c *m_instance;
};
#endif
