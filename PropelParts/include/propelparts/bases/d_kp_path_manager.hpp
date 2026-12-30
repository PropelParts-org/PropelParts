#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_kp_map_data.hpp>
#include <propelparts/bases/d_level_info.hpp>
#include <game/bases/d_mj2d_data.hpp>
#include <game/bases/d_util_hermite_key.hpp>
#include <nw4r/snd/snd_SoundHandle.h>

//#define WM_UNLOCK_DEBUGGING

#ifdef WM_UNLOCK_DEBUGGING
#define UnlockCmdReport OSReport
#else
#define UnlockCmdReport(...)
#endif

// TODO: Maybe move to dKpLib
enum COMPLETION_MSG_e {
    CMP_MSG_NULL = 0,
    CMP_MSG_COINS = 1,
    CMP_MSG_EXITS = 2,
    CMP_MSG_WORLD = 3,
    CMP_MSG_GLOBAL_COINS_EXC_W9 = 4,
    CMP_MSG_GLOBAL_COINS = 5,
    CMP_MSG_GLOBAL_EXITS = 6,
    CMP_MSG_EVERYTHING = 7
};

class dWMPathManager_c {
public:
    enum UNLOCK_TYPE_e {
        TYPE_ALL_NORMAL,
        TYPE_ALL_SECRET,
        TYPE_CURR_NODE,

        TYPE_COUNT
    };

    struct PathAnimation_s {
        int mAnimID;
        float mRate;
        float mBlendFrame;
        s16 mForceAngle;
        float mForceSpeed;
        int mRepeatSound;
        int mInitialSound;
        const char *mpRepeatEffect;
        const char *mpInitialEffect;
    };

    ~dWMPathManager_c();

    void setup();
    void execute();

    bool canUseExit(dKPPath_s *path) {
        OSReport("Checking usability of path %p\n", path);
        if (path != nullptr) {
            OSReport("Availability: %d\n", path->mIsAvailable);
        }

        return (path != 0) && (path->mIsAvailable);
    }

    void startMovementTo(dKPPath_s *path);
    void moveThroughPath(int pressedDir);
    void activatePoint();
    void unlockAllPaths(UNLOCK_TYPE_e type);

    void copyWorldDefToSave(const dKPWorldDef_s *world);

    bool doingThings();

private:
    void unlockPaths();
    void finalisePathUnlocks();
    bool evaluateUnlockCondition(u8 *&in, dMj2dGame_c *save, int stack);

    void visitNodeForCamCheck(dKPNode_s *node);
    void findCameraBoundsForUnlockedPaths();
    void addNodeToCameraBounds(dKPNode_s *node);

public:

    dKPLayer_s *mpPathLayer;

    bool mIsFirstPathDone;
    bool mIsMoving;
    dKPNode_s *mpCurrNode;

    Util::HermiteKey_s<float> mKeysX[2];
    Util::HermiteKey_s<float> mKeysY[3];
    float mTimer;
    bool mIsJumping;
    float mMoveSpeed;

    bool mIsForcedRotation;

    int mScaleAnimProgress;
    bool mIsScalingUp;

    nw4r::snd::SoundHandle mPenguinSlideSnd;

    bool mIsSwimming;

    dKPPath_s *mpCurrPath;
    bool mIsReverseThroughPath; // Direction we are going through the path

    //bool mustComplainToMapCreator;

    int mNewlyAvailablePaths;
    int mNewlyAvailableNodes;
    int mNewlyAvailableLevels;

    bool mIsPanTo;
    bool mIsPanFrom;
    int mTileUnlockAlpha; // -1 if not used
    int mDoodadUnlockAlpha; // -1 if not used
    int mFadeInDelay;
    int mAfterUnlockDelay;
    int mPanBackDelay;

    bool mIsSavingForEnding;
    bool mIsEndingTransitionWait;

private:
    int mCollectionCoinNum;
    int mUnspentCoinNum;

public:
    bool mRequestSave;
    bool mIsEnterLevel;
    bool mIsCompletionMessagePending;
    int mDmGladDuration;
    int mCompletionAnimDelay;
    int mCompletionType;
    int mCompletionWorldNo;

    bool mCalledEnteredNode;
    int mLevelBeginWait;
    int mWaitAtStart;
    bool mDoPlayAfterDeathAnim;
    bool mDoPlayAfterWinAnim;
    int mWaitAfterInitialPlayerAnim;
    bool mInitialLoad;

    bool mCheckedForMoveAfterLevel;
    bool mAfterFortressMode;

    dLevelInfo_c::entry_s *mpLevelEntry;

private:
    int mCamMinX;
    int mCamMinY;
    int mCamMaxX;
    int mCamMaxY;

    int mNodeStackLen;
    bool mAreCamBoundsValid;
};
#endif
