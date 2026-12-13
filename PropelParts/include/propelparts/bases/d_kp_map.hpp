#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_s_koopatlas.hpp>
#include <game/bases/d_s_effect_proc.hpp>
#include <game/mLib/m_3d/anm_chr.hpp>
#include <game/mLib/m_3d/anm_tex_srt.hpp>
#include <game/mLib/m_3d/proc.hpp>
#include <game/mLib/m_effect.hpp>

class dWMMap_c : public dBase_c {
public:
    enum EffRenderCount {
        EFFECT_RENDERER_COUNT = 12
    };

    class renderer_c : public m3d::proc_c {
    public:
        void drawOpa();
        void drawXlu();

    private:
        void drawLayers();

        void beginRendering();
        void endRendering();

        void renderTileLayer(dKPLayer_s *layer, dKPLayer_s::sector_s *sector);
        void renderDoodadLayer(dKPLayer_s *layer);

        void loadTexture(GXTexObj *obj);

        void loadCamera();
        void loadCamera(Mtx m);

    public:
        mAllocator_c mAllocator;

    private:
        GXTexObj *mpCurrTexture;
        mMtx_c mRenderMtx;
        float mBasePosZ;

        int mMinX, mMinY;
        int mMaxX, mMaxY;
    };

    dWMMap_c() { }

    int create();
    int execute();
    int draw();

    void doEffects();
    void spinLaunchStar();
    void renderPathLayer(dKPLayer_s *layer);

    renderer_c mRenderer;

    dScEffectProc_c mEffectProcs[EFFECT_RENDERER_COUNT];
    mEf::levelEffect_c mEffects[7];

    dHeapAllocator_c mAllocator;
    m3d::mdl_c mBgModel;
    m3d::anmTexSrt_c mBgAnmSrt;
    mMtx_c mBgMatrix;

    bool mShowLaunchStar;
    mVec2_c mLaunchStarPos;
    m3d::mdl_c mLaunchStarModel;
    m3d::anmChr_c mLaunchStarAnmChr;
    mMtx_c mLaunchStarMatrix;

    static dWMMap_c *m_instance;
};
#endif
