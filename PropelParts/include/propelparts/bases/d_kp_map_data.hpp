#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <game/bases/d_dvd.hpp>
#include <game/bases/d_heap_allocator.hpp>
#include <game/mLib/m_mtx.hpp>
#include <game/mLib/m_3d/anm_chr.hpp>
#include <game/mLib/m_3d/anm_mat_clr.hpp>
#include <game/mLib/m_3d/anm_tex_pat.hpp>
#include <game/mLib/m_3d/mdl.hpp>

// Forward declarations
struct dKPLayer_s;

class dKPNodeExtra_c;

/******************************************************************************
 * Doodads
 ******************************************************************************/
struct dKPDoodad_s {
    struct animation_s {
        enum LoopTypes {
            CONTIGUOUS, LOOP, REVERSE_LOOP
        };

        enum CurveTypes {
            LINEAR, SIN, COS
        };

        enum AnimTypes {
            X_POS, Y_POS, ANGLE, X_SCALE, Y_SCALE, OPACITY
        };

        LoopTypes mLoopType;
        CurveTypes mCurveType;
        int mFrameNum;
        AnimTypes mAnimType;
        int mStartValue;
        int mEndValue;
        int mDelay;
        int mInitialDelay;

        u32 mBaseTick;
        bool mIsReversed;
    };

    mVec2_c mPos;
    float mWidth;
    float mHeight;
    float mAngle;

    GXTexObj *mpTexObj;
    int mAnimNum;
    animation_s mAnims[1];
};

/******************************************************************************
 * Paths
 ******************************************************************************/
struct dKPPath_s;

struct dKPNode_s {
    enum NodeTypes {
        PASS_THROUGH, STOP, LEVEL, CHANGE, WORLD_CHANGE
    };

    dKPPath_s *getAnyExit() {
        for (int i = 0; i < 4; i++) {
            if (mpExits[i]) {
                return mpExits[i];
            }
        }

        return nullptr;
    }

    bool isUnlocked();
    void setupNodeExtra();

    dKPPath_s *getOppositeExitTo(dKPPath_s *path, bool mustBeAvailable=false);
    dKPPath_s *getOppositeAvailableExitTo(dKPPath_s *path) {
        return getOppositeExitTo(path, true);
    }

    int getExitCount(bool mustBeAvailable=false);
    int getAvailableExitCount() {
        return getExitCount(true);
    }

    void setLayerAlpha(u8 tileAlpha, u8 doodadAlpha);

    inline void setLayerAlpha(u8 alpha) {
        setLayerAlpha(alpha, alpha);
    }

    short mPosX, mPosY;
    union {
        dKPPath_s *mpExits[4];
        struct {
            dKPPath_s *mpExitL;
            dKPPath_s *mpExitR;
            dKPPath_s *mpExitU;
            dKPPath_s *mpExitD;
        };
    };
    dKPLayer_s *mpTileLayer;
    dKPLayer_s *mpDoodadLayer;

    u8 mIsVisited;
    u8 mPad[2];
    u8 mNodeType;

    bool mIsNew;

    dKPNodeExtra_c *mpExtra;

    // The union is placed at the very end to leave out padding in the kpbin
    union {
        struct { u8 mLevelNo[2]; bool mHasSecretExit; };
        struct { const char *mpDestMap; u8 mNodeID, mDestID, mFadeType, _; };
        struct { u8 mWorldNo, __[3]; };
    };
};

struct dKPPath_s {
    enum Availability {
        NOT_AVAILABLE = 0,
        AVAILABLE = 1,
        NEWLY_AVAILABLE = 2,
        ALWAYS_AVAILABLE = 3
    };

    enum Animation {
        WALK = 0,
        WALK_SAND = 1,
        WALK_SNOW = 2,
        WALK_WATER = 3,
        JUMP = 4,
        JUMP_SAND = 5,
        JUMP_SNOW = 6,
        CANNON_RIGHT = 7,
        LADDER = 8,
        LADDER_LEFT = 9,
        LADDER_RIGHT = 10,
        FALL = 11,
        SWIM = 12,
        RUN = 13,
        PIPE = 14,
        DOOR = 15,
        TJUMPED = 16,
        ENTER_CAVE_UP = 17,
        CANNON_LEFT = 18,
        INVISIBLE = 19,
        MAX_ANIM = 20
    };

    dKPNode_s *getOtherNodeTo(dKPNode_s *n) {
        return (n == mpStartPoint) ? mpEndPoint : mpStartPoint;
    }

    void setLayerAlpha(u8 tileAlpha, u8 doodadAlpha);

    inline void setLayerAlpha(u8 alpha) {
        setLayerAlpha(alpha, alpha);
    }

    dKPNode_s *mpStartPoint;
    dKPNode_s *mpEndPoint;
    dKPLayer_s *mpTileLayer;
    dKPLayer_s *mpDoodadLayer;

    u8 mIsAvailable; // computed on-the-fly - default from Koopatlas is NOT or ALWAYS
    u8 mIsSecret;
    u8 mPad[2];
    float mSpeed;
    Animation mAnimation;
};

/******************************************************************************
 * Tying It All Together
 ******************************************************************************/
struct dKPLayer_s {
    enum LayerTypes {
        OBJECTS, DOODADS, PATHS
    };

    int findNodeID(dKPNode_s *node);

    LayerTypes mLayerType;
    u8 mAlpha;
    u8 mPad[3];

    typedef u16 sector_s[16][16];

    union {
        struct {
            GXTexObj *mpTileset;
            union {
                int mSectorBounds[4];
                struct {
                    int mSectorLeft;
                    int mSectorTop;
                    int mSectorRight;
                    int mSectorBottom;
                };
            };
            union {
                int mBounds[4];
                struct {
                    int mLeft;
                    int mTop;
                    int mRight;
                    int mBottom;
                };
            };
            u16 mIndices[1];
        };

        struct {
            int mDoodadNum;
            dKPDoodad_s *mpDoodads[1];
        };

        struct {
            int mNodeNum;
            dKPNode_s **mpNodes;
            int mPathNum;
            dKPPath_s **mpPaths;
        };
    };
};

struct dKPWorldDef_s {
    const char *mpName;
    GXColor mFileTextColors[2];
    GXColor mFileBackColors[2];
    GXColor mHudTextColors[2];

    u16 mHudHue;
    s8 mHudSat;
    s8 mHudLight;

    u8 mKeyID;
    u8 mTrackID;
    u8 mWorldID;
    u8 mTitleWorldNo;
    u8 mTitleLevelNo;
    u8 mPad[3];
};

struct dKPMapFile_s {
    u32 mMagic;
    int mVersion;

    int mLayerNum;
    dKPLayer_s **mpLayers;

    int mTilesetNum;
    GXTexObj *mpTilesets;

    u8 *mpUnlockData;

    dKPLayer_s::sector_s *mpSectors;

    const char *mpBackgroundName;

    dKPWorldDef_s *mpWorlds;
    int mWorldNum;
};

class dKPMapData_c {
public:
    dKPMapData_c();
    ~dKPMapData_c();

    bool load(const char *filename);

    const dKPWorldDef_s *findWorldDef(int id) const;
    const dKPWorldDef_s *findWorldDefByWorldID(int id) const;

private:
    void fixup();

    bool loadTilesets();
    void unloadTilesets();

    template <typename T>
    inline T* fixRef(T*& indexAsPtr) {
        unsigned int index = (unsigned int)indexAsPtr;
        if (index == 0xFFFFFFFF || index == 0)
            indexAsPtr = 0;
        else
            indexAsPtr = (T*)(((char*)mpData) + index);
        return indexAsPtr;
    }

    template <typename T>
    inline T* fixRefSafe(T*& indexAsPtr) {
        unsigned int index = (unsigned int)indexAsPtr;
        if (index == 0xFFFFFFFF || index == 0)
            indexAsPtr = 0;
        else if (index < 0x80000000)
            indexAsPtr = (T*)(((char*)mpData) + index);
        return indexAsPtr;
    }

    inline void fixTexObjSafe(GXTexObj *obj) {
        if (obj->dummy[3] >= 0x10000000) {
            obj->dummy[3] = (((u32)mpData) & 0x7FFFFFFF) + (obj->dummy[3] - 0x10000000);
            obj->dummy[3] >>= 5;
        }
    }

    bool mFixedUp;
    bool mTilesetsLoaded;

    dDvd::loader_c mFileLoader;

public:
    dDvd::loader_c *mpTilesetLoaders;
    dKPMapFile_s *mpData;
    dKPLayer_s *mpPathLayer;

    dDvd::loader_c mBgLoader;

    dKPNodeExtra_c *mpLevelNodeExtraArray;
};

// Currently only available for LEVEL nodes
class dKPNodeExtra_c {
public:
    enum PAT_FRAME_e {
        FRAME_COURSE,
        FRAME_SHOP,
        FRAME_SHOP_90DEG,
    };

    void setAnmClr(const char *name, float frame, float rate, m3d::playMode_e playMode);

    dHeapAllocator_c mAllocator;
    mMtx_c mMatrix;
    nw4r::g3d::ResFile mResFile;
    m3d::mdl_c mModel;
    m3d::anmChr_c mAnmChr;
    m3d::anmMatClr_c mAnmClr;
    m3d::anmTexPat_c mAnmTexPat;

    int mPatFrameType;
    const char *mpAnmClrName;
};
#endif
