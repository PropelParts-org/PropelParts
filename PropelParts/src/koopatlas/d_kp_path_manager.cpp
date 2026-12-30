#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/constants/koopatlas_constants.h>
#include <propelparts/bases/d_kp_path_manager.hpp>
#include <propelparts/bases/d_s_koopatlas.hpp>
#include <propelparts/bases/d_kp_lib.hpp>
#include <propelparts/bases/d_kp_hud.hpp>
#include <propelparts/bases/d_a_kp_player.hpp>
#include <propelparts/bases/d_kp_map.hpp>
#include <propelparts/bases/d_kp_camera.hpp>
#include <game/mLib/m_pad.hpp>
#include <game/bases/d_save_mng.hpp>
#include <game/bases/d_game_key.hpp>
#include <game/bases/d_s_stage.hpp>
#include <game/snd/snd_audio_mgr.hpp>
#include <constants/sound_list.h>
#include <game/bases/d_s_restart_crsin.hpp>
#include <game/bases/d_a_player_manager.hpp>
#include <lib/MSL/math.h>

void dWMPathManager_c::setup() {
    dScKoopatlas_c *wm = dScKoopatlas_c::m_instance;

    mIsMoving = false;
    mIsJumping = false;
    mScaleAnimProgress = -1;
    mTimer = 0.0;
    mpCurrPath = nullptr;
    mIsReverseThroughPath = false;

    mRequestSave = ACTOR_PARAM_EXTERNAL(dScKoopatlas_c, wm->mParam, PromptSave);
    mCheckedForMoveAfterLevel = ACTOR_PARAM_EXTERNAL(dScKoopatlas_c, wm->mParam, CheckedForAutoWalk);
    mAfterFortressMode = ACTOR_PARAM_EXTERNAL(dScKoopatlas_c, wm->mParam, IsAutoWalk);

    mpPathLayer = wm->mMapData.mpPathLayer;

    SpammyReport("Setting up PathManager\n");
    dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);

    SpammyReport("Unlocking paths\n");
    mIsEnterLevel = false;
    mLevelBeginWait = -1;
    unlockPaths();

    mWaitAfterInitialPlayerAnim = -1;
    if (dScStage_c::m_exitMode == dScStage_c::EXIT_LOSE) {
        mDoPlayAfterDeathAnim = true;
        daWMPlayer_c::m_instance->mVisible = false;
        dScStage_c::m_exitMode = dScStage_c::EXIT_CLEAR;
    } else if ((dScStage_c::m_exitMode == dScStage_c::EXIT_CLEAR) && (dKpLib::mIsCourse) && !wm->mAfterW8Castle) {
        mDoPlayAfterWinAnim = true;
        daWMPlayer_c::m_instance->mVisible = false;
    }

    SpammyReport("done\n");

    // Figure out what path node to start at
    if (ACTOR_PARAM_EXTERNAL(dScKoopatlas_c, wm->mParam, MapChange)) {
        // Start off from a "Change"
        u8 changeID = ACTOR_PARAM_EXTERNAL(dScKoopatlas_c, wm->mParam, ExitDestID);
        SpammyReport("Entering at Change ID %d\n", changeID);
        SpammyReport("Path layer: %p\n", mpPathLayer);
        SpammyReport("Node count: %d\n", mpPathLayer->mNodeNum);

        bool found = false;

        for (int i = 0; i < mpPathLayer->mNodeNum; i++) {
            dKPNode_s *node = mpPathLayer->mpNodes[i];
            SpammyReport("Checking node: %p\n", node);

            if ((node->mNodeType == dKPNode_s::CHANGE) && node->mNodeID == changeID) {
                found = true;
                mpCurrNode = node;

                SpammyReport("Found CHANGE node: %d %p\n", changeID, node);

                // Figure out where we should move to
                dKPPath_s *exitTo = nullptr;

                for (int i = 0; i < 4; i++) {
                    dKPPath_s *candidateExit = node->mpExits[i];
                    //OSReport("Candidate exit: %p\n", candidateExit);
                    if (!candidateExit) {
                        continue;
                    }

                    // Find out if this path is a candidate
                    dKPNode_s *srcNode = node;
                    dKPPath_s *path = candidateExit;

                    while (true) {
                        dKPNode_s *destNode = (path->mpStartPoint == srcNode) ? path->mpEndPoint : path->mpStartPoint;
                        //OSReport("Path: %p nodes %p to %p\n", path, srcNode, destNode);
                        int ct = destNode->getAvailableExitCount();
                        //OSReport("Dest Node available exits: %d; type: %d\n", ct, destNode->mNodeType);
                        if (destNode == node || ct > 2 || destNode->mNodeType == dKPNode_s::LEVEL || destNode->mNodeType == dKPNode_s::CHANGE) {
                            exitTo = candidateExit;
                            //OSReport("Accepting this node\n");
                            break;
                        }

                        if (ct <= 1) {
                            break;
                        }

                        // Where to next?
                        path = destNode->getOppositeAvailableExitTo(path);
                        srcNode = destNode;
                    }

                    if (exitTo != nullptr) {
                        break;
                    }
                }

                if (exitTo == nullptr) {
                    exitTo = node->getAnyExit();
                }

                startMovementTo(exitTo);
                break;
            }
        }

        if (!found) {
            mpCurrNode = mpPathLayer->mpNodes[0];
            OSReport("WARNING: Change node %d was not found!\n", changeID);
        }

        mWaitAtStart = 1;
    } else {
        mWaitAtStart = (!mFadeInDelay) ? 50 : 1;

        if (wm->mIsFirstPlay) {
            mWaitAtStart = 280;
        }

        int saveNode = save->getCurrentPathNode();
        SpammyReport("Saved path node: %d\n", saveNode);
        if (saveNode >= mpPathLayer->mNodeNum) {
            SpammyReport("Node out of bounds (%d), using node 0\n", mpPathLayer->mNodeNum);
            mpCurrNode = mpPathLayer->mpNodes[0];
        } else {
            /*int pressed = dGameKey_c::m_instance->mRemocon[0]->mHoldButtons;
            if ((pressed & WPAD_BUTTON_MINUS) && (pressed & WPAD_BUTTON_PLUS) && (pressed & WPAD_BUTTON_1)) {
                mpCurrNode = mpPathLayer->mpNodes[0];
            } else {*/
                mpCurrNode = mpPathLayer->mpNodes[saveNode];
            //}
            SpammyReport("Got: %p\n", mpCurrNode);
        }

        int findW = -1;
        int findL = -1;
        bool storeIt = true;

        if (wm->mAfterKamekCutscene) {
            findW = 8;
            findL = 1;
        } else if (wm->mAfterW8Castle) {
            findW = 8;
            findL = 5;
        } else if (wm->mIsEndingScene) {
            findW = 80;
            findL = 80;
            storeIt = false;
        }

        // Look for the wanted node
        if (findW > -1 || findL > -1) {
            for (int i = 0; i < mpPathLayer->mNodeNum; i++) {
                dKPNode_s *node = mpPathLayer->mpNodes[i];
                if ((node->mNodeType == dKPNode_s::LEVEL) && (node->mLevelNo[0] == findW) && (node->mLevelNo[1] == findL)) {
                    mpCurrNode = node;
                    if (storeIt) {
                        save->setCurrentPathNode(i);
                    }
                    break;
                }
            }
        }
    }

    // Fix world info if we're on a fresh load of the map
    if (wm->mIsLoadFromGameSetup) {
        bool didFixInfo = false;
        const dKPWorldDef_s *world = nullptr;

        if (mpCurrNode->mNodeType == dKPNode_s::LEVEL) {
            // Try the LevelInfo index stored in the world defs
            dLevelInfo_c::entry_s *entry = dLevelInfo_c::s_info.searchBySlot(mpCurrNode->mLevelNo[0] - 1, mpCurrNode->mLevelNo[1] - 1);
            dLevelInfo_c::section_s *sect = dLevelInfo_c::s_info.getSectionForLevel(entry);
            world = wm->mMapData.findWorldDefByWorldID(dLevelInfo_c::s_info.getSectionIndex(sect));
            didFixInfo = true;
        } else if (save->mWorldDefKeyID != 0) {
            int currKeyID = save->mWorldDefKeyID;
            world = wm->mMapData.findWorldDef(save->mWorldDefKeyID);
        } else {
            // We can't do much besides grab the first world here
            world = wm->mMapData.findWorldDef(1);
            didFixInfo = true;
        }

        if (didFixInfo) {
            copyWorldDefToSave(world);
        }

        // Write the info back to the savefile
        if (didFixInfo) {
            startNandSave(nullptr, false);
        }
    }

    // Setup node models
    for (int i = 0; i < mpPathLayer->mNodeNum; i++) {
        if (mpPathLayer->mpNodes[i]->mNodeType == dKPNode_s::LEVEL) {
            mpPathLayer->mpNodes[i]->setupNodeExtra();
        }
    }

    // Did we just beat a level?
    if (dKpLib::mCurrWorld != 0xFF && dKpLib::mDoSavePrompt) {
        if (save->isCourseDataFlag(dKpLib::mCurrWorld, dKpLib::mCurrLevel, dMj2dGame_c::GOAL_NORMAL)) {
            mRequestSave = true;
        }
    }

    // Have we got any completions?
    if (dKpLib::mIsCourse) {
        u32 conds = save->getCourseDataFlag(dKpLib::mCurrWorld, dKpLib::mCurrLevel);
        dLevelInfo_c::entry_s *entry = dLevelInfo_c::s_info.searchBySlot(dKpLib::mCurrWorld, dKpLib::mCurrLevel);

        // How many exits?
        int exits = 0, maxExits = 0;
        if (entry->mFlags & dLevelInfo_c::GOAL_NORMAL) {
            maxExits++;
            if (conds & dMj2dGame_c::GOAL_NORMAL) {
                exits++;
            }
        }

        if (entry->mFlags & dLevelInfo_c::GOAL_SECRET) {
            maxExits++;
            if (conds & dMj2dGame_c::GOAL_SECRET) {
                exits++;
            }
        }

        mCompletionWorldNo = entry->mDisplayWorld;

        // Now do all the message checks
        int flag = 0, totalFlag = 0;
        if (dKpLib::mIsFinishCoins) {
            totalFlag |= 1;
            if ((conds & dMj2dGame_c::COIN_MASK) == dMj2dGame_c::COIN_MASK) {
                flag |= 1;
                mCompletionType = CMP_MSG_COINS;
            }
        }

        if (dKpLib::mIsFinishExits) {
            totalFlag |= 2;
            if (exits == maxExits) {
                flag |= 2;
                mCompletionType = CMP_MSG_EXITS;
            }
        }

        if (dKpLib::mIsFinishWorld && flag == totalFlag) {
            mRequestSave = true;
            mCompletionType = CMP_MSG_WORLD; 
        }

        if (dKpLib::mIsFinishAlmostAllCoins) {
            if ((conds & dMj2dGame_c::COIN_MASK) == dMj2dGame_c::COIN_MASK)
                mCompletionType = CMP_MSG_GLOBAL_COINS_EXC_W9;
        }

        int gFlag = 0, gTotalFlag = 0;
        if (dKpLib::mIsFinishAllCoins) {
            gTotalFlag |= 1;
            if ((conds & dMj2dGame_c::COIN_MASK) == dMj2dGame_c::COIN_MASK) {
                gFlag |= 1;
                mCompletionType = CMP_MSG_GLOBAL_COINS;
            }
        }

        if (dKpLib::mIsFinishAllExits) {
            gTotalFlag |= 2;
            if (exits == maxExits) {
                gFlag |= 2;
                mCompletionType = CMP_MSG_GLOBAL_EXITS;
            }
        }

        if (dKpLib::mIsFinishEverything && gFlag == gTotalFlag) {
            save->mTitleWorldNo = 3;
            save->mTitleLevelNo = 10;

            mRequestSave = true;
            mCompletionType = CMP_MSG_EVERYTHING;
        }
    }

    dKpLib::resetCourseData();

    if (wm->mAfterKamekCutscene || wm->mAfterW8Castle || wm->mIsEndingScene) {
        copyWorldDefToSave(wm->mMapData.findWorldDef(1));
    }

    finalisePathUnlocks();
}

dWMPathManager_c::~dWMPathManager_c() {
    bool entering8_25 = (dKpLib::mCurrWorld == 7) && (dKpLib::mCurrLevel == 24);
    if (!mIsEnterLevel && !entering8_25) {
        dKpLib::resetUnlockData();
    }

    if (mIsEnterLevel) {
        dKpLib::resetCourseData();

        dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);
        int dispLvl = mpLevelEntry->mDisplayLevel;
        if ((dispLvl >= 21 && dispLvl <= 27 && dispLvl != 26) || (dispLvl >= 29 && dispLvl <= 42)) {
            if (!save->isCourseDataFlag(mpLevelEntry->mWorldNo, mpLevelEntry->mLevelNo, dMj2dGame_c::GOAL_NORMAL)) {
                dKpLib::mDoSavePrompt = true;
            }
        }

        dKpLib::mCurrWorld = mpLevelEntry->mWorldNo;
        dKpLib::mCurrLevel = mpLevelEntry->mLevelNo;
        dKpLib::mIsCourse = true;

        // Now, a fuckton of checks for the various possible things we can finish!
        dLevelInfo_c *li = &dLevelInfo_c::s_info;
        u32 conds = save->getCourseDataFlag(mpLevelEntry->mWorldNo, mpLevelEntry->mLevelNo);

        int coinCount = 0, exitCount = 0;
        int globalCoinCount = 0, globalCoinCountExcW9 = 0, globalExitCount = 0;

        int totalCoinCount = 0, totalExitCount = 0;
        int totalGlobalCoinCount = 0, totalGlobalCoinCountExcW9 = 0, totalGlobalExitCount = 0;

        for (int sIdx = 0; sIdx < li->sectionCount(); sIdx++) {
            dLevelInfo_c::section_s *sect = li->getSectionByIndex(sIdx);

            for (int lIdx = 0; lIdx < sect->mLevelNum; lIdx++) {
                dLevelInfo_c::entry_s *entry = &sect->mLevels[lIdx];
                u32 entryConds = save->getCourseDataFlag(entry->mWorldNo, entry->mLevelNo);

                // Only track actual levels
                if (!(entry->mFlags & dLevelInfo_c::HAS_STAR_COINS)) {
                    continue;
                }

                // Counts for this world
                if (entry->mDisplayWorld == mpLevelEntry->mDisplayWorld) {
                    totalCoinCount++;
                    if ((entryConds & dMj2dGame_c::COIN_MASK) == dMj2dGame_c::COIN_MASK) {
                        coinCount++;
                    }

                    // Normal exit
                    if (entry->mFlags & dLevelInfo_c::GOAL_NORMAL) {
                        totalExitCount++;
                        if (entryConds & dMj2dGame_c::GOAL_NORMAL) {
                            exitCount++;
                        }
                    }

                    // Secret exit
                    if (entry->mFlags & dLevelInfo_c::GOAL_SECRET) {
                        totalExitCount++;
                        if (entryConds & dMj2dGame_c::GOAL_SECRET) {
                            exitCount++;
                        }
                    }
                }

                // Counts for everywhere
                totalGlobalCoinCount++;
                if ((entryConds & dMj2dGame_c::COIN_MASK) == dMj2dGame_c::COIN_MASK) {
                    globalCoinCount++;
                }

                if (entry->mDisplayWorld != 9) {
                    totalGlobalCoinCountExcW9++;
                    if ((entryConds & dMj2dGame_c::COIN_MASK) == dMj2dGame_c::COIN_MASK) {
                        globalCoinCountExcW9++;
                    }
                }

                // Normal exit
                if (entry->mFlags & dLevelInfo_c::GOAL_NORMAL) {
                    totalGlobalExitCount++;
                    if (entryConds & dMj2dGame_c::GOAL_NORMAL) {
                        globalExitCount++;
                    }
                }

                // Secret exit
                if (entry->mFlags & dLevelInfo_c::GOAL_SECRET) {
                    totalGlobalExitCount++;
                    if (entryConds & dMj2dGame_c::GOAL_SECRET) {
                        globalExitCount++;
                    }
                }
            }
        }

        // I'm using gotos. SUE ME.
        // Anyhow, don't consider non-levels for this.
        if (!(mpLevelEntry->mFlags & dLevelInfo_c::HAS_STAR_COINS)) {
            goto cannotFinishAnything;
        }

        // So.. are we candidates for any of these?
        int everythingFlag = 0, gEverythingFlag = 0;
        if (coinCount == totalCoinCount) {
            everythingFlag |= 1;
        }

        if (exitCount == totalExitCount) {
            everythingFlag |= 2;
        }

        if (globalCoinCount == totalGlobalCoinCount) {
            gEverythingFlag |= 1;
        }

        if (globalExitCount == totalGlobalExitCount) {
            gEverythingFlag |= 2;
        }

        // Check if we could obtain every star coin
        if ((conds & dMj2dGame_c::COIN_MASK) != dMj2dGame_c::COIN_MASK) {
            if ((coinCount + 1) == totalCoinCount) {
                dKpLib::mIsFinishCoins = true;
                everythingFlag |= 1;
            }

            if ((globalCoinCount + 1) == totalGlobalCoinCount) {
                dKpLib::mIsFinishAllCoins = true;
                gEverythingFlag |= 1;
            }

            if ((globalCoinCountExcW9 + 1) == totalGlobalCoinCountExcW9) {
                dKpLib::mIsFinishAlmostAllCoins = true;
            }
        }

        // Check if we could obtain every exit
        int elExits = 0, elTotalExits = 0;
        if (mpLevelEntry->mFlags & dLevelInfo_c::GOAL_NORMAL) {
            elTotalExits++;
            if (conds & dMj2dGame_c::GOAL_NORMAL) {
                elExits++;
            }
        }

        if (mpLevelEntry->mFlags & dLevelInfo_c::GOAL_SECRET) {
            elTotalExits++;
            if (conds & dMj2dGame_c::GOAL_SECRET) {
                elExits++;
            }
        }

        if ((elExits + 1) == elTotalExits) {
            if ((exitCount + 1) == totalExitCount) {
                dKpLib::mIsFinishExits = true;
                everythingFlag |= 2;
            }

            if ((globalExitCount + 1) == totalGlobalExitCount) {
                dKpLib::mIsFinishAllExits = true;
                gEverythingFlag |= 2;
            }
        }

        // And could we obtain EVERYTHING?
        if ((dKpLib::mIsFinishCoins || dKpLib::mIsFinishExits) && everythingFlag == 3) {
            dKpLib::mIsFinishWorld = true;
        }

        if ((dKpLib::mIsFinishAllCoins || dKpLib::mIsFinishAllExits) && gEverythingFlag == 3) {
            dKpLib::mIsFinishEverything = true;
        }
    }

cannotFinishAnything:
    if (mPenguinSlideSnd.IsAttachedSound()) {
        mPenguinSlideSnd.Stop(5);
    }
}

void dWMPathManager_c::unlockPaths() {
    u8 *oldPathAvData = dKpLib::mPathUnlockData;
    dKpLib::mPathUnlockData = new u8[mpPathLayer->mPathNum];

    u8 *oldNodeAvData = dKpLib::mNodeUnlockData;
    dKpLib::mNodeUnlockData = new u8[mpPathLayer->mNodeNum];

    SpammyReport("Unlocking paths\n");

    // Unlock all needed paths
    for (int i = 0; i < mpPathLayer->mPathNum; i++) {
        dKPPath_s *path = mpPathLayer->mpPaths[i];

        dKpLib::mPathUnlockData[i] = path->mIsAvailable;
        //SpammyReport("Path %d: %d\n", i, path->mIsAvailable);

        // If this path is not "always available", then nuke its alpha
        bool isOpen = (path->mIsAvailable == dKPPath_s::ALWAYS_AVAILABLE);
        u8 tile = (isOpen) ? ALPHA_TILE_UNLOCKED : ALPHA_TILE_LOCKED;
        u8 doodad = (isOpen) ? ALPHA_DOODAD_UNLOCKED : ALPHA_DOODAD_LOCKED;
        path->setLayerAlpha(tile, doodad);
    }

    dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);

    mCollectionCoinNum = dKpLib::getTotalCollectionCoin();
    mUnspentCoinNum = dKpLib::getUnspentCollectionCoin();

    u8 *in = (u8*)dScKoopatlas_c::m_instance->mMapData.mpData->mpUnlockData;
    SpammyReport("UNLOCKING PATHS: Unlock data @ %p\n", in);

    int cmdID = 0;

    while (*in != 0) {
        UnlockCmdReport("[%p] Cmd %d: Evaluating condition\n", in, cmdID);
        // Begin processing a block
        bool value = evaluateUnlockCondition(in, save, 0);
        UnlockCmdReport("[%p] Cmd %d: Condition evaluated, result: %d\n", in, cmdID, value);
        //UnlockCmdReport("Unlock condition: %d\n", value);

        // Get what it's supposed to affect
        // For now we'll assume that it affects one or more paths
        u8 affectedCount = *(in++);
        UnlockCmdReport("[%p] Cmd %d: Affects %d path(s)\n", in, cmdID, affectedCount);

        for (int i = 0; i < affectedCount; i++) {
            u8 one = *(in++);
            u8 two = *(in++);
            u16 pathID = (one << 8) | two;
            UnlockCmdReport("[%p] Cmd %d: Affected %d: PathID: %d\n", in, cmdID, i, pathID);

            dKPPath_s *path = mpPathLayer->mpPaths[pathID];
            UnlockCmdReport("[%p] Cmd %d: Affected %d: Path: %p\n", in, cmdID, i, path);
            path->mIsAvailable = value ? dKPPath_s::AVAILABLE : dKPPath_s::NOT_AVAILABLE;
            UnlockCmdReport("[%p] Cmd %d: Affected %d: IsAvailable written\n", in, cmdID, i);
            dKpLib::mPathUnlockData[pathID] = value ? dKPPath_s::AVAILABLE : dKPPath_s::NOT_AVAILABLE;
            UnlockCmdReport("[%p] Cmd %d: Affected %d: AvailabilityData written\n", in, cmdID, i);
            // NEWLY_AVAILABLE is set later, when that stuff is figured out

            u8 tile = value ? ALPHA_TILE_UNLOCKED : ALPHA_TILE_LOCKED;
            u8 doodad = value ? ALPHA_DOODAD_UNLOCKED : ALPHA_DOODAD_LOCKED;
            path->setLayerAlpha(tile, doodad);
            UnlockCmdReport("[%p] Cmd %d: Affected %d: Layer alpha applied\n", in, cmdID, i);
        }

        UnlockCmdReport("[%p] Cmd %d: %d affected path(s) processed\n", in, cmdID, affectedCount);
        cmdID++;
    }

    SpammyReport("UNLOCKING PATHS: All complete @ %p\n", in);

    for (int i = 0; i < mpPathLayer->mNodeNum; i++) {
        dKPNode_s *node = mpPathLayer->mpNodes[i];
        dKpLib::mNodeUnlockData[i] = node->isUnlocked();

        // Set Koopatlas-exclusive "UNLOCKED" flag
        if ((node->mNodeType == node->LEVEL) && node->isUnlocked() && node->mLevelNo[1] != 99) {
            save->onCourseDataFlag(node->mLevelNo[0] - 1, node->mLevelNo[1] - 1, 0x200);
        }
    }

    // Did anything become newly available?!
    mNewlyAvailablePaths = 0;
    mNewlyAvailableNodes = 0;
    mNewlyAvailableLevels = 0;

    dScKoopatlas_c *wm = dScKoopatlas_c::m_instance;
    bool forceFlag = (wm->mAfterW8Castle || wm->mAfterKamekCutscene);

    if (!wm->mIsEndingScene && (oldPathAvData || forceFlag)) {
        for (int i = 0; i < mpPathLayer->mPathNum; i++) {
            if ((dKpLib::mPathUnlockData[i] > 0) && (forceFlag || oldPathAvData[i] == 0)) {
                if (forceFlag && dKpLib::mPathUnlockData[i] == dKPPath_s::ALWAYS_AVAILABLE) {
                    continue;
                }
    
                dKPPath_s *path = mpPathLayer->mpPaths[i];
                path->mIsAvailable = dKPPath_s::NEWLY_AVAILABLE;
                mNewlyAvailablePaths++;

                // Set this path's alpha to 0, we'll fade it in later
                path->setLayerAlpha(ALPHA_TILE_LOCKED, ALPHA_DOODAD_LOCKED);
            }
        }

        // Check nodes too
        for (int i = 0; i < mpPathLayer->mNodeNum; i++) {
            if ((dKpLib::mNodeUnlockData[i] > 0) && (forceFlag || oldNodeAvData[i] == 0)) {
                dKPNode_s *node = mpPathLayer->mpNodes[i];
                node->mIsNew = true;
                mNewlyAvailableNodes++;
                if (node->mNodeType == dKPNode_s::LEVEL) {
                    mNewlyAvailableLevels++;
                }
            }
        }
    }

    if (oldPathAvData) {
        delete[] oldPathAvData;
        delete[] oldNodeAvData;
    }

    if (wm->mIsEndingScene) {
        dKPNode_s *yoshiHouse = nullptr;
        for (int i = 0; i < mpPathLayer->mNodeNum; i++) {
            dKPNode_s *node = mpPathLayer->mpNodes[i];

            if (node->mNodeType != dKPNode_s::LEVEL) {
                continue;
            }

            if (node->mLevelNo[0] != 1) {
                continue;
            }

            if (node->mLevelNo[1] != 41) {
                continue;
            }

            yoshiHouse = node;
            break;
        }

        if (yoshiHouse != nullptr) {
            dKPNode_s *currentNode = yoshiHouse;
            dKPPath_s *nextPath = yoshiHouse->mpExitR;

            while (true) {
                if (nextPath->mIsAvailable == dKPPath_s::AVAILABLE) {
                    nextPath->mIsAvailable = dKPPath_s::NEWLY_AVAILABLE;
                    mNewlyAvailablePaths++;
                    nextPath->setLayerAlpha(ALPHA_TILE_LOCKED, ALPHA_DOODAD_LOCKED);
                }

                dKPNode_s *nextNode = nextPath->getOtherNodeTo(currentNode);
                if (!nextNode) {
                    break;
                }

                if (nextNode->isUnlocked()) {
                    nextNode->mIsNew = true;
                    mNewlyAvailableNodes++;
                    if (nextNode->mNodeType == dKPNode_s::LEVEL) {
                        mNewlyAvailableLevels++;
                    }
                }

                currentNode = nextNode;
                nextPath = nextNode->getOppositeExitTo(nextPath);

                if (!nextPath) {
                    break;
                }
            }
        }
    }

    // Now set all node alphas
    for (int i = 0; i < mpPathLayer->mNodeNum; i++) {
        dKPNode_s *node = mpPathLayer->mpNodes[i];

        bool isOpen = (node->isUnlocked() & !node->mIsNew);
        u8 tile = (isOpen) ? ALPHA_TILE_UNLOCKED : ALPHA_TILE_LOCKED;
        u8 doodad = (isOpen) ? ALPHA_DOODAD_UNLOCKED : ALPHA_DOODAD_LOCKED;

        node->setLayerAlpha(tile, doodad);
    }
}

void dWMPathManager_c::finalisePathUnlocks() {
    // If anything was new, set it as such
    if (mNewlyAvailablePaths || mNewlyAvailableNodes || mNewlyAvailableLevels) {
        mFadeInDelay = 30;
        findCameraBoundsForUnlockedPaths();
    }

    mTileUnlockAlpha = -1;
    mDoodadUnlockAlpha = -1;
}

bool dWMPathManager_c::evaluateUnlockCondition(u8 *&in, dMj2dGame_c *save, int stack) {
    UnlockCmdReport("[%p] CondStk:%d begin\n", in, stack);
    u8 controlByte = *(in++);

    u8 conditionType = (controlByte >> 6);
    UnlockCmdReport("[%p] CondStk:%d control byte: %d; condition type: %d\n", in, stack, controlByte, conditionType);

    // Declaring these here fixes compiler warnings
    u8 one, two;
    int compareOne, compareTwo;

    if (conditionType == 0) {
        u8 subConditionType = controlByte & 0x3F;
        switch (subConditionType) {
            case 0: case 1: case 2: case 3:
                one = *(in++);
                two = *(in++);

                compareOne = (one & 0x80) ? mUnspentCoinNum : mCollectionCoinNum;
                compareTwo = ((one & 0x7F) << 8) | two;

                switch (subConditionType) {
                    case 0:
                        return compareOne == compareTwo;
                    case 1:
                        return compareOne != compareTwo;
                    case 2:
                        return compareOne < compareTwo;
                    case 3:
                        return compareOne > compareTwo;
                }

            case 15:
                UnlockCmdReport("[%p] CondStk:%d end, returning CONSTANT 1\n", in, stack);
                return true;
            default:
                UnlockCmdReport("[%p] CondStk:%d unknown subCondition %d, returning 0\n", in, stack, subConditionType);
                return false;
        }
    }

    if (conditionType == 1) {
        // Simple level
        bool isSecret = (controlByte & 0x10);
        u8 worldNumber = controlByte & 0xF;
        u8 levelNumber = *(in++);
        UnlockCmdReport("[%p] CondStk:%d level, w:%d l:%d secret:%d\n", in, stack, worldNumber, levelNumber, isSecret);

        u32 conds = save->getCourseDataFlag(worldNumber, levelNumber);
        UnlockCmdReport("[%p] CondStk:%d returning for level conditions: %d / %x\n", in, stack, conds, conds);

        if (isSecret) {
            return (conds & dMj2dGame_c::GOAL_SECRET) != 0;
        } else {
            return (conds & dMj2dGame_c::GOAL_NORMAL) != 0;
        }
    }

    // Type: 2 = AND, 3 = OR
    bool isAnd = (conditionType == 2);
    bool isOr = (conditionType == 3);

    bool value = isOr ? false : true;

    u8 termCount = (controlByte & 0x3F) + 1;
    UnlockCmdReport("[%p] CondStk:%d and:%d or:%d startValue:%d termCount:%d\n", in, stack, isAnd, isOr, value, termCount);

    for (int i = 0; i < termCount; i++) {
        bool what = evaluateUnlockCondition(in, save, stack+1);

        if (isOr) {
            value |= what;
        } else {
            value &= what;
        }
    }

    UnlockCmdReport("[%p] CondStk:%d end, returning %d\n", in, stack, value);
    return value;
}


bool dWMPathManager_c::doingThings() {
    if (mIsEnterLevel || (mAfterUnlockDelay > 0) || (mCompletionAnimDelay > 0) ||
            (mWaitAtStart > 0) || (mWaitAfterInitialPlayerAnim > 0) ||
            mIsPanTo || mIsPanFrom || (mPanBackDelay > 0) ||
            !mInitialLoad || (mFadeInDelay > 0) ||
            (mTileUnlockAlpha != -1) || (mDoodadUnlockAlpha != -1) ||
            dScKoopatlas_c::m_instance->mIsEndingScene) {
        return true;
    }

    if (mIsMoving) {
        return true;
    }

    return false;
}

void dWMPathManager_c::execute() {
    dScKoopatlas_c *wm = dScKoopatlas_c::m_instance;

    if (mIsEnterLevel) {
        if (mLevelBeginWait > 0) {
            mLevelBeginWait--;
            if (mLevelBeginWait == 0) {
                dScKoopatlas_c::m_instance->startGame(mpLevelEntry);
            }
        }

        return;
    }

    if (mWaitAtStart > 0) {
        mWaitAtStart--;
        if (mWaitAtStart == 0) {
            if (mDoPlayAfterDeathAnim) {
                daWMPlayer_c::m_instance->initCourseLoseDemo();
                mWaitAfterInitialPlayerAnim = 60;

                SndAudioMgr::sInstance->startSystemSe(dKpLib::getPlayerSe("CS_COURSE_MISS"), 1);
            } else if (mDoPlayAfterWinAnim) {
                daWMPlayer_c::m_instance->mVisible = true;
                if (dScKoopatlas_c::m_instance->mAfterW8Castle) {
                    mWaitAfterInitialPlayerAnim = 1;
                } else {
                    mWaitAfterInitialPlayerAnim = (wm->mIsEndingScene) ? 60 : 80;

                    if (!wm->mIsEndingScene) {
                        daWMPlayer_c::m_instance->initCourseClearDemo();
                        SndAudioMgr::sInstance->startSystemSe(dKpLib::getPlayerSe("CS_JUMP"), 1);
                    }
                }
            }
        }
        return;
    }

    if (mWaitAfterInitialPlayerAnim > 0) {
        mWaitAfterInitialPlayerAnim--;
        if (mWaitAfterInitialPlayerAnim == 0) {
            daWMPlayer_c::m_instance->startAnimation(dPyMdlBase_c::WAIT_SELECT, 1.0f, 20.0f, 0.0f);
        }

        return;
    }


    // Handle path fading
    if (mFadeInDelay > 0) {
        mFadeInDelay--;
        if (mFadeInDelay <= 0) {
            if (mAreCamBoundsValid) {
                dWorldCamera_c::m_instance->mPosX = mpCurrNode->mPosX;
                dWorldCamera_c::m_instance->mPosY = -mpCurrNode->mPosY;
                dWorldCamera_c::m_instance->panToBounds(mCamMinX, mCamMinY, mCamMaxX, mCamMaxY);

                mIsPanTo = true;
            } else {
                mTileUnlockAlpha = ALPHA_TILE_LOCKED;
                mDoodadUnlockAlpha = ALPHA_DOODAD_LOCKED;
            }

            SndAudioMgr::sInstance->startSystemSe(SE_OBJ_GEN_LOAD, 1);
        } else {
            return;
        }
    }

    if (mIsPanTo) {
        if (dWorldCamera_c::m_instance->mIsPanning) {
            return;
        }

        mIsPanTo = false;
        mTileUnlockAlpha = ALPHA_TILE_LOCKED;
        mDoodadUnlockAlpha = ALPHA_DOODAD_LOCKED;
    }

    if (mTileUnlockAlpha != -1 || mDoodadUnlockAlpha != -1) {
        u8 tileMax = ALPHA_TILE_UNLOCKED;
        u8 tileInc = ALPHA_TILE_INC;
        u8 doodadMax = ALPHA_DOODAD_UNLOCKED;
        u8 doodadInc = ALPHA_DOODAD_INC;

        if (mTileUnlockAlpha < tileMax) {
            mTileUnlockAlpha += tileInc;
        }

        if (mDoodadUnlockAlpha < doodadMax) {
            mDoodadUnlockAlpha += doodadInc;
        }

        // Prevent overflowing
        if ((mTileUnlockAlpha + tileInc) > tileMax) {
            mTileUnlockAlpha = tileMax;
        }

        if ((mDoodadUnlockAlpha + doodadInc) > doodadMax) {
            mDoodadUnlockAlpha = doodadMax;
        }

        for (int i = 0; i < mpPathLayer->mPathNum; i++) {
            dKPPath_s *path = mpPathLayer->mpPaths[i];

            if (path->mIsAvailable == dKPPath_s::NEWLY_AVAILABLE) {
                path->setLayerAlpha(mTileUnlockAlpha, mDoodadUnlockAlpha);
            }
        }

        for (int i = 0; i < mpPathLayer->mNodeNum; i++) {
            dKPNode_s *node = mpPathLayer->mpNodes[i];

            if (node->mIsNew) {
                node->setLayerAlpha(mTileUnlockAlpha, mDoodadUnlockAlpha);
            }
        }

        // We've reached the end
        if ((mTileUnlockAlpha == tileMax) && (mDoodadUnlockAlpha == doodadMax)) {
            mTileUnlockAlpha = -1;
            mDoodadUnlockAlpha = -1;
            mAfterUnlockDelay = 15;
            bool hasPlayedSound = false;

            for (int i = 0; i < mpPathLayer->mNodeNum; i++) {
                dKPNode_s *node = mpPathLayer->mpNodes[i];

                if (node->mNodeType == dKPNode_s::LEVEL) {
                    if (node->mIsNew) {
                        mVec3_c effPos(node->mPosX, -node->mPosY + 4.0f, 3300.0f);
                        mAng3_c effAngle(0x2000, 0, 0);
                        mVec3_c effScale(0.8f, 0.8f, 0.8f);
                        mEf::createEffect("Wm_cs_pointlight", 0, &effPos, &effAngle, &effScale);
                        if (node->mpExtra->mPatFrameType == dKPNodeExtra_c::FRAME_COURSE) {
                            node->mpExtra->setAnmClr("cobCourseOpen", 60.0f, 1.0f, m3d::FORWARD_LOOP);
                        }

                        // Only play the new course sound if a level is unlocked on this map
                        if (!hasPlayedSound) {
                            SndAudioMgr::sInstance->startSystemSe(SE_OBJ_GEN_NEW_COURSE, 1);
                            hasPlayedSound = true;
                        }
                    }

                    // Start playing all of the red course nodes
                    if (!strcmp(node->mpExtra->mpAnmClrName, "cobCourseOpen")) {
                        node->mpExtra->mAnmClr.setRate(1.0f, 0);
                    }
                }
            }
        }

        return;
    }

    if (mAfterUnlockDelay > 0) {
        mAfterUnlockDelay--;
        if (mAfterUnlockDelay == 0) {
            mPanBackDelay = 20;
        }
        return;
    }

    if (mPanBackDelay > 0) {
        mPanBackDelay--;
        if (mPanBackDelay == 0 && mAreCamBoundsValid) {
            dWorldCamera_c::m_instance->panToPosition(mpCurrNode->mPosX, -mpCurrNode->mPosY, STD_ZOOM);
            mIsPanFrom = true;
        }
        return;
    }

    if (mIsPanFrom) {
        if (dWorldCamera_c::m_instance->mIsPanning) {
            return;
        }

        mIsPanFrom = false;
        dWorldCamera_c::m_instance->mFollowPlayer = true;
    }

    if (mDmGladDuration > 0) {
        mDmGladDuration--;
        if (mDmGladDuration == 60) {
            SndAudioMgr::sInstance->startSystemSe(dKpLib::getPlayerSe("CLEAR_MULTI"), 1);
        } else if (mDmGladDuration == 0) {
            daWMPlayer_c::m_instance->startAnimation(dPyMdlBase_c::WAIT_SELECT, 1.0f, 0.0f, 0.0f);
        }

        return;
    }

    if (mCompletionAnimDelay > 0) {
        mCompletionAnimDelay--;

        if (mCompletionAnimDelay == 0) {
            mIsCompletionMessagePending = true;
        }

        return;
    }

    // Just in case
    if (mIsCompletionMessagePending) {
        return;
    }

    if (mCompletionType > 0) {
        OSReport("We have a completion message type: %d\n", mCompletionType);

        int soundID;
        if (mCompletionType == CMP_MSG_GLOBAL_COINS) {
            soundID = STRM_BGM_STAR_COIN_CMPLT_ALL;
            mCompletionAnimDelay = 240 - 154;
        } else if (mCompletionType == CMP_MSG_EVERYTHING) {
            soundID = STRM_BGM_ALL_CMPLT_5STARS;
            mCompletionAnimDelay = 216 - 154;
        } else {
            soundID = STRM_BGM_STAR_COIN_CMPLT_WORLD;
            mCompletionAnimDelay = 1; // 138;
        }

        SndAudioMgr::sInstance->startSystemSe(soundID, 1);
        daWMPlayer_c::m_instance->startAnimation(dPyMdlBase_c::COIN_COMP, 1.0f, 0.0f, 0.0f);
        mDmGladDuration = 154;
        return;
    }

    if (dScKoopatlas_c::m_instance->mIsEndingScene) {
        // WE GO NO FURTHER
        if (!mIsEndingTransitionWait) {
            if (!mIsSavingForEnding) {
                mIsSavingForEnding = true;

                dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);
                save->mTitleWorldNo = 3;
                save->mTitleLevelNo = 9;

                startNandSave(0, false);
            } else {
                if (!dSaveMng_c::m_instance->isNandBusy()) {
                    dScRestartCrsin_c::startTitle(0, false);
                    mIsEndingTransitionWait = true;
                }
            }
        }

        return;
    }

    if (mRequestSave && !mCheckedForMoveAfterLevel) {
        mCheckedForMoveAfterLevel = true;

        static const int sc_lastCourseDir[11][3] = {
            {1, 38, 1}, // W1 right
            {2, 38, 2}, // W2 up
            {3, 38, 0}, // W3 left
            {4, 38, 1}, // W4 right
            {5, 38, 1}, // W5 right
            {6, 38, 2}, // W6 up
            {7, 38, 1}, // W7 right
            {10, 5, 2}, // GW up
            {10, 10, 0}, // MM left
            {10, 15, 3}, // CC down
            {10, 25, 1}, // SC right
        };

        int w = dKpLib::mCurrWorld + 1;
        int l = dKpLib::mCurrLevel + 1;

        for (int i = 0; i < 11; i++) {
            if (sc_lastCourseDir[i][0] == w && sc_lastCourseDir[i][1] == l) {
                mAfterFortressMode = true;
                startMovementTo(mpCurrNode->mpExits[sc_lastCourseDir[i][2]]);
                return;
            }
        }
    }

    if (mAfterFortressMode) {
        if (mIsMoving) {
            moveThroughPath(-1);
        } else {
            mAfterFortressMode = false;
        }
        return;
    }

    if (mRequestSave) {
        dScKoopatlas_c::m_instance->showSaveWindow();
        mRequestSave = false;
        return;
    }

    if (!mInitialLoad) {
        dScKoopatlas_c::m_instance->startMusic();
        dWMHud_c::m_instance->loadInitially();
        mInitialLoad = true;
        return;
    }

    int pressed = dGameKey_c::m_instance->mRemocon[0]->mTriggeredButtons;
    int pressedDir = dKpLib::getPressedDir(pressed);

    if (mIsMoving) {
        moveThroughPath(pressedDir);
    } else {
        if (pressedDir >= 0) {
            // Use an exit if possible
            if (canUseExit(mpCurrNode->mpExits[pressedDir])) {
                startMovementTo(mpCurrNode->mpExits[pressedDir]);
            } else {
                static u16 sc_targetDir[] = {-0x4000, 0x4000, -0x7FFF, 0};
                daWMPlayer_c::m_instance->setTargetRotY(sc_targetDir[pressedDir]);
            }
        } else if (pressed & WPAD_BUTTON_2) {
            activatePoint();
        }
    }
}


void dWMPathManager_c::startMovementTo(dKPPath_s *path) {
    SpammyReport("moving to path %p [%d,%d to %d,%d]\n", path, path->mpStartPoint->mPosX, path->mpStartPoint->mPosY, path->mpEndPoint->mPosX, path->mpEndPoint->mPosY);
    if (!path->mIsAvailable) {
        return;
    }

    if ((mpCurrNode != nullptr) && dWMHud_c::m_instance) {
        dWMHud_c::m_instance->leftNode();
    }

    mCalledEnteredNode = false;

    mIsMoving = true;
    mIsReverseThroughPath = (path->mpEndPoint == mpCurrNode);

    mpCurrPath = path;

    // Calculate direction of the path
    short deltaX = path->mpEndPoint->mPosX - path->mpStartPoint->mPosX;
    short deltaY = path->mpEndPoint->mPosY - path->mpStartPoint->mPosY;
    u16 direction = (u16)(atan2(deltaX, deltaY) / ((M_PI * 2) / 65536.0));

    if (mIsReverseThroughPath) {
        direction += 0x8000;
    }

    daWMPlayer_c *player = daWMPlayer_c::m_instance;

    // Consider adding these as options
    // wall_walk_l = 60,
    // wall_walk_r = 61,

    // hang_walk_l = 65,
    // hang_walk_r = 66,

    static const PathAnimation_s sc_animations[] = {
        // Walking
        {dPyMdlBase_c::RUN, 2.0f, 10.0f, -1, -1.0f, SE_PLY_FOOTNOTE_DIRT, SE_NULL, nullptr, nullptr},
        {dPyMdlBase_c::RUN, 2.0f, 10.0f, -1, -1.0f, SE_PLY_FOOTNOTE_CS_SAND, SE_NULL, "Wm_mr_foot_sand", nullptr},
        {dPyMdlBase_c::RUN, 2.0f, 10.0f, -1, -1.0f, SE_PLY_FOOTNOTE_CS_SNOW, SE_NULL, "Wm_mr_foot_snow", nullptr},
        {dPyMdlBase_c::RUN, 2.0f, 10.0f, -1, -1.0f, SE_PLY_FOOTNOTE_CS_WATER, SE_NULL, "Wm_mr_foot_water", nullptr},

        // Jumping
        {dPyMdlBase_c::JUMP, 1.0f, 1.0f, -1, 2.5f, SE_NULL, SE_PLY_JUMP, nullptr, nullptr},
        {dPyMdlBase_c::JUMP, 1.0f, 10.0f, -1, 2.5f, SE_NULL, SE_PLY_JUMP, nullptr, nullptr},
        {dPyMdlBase_c::JUMP, 1.0f, 10.0f, -1, 2.5f, SE_NULL, SE_PLY_JUMP, nullptr, nullptr},

        // Cannon/Launch Star (right)
        {dPyMdlBase_c::SHOOT, 1.0f, 10.0f, -1, -1.0f, SE_NULL, dKpLib::getPlayerSe("CANNON_SHOT"), nullptr, nullptr},

        // Ladder up, left, right
        {dPyMdlBase_c::PEA_PLANT, 1.2f, 10.0f, -0x7FFF, 1.5f, SE_PLY_FOOTNOTE_CS_ROCK_CLIMB, SE_NULL, nullptr, nullptr},
        {dPyMdlBase_c::TREE_CLIMB, 1.2f, 10.0f, -0x4000, 1.5f, SE_PLY_FOOTNOTE_CS_ROCK_CLIMB, SE_NULL, nullptr, nullptr},
        {dPyMdlBase_c::TREE_CLIMB, 1.2f, 10.0f, 0x4000, 1.5f, SE_PLY_FOOTNOTE_CS_ROCK_CLIMB, SE_NULL, nullptr, nullptr},

        // Fall (default?)
        {dPyMdlBase_c::RUN, 2.0f, 10.0f, -1, -1.0f, SE_PLY_FOOTNOTE_DIRT, SE_NULL, nullptr, nullptr},

        // Swim
        {dPyMdlBase_c::SWIM_WAIT, 1.2f, 10.0f, -1, 2.0f, SE_PLY_SWIM, SE_NULL, "Wm_mr_waterswim", nullptr},

        // Run
        {dPyMdlBase_c::B_DASH2, 3.0f, 10.0f, -1, 5.0f, SE_PLY_FOOTNOTE_DIRT, SE_NULL, nullptr, nullptr},

        // Pipe
        {dPyMdlBase_c::WAIT, 2.0f, 10.0f, 0, 1.0f, SE_NULL, SE_PLY_DOKAN_IN_OUT, nullptr, nullptr},

        // Door
        {dPyMdlBase_c::WAIT, 2.0f, 10.0f, -0x7FFF, 0.2f, SE_NULL, SE_OBJ_DOOR_OPEN, nullptr, nullptr},

        // TJumped
        {dPyMdlBase_c::_2JUMPED, 2.0f, 0.0f, -1, -1.0f, SE_NULL, SE_NULL, nullptr, nullptr},

        // Enter cave, this is handled specially
        {dPyMdlBase_c::RUN, 1.0f, 10.0f, -1, 1.0f, SE_NULL, SE_NULL, nullptr, nullptr},

        // Cannon/Launch Star Left
        {dPyMdlBase_c::SHOOT, 1.0f, 10.0f, -1, -1.0f, SE_NULL, dKpLib::getPlayerSe("CANNON_SHOT"), nullptr, nullptr},

        // Invisible, this is handled specially
        {dPyMdlBase_c::WAIT, 2.0f, 10.0f, -1, 1.0f, SE_NULL, SE_NULL, nullptr, nullptr},
    };

    mIsJumping = ((path->mAnimation >= dKPPath_s::JUMP) && (path->mAnimation <= dKPPath_s::JUMP_SAND));

    // TODO: Move this into player
    float playerScale = 1.6f;
    int playerMode = player->mpMdlMng->mpMdl->mPowerupID;

    if (path->mAnimation == dKPPath_s::ENTER_CAVE_UP) {
        mScaleAnimProgress = 60;
        // What direction does this path go in?
        static u16 sc_pathDirs[] = {-0x4000, 0x4000, -0x7FFF, 0};
        mIsScalingUp = (deltaY < 0) ^ mIsReverseThroughPath;

        if (!mIsScalingUp) {
            playerScale = 0.0f;
        }
    } else if (mScaleAnimProgress >= 0) {
        // Keep the current scale
        playerScale = player->mScale.x;
    }

    player->mVisible = (path->mAnimation != dKPPath_s::INVISIBLE);
    player->mScale.x = player->mScale.y = player->mScale.z = playerScale;

    int id = (path->mAnimation >= dKPPath_s::MAX_ANIM) ? 0 : (int)path->mAnimation;
    int animID = sc_animations[id].mAnimID;
    float rate = sc_animations[id].mRate;

    if (animID == dPyMdlBase_c::SWIM_WAIT) {
        if (playerMode == POWERUP_MINI_MUSHROOM) {
            animID = dPyMdlBase_c::B_DASH;
            rate = 2.5f;
        } else if (playerMode == POWERUP_PENGUIN_SUIT) {
            animID = dPyMdlBase_c::P_SLIP;
        }
    }

    if (sc_animations[id].mForceAngle != -1) {
        mIsForcedRotation = true;
        player->setTargetRotY(sc_animations[id].mForceAngle);
    } else if (id == dKPPath_s::CANNON_LEFT || id == dKPPath_s::CANNON_RIGHT) {
        // Keep the current rotation
        mIsForcedRotation = true;

        // Rotate the player on the Z axis
        player->mIsSpinningZ = true;

        SndAudioMgr::sInstance->startSystemSe(SE_OBJ_WARP_CANNON_SHOT, 1);
        dWMMap_c::m_instance->spinLaunchStar();
    } else {
        mIsForcedRotation = false;
        player->setTargetRotY(direction);
    }

    player->startAnimation(animID, rate, sc_animations[id].mBlendFrame, 0.0f);

    mMoveSpeed = (sc_animations[id].mForceSpeed >= 0.0f) ? sc_animations[id].mForceSpeed : 3.0f;
    mMoveSpeed = path->mSpeed * mMoveSpeed * 1.3f;

    if (path->mAnimation == dKPPath_s::SWIM) {
        if (playerMode == POWERUP_MINI_MUSHROOM) {
            mMoveSpeed *= 1.1f;
        } else if (playerMode == POWERUP_PENGUIN_SUIT) {
            mMoveSpeed *= 2.0f;
        }
    }

    if (sc_animations[id].mpRepeatEffect) {
        player->mIsEffect = true;
        player->mpEffectName = sc_animations[id].mpRepeatEffect;
    } else {
        player->mIsEffect = false;
    }

    if (sc_animations[id].mRepeatSound != SE_NULL) {
        player->mIsSound = true;
        player->mSoundID = sc_animations[id].mRepeatSound;
    } else {
        player->mIsSound = false;
    }

    if (sc_animations[id].mpInitialEffect) {
        mEf::createEffect(sc_animations[id].mpInitialEffect, 0, &player->mPos, nullptr, &player->mScale);
    }

    if (path->mAnimation == dKPPath_s::SWIM) {
        if (playerMode == POWERUP_PENGUIN_SUIT) {
            if (!mIsSwimming) {
                nw4r::snd::SoundHandle something;
                if (mIsFirstPathDone) {
                    SndAudioMgr::sInstance->startSystemSe(dKpLib::getPlayerSe("PNGN_SLIDE"), 1);
                }

                SndAudioMgr::sInstance->startSound(&mPenguinSlideSnd, SE_EMY_PENGUIN_SLIDE, 1);
            }

            player->mIsSound = false;
        } else if (playerMode == POWERUP_MINI_MUSHROOM) {
            player->mIsSound = true;
            player->mSoundID = SE_PLY_FOOTNOTE_WATER;
        }

        mIsSwimming = true;
    } else {
        if (mIsSwimming && mPenguinSlideSnd.IsAttachedSound()) {
            mPenguinSlideSnd.Stop(10);
            mPenguinSlideSnd.DetachSound();
        }

        mIsSwimming = false;

        if (sc_animations[id].mInitialSound != SE_NULL) {
            SndAudioMgr::sInstance->startSystemSe(sc_animations[id].mInitialSound, 1);

            if (sc_animations[id].mInitialSound == SE_PLY_JUMP) {
                nw4r::snd::SoundHandle handle;
                SndAudioMgr::sInstance->startSound(&handle, dKpLib::getPlayerSe("CS_JUMP"), 1);
                handle.SetPitch((playerMode == POWERUP_MINI_MUSHROOM) ? 1.5f : 1.0f);
            }
        }
    }
}

void dWMPathManager_c::moveThroughPath(int pressedDir) {
    dKPNode_s *from, *to;

    from = mIsReverseThroughPath ? mpCurrPath->mpEndPoint : mpCurrPath->mpStartPoint;
    to = mIsReverseThroughPath ? mpCurrPath->mpStartPoint : mpCurrPath->mpEndPoint;

    daWMPlayer_c *player = daWMPlayer_c::m_instance;

    if (pressedDir >= 0 && !mCalledEnteredNode) {
        int dX = to->mPosX - from->mPosX;
        int dY = to->mPosY - from->mPosY;

        int degrees = ((int)(atan2(dX, dY) / ((M_PI * 2) / 360.0)) + 360) % 360;
        int direction;

        if (degrees >= 225 && degrees <= 315) {
            direction = 1; // Left, reversing requires Right
        } else if (degrees >= 45 && degrees <= 135) {
            direction = 0; // Right, reversing requires Left
        } else if (degrees > 135 && degrees < 225) {
            direction = 3; // Up, reversing requires Down
        } else if (degrees > 315 || degrees < 45) {
            direction = 2; // Down, reversing requires Up
        }
        OSReport("Delta: %d, %d; Degrees: %d (Atan result is %f);\n", dX, dY, degrees, atan2(dX, dY));
        OSReport("Calced dir is %d; Pressed dir is %d;\n", direction, pressedDir);

        if (direction == pressedDir) {
            // Are we using a forbidden animation?
            static const dKPPath_s::Animation sc_forbidAnim[] = {
                dKPPath_s::JUMP, dKPPath_s::JUMP_SAND,
                dKPPath_s::JUMP_SNOW, dKPPath_s::CANNON_LEFT,
                dKPPath_s::PIPE, dKPPath_s::DOOR,
                dKPPath_s::ENTER_CAVE_UP, dKPPath_s::INVISIBLE,
                dKPPath_s::CANNON_RIGHT, dKPPath_s::MAX_ANIM
            };

            bool allowed = true;
            for (int i = 0;;i++) {
                if (sc_forbidAnim[i] == dKPPath_s::MAX_ANIM) {
                    break;
                }

                if (sc_forbidAnim[i] == mpCurrPath->mAnimation) {
                    allowed = false;
                }
            }

            if (allowed) {
                mIsReverseThroughPath = !mIsReverseThroughPath;
                if (!mIsForcedRotation) {
                    player->setTargetRotY(player->mTargetAngle + 0x8000);
                }

                // Start over with the reversed path!
                moveThroughPath(-1);
                return;
            }
        }
    }


    if (mScaleAnimProgress >= 0) {
        float soFar = mScaleAnimProgress * (1.6f / 60.0f);
        float sc = mIsScalingUp ? soFar : (1.6f - soFar);
        player->mScale.x = player->mScale.y = player->mScale.z = sc;

        mScaleAnimProgress--;
    }


    mVec3_c move(to->mPosX - from->mPosX, to->mPosY - from->mPosY, 0.0f);
    PSVECNormalize(move, move);
    PSVECScale(move, move, mMoveSpeed);

    if (mIsJumping) {
        bool isFalling;

        if (from->mPosY == to->mPosY) {
            float deltaX = to->mPosX - from->mPosX;
            if (deltaX < 0) {
                deltaX = -deltaX;
            }

            float currentPoint = MAX(to->mPosX, from->mPosX) - player->mPos.x;
            player->mJumpOffset = (deltaX / 3.0f) * sin((currentPoint / deltaX) * 3.1415f);

            if (to->mPosX > from->mPosY) { // Moving right
                isFalling = (player->mPos.x > (to->mPosX - (move.x * 10.0f)));
            } else { // Moving left
                isFalling = (player->mPos.x < (to->mPosY - (move.x * 10.0f)));
            }

        } else {
            float startY = (float)from->mPosY;
            float endY = (float)to->mPosY;
            float midpoint = (from->mPosY + to->mPosY) / 2;

            float top, len;
            if (startY > endY) {
                len = startY - endY; top = startY - midpoint + 10.0;
            } else {
                len = endY - startY; top = endY - midpoint + 10.0;
            }

            if (len == 0.0) { len = 2.0; }

            float a;
            if (mTimer > 0.0) {
                a = -mTimer;
            } else {
                a =  mTimer;
            }

            player->mJumpOffset = -sin(a * 3.14 / len) * top;
            mTimer -= move.y;

            if (endY > startY) { // Moving down
                isFalling = (-player->mPos.y) > (endY - (move.y * 10.0f));
            } else { // Moving up
                isFalling = (-player->mPos.y) < (endY - (move.y * 10.0f));
            }
        }

        if (isFalling) {
            player->startAnimation(dPyMdlBase_c::JUMPED, 1.0f, 10.0f, 0.0f);
        }
    }

    player->mPos.x += move.x;
    player->mPos.y -= move.y;

    // What distance is left?
    if (to->mNodeType == dKPNode_s::LEVEL && !mCalledEnteredNode) {
        mVec3_c toEndVec(to->mPosX - player->mPos.x, to->mPosY + player->mPos.y, 0.0f);
        float distToEnd = PSVECMag(toEndVec);

        if (distToEnd < 64.0f && dWMHud_c::m_instance) {
            mCalledEnteredNode = true;
            dWMHud_c::m_instance->enteredNode(to);
        }
    }

    // Check if we've reached the end yet
    if (
            (((move.x > 0) ? (player->mPos.x >= to->mPosX) : (player->mPos.x <= to->mPosX)) &&
             ((move.y > 0) ? (-player->mPos.y >= to->mPosY) : (-player->mPos.y <= to->mPosY)))
            ||
            (from->mPosX == to->mPosX && from->mPosY == to->mPosY)
       ) {

        mpCurrNode = to;
        player->mPos.x = to->mPosX;
        player->mPos.y = -to->mPosY;

        mIsJumping = false;
        mTimer = 0.0f;

        SpammyReport("reached path end (%p) with type %d\n", to, to->mNodeType);
        bool reallyStop = false;

        if (to->mNodeType == dKPNode_s::LEVEL) {
            // Always stop on levels
            reallyStop = true;
        } else if (to->mNodeType == dKPNode_s::CHANGE || to->mNodeType == dKPNode_s::WORLD_CHANGE || to->mNodeType == dKPNode_s::PASS_THROUGH) {
            // If there's only one exit here, then stop even though
            // it's a passthrough node
            reallyStop = (to->getAvailableExitCount() == 1);
        } else {
            // Quick check: do we *actually* need to stop on this node?
            // If it's a junction with more than two exits, but only two are open,
            // take the opposite open one
            if (!dScKoopatlas_c::m_instance->mIsWarpZone && to->getExitCount() > 2 && to->getAvailableExitCount() == 2) {
                reallyStop = false;
            } else {
                reallyStop = true;
            }
        }

        if (to->mNodeType == dKPNode_s::WORLD_CHANGE) {
            // Set the current world info
            dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);

            OSReport("Activating world change %d\n", to->mWorldNo);
            const dKPWorldDef_s *world = dScKoopatlas_c::m_instance->mMapData.findWorldDef(to->mWorldNo);
            if (world) {
                bool visiblyChange = true;
                if (strncmp(save->mWorldName, world->mpName, 32) == 0) {
                    OSReport("Already here, but setting BGM track\n");
                    visiblyChange = false;
                }

                OSReport("Found!\n");
                copyWorldDefToSave(world);

                bool wzHack = false;
                if (dScKoopatlas_c::m_instance->mIsWarpZone) {
                    save->mHudHue += 1000;

                    if (world->mWorldID > 0) {
                        dLevelInfo_c *linfo = &dLevelInfo_c::s_info;
                        dLevelInfo_c::entry_s *lastLevel;

                        if (world->mWorldID == 0) {
                            lastLevel = linfo->searchByDisplayNum(1, 27);
                        } else if (world->mWorldID != 7) {
                            lastLevel = linfo->searchByDisplayNum(world->mWorldID - 1, dKpLib::sc_lastCourse[world->mWorldID - 1]);
                        } else {
                            lastLevel = linfo->searchByDisplayNum(7, 3);
                        }

                        if (lastLevel) {
                            wzHack = !(save->isCourseDataFlag(lastLevel->mWorldNo, lastLevel->mLevelNo, dMj2dGame_c::GOAL_NORMAL));
                        }

                        // Another stupid thing
                        if (world->mWorldID == 7 && wzHack) {
                            if (save->isCourseDataFlag(9, 24, dMj2dGame_c::GOAL_NORMAL)) {
                                wzHack = false;
                            }
                        }
                    }
                }

                if (wzHack) {
                    save->mHudHue = 2000;
                    dWMHud_c::m_instance->hideFooter();
                } else {
                    if (visiblyChange && dWMHud_c::m_instance) {
                        dWMHud_c::m_instance->showFooter();
                    }
                }

                dKPMusic::play(world->mTrackID);

            } else if (to->mWorldNo == 0) {
                OSReport("No world\n");
                save->mTrackID = 0;
                dKPMusic::play(0);
                save->mWorldName[0] = 0;
                if (dWMHud_c::m_instance) {
                    dWMHud_c::m_instance->hideFooter();
                }
            } else {
                OSReport("World Def not found!\n");
            }
        }

        if (to->mNodeType == dKPNode_s::CHANGE) {
            // Go to another map

            // Should we continue moving?
            if (to->getAvailableExitCount() == 1) {
                mIsMoving = false;
            } else {
                startMovementTo(to->getOppositeAvailableExitTo(mpCurrPath));
            }

            dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);
            SpammyReport("Node: %x, %s\n", to->mpDestMap, to->mpDestMap);
            save->setCurrentWorld(dScKoopatlas_c::m_instance->getIndexForMapName(to->mpDestMap));

            SpammyReport("Change to map ID %d (%s), entrance ID %d\n", save->getCurrentWorld(), to->mpDestMap, to->mDestID);

            dScKoopatlas_c::m_instance->mMusicPersist = true;
            dFader_c::setFader((dFader_c::fader_type_e)to->mFadeType);

            u32 saveFlag = (mRequestSave ? 0x80000 : 0);
            saveFlag |= (mCheckedForMoveAfterLevel ? 0x40000 : 0);
            saveFlag |= (mAfterFortressMode ? 0x20000 : 0);
            dScene_c::setNextScene(fProfile::WORLD_MAP, 0x10000000 | (to->mDestID << 20) | saveFlag, 0);

        } else if (reallyStop) {
            // Stop here
            bool movingAgain = false;
            player->mIsEffect = false;
            player->mIsSound = false;

            SpammyReport("stopping here\n");
            mIsMoving = false;
            mIsSwimming = false;

            dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);
            save->setCurrentPathNode(mpPathLayer->findNodeID(to));
            if (!mCalledEnteredNode && dWMHud_c::m_instance) {
                dWMHud_c::m_instance->enteredNode();
            }

            // Should we continue here? (Requested by Jason)
            int held = dGameKey_c::m_instance->mRemocon[0]->mHoldButtons;
            int pressedDir = dKpLib::getPressedDir(held);

            if (pressedDir >= 0) {
                // Use an exit if possible
                if (canUseExit(mpCurrNode->mpExits[pressedDir])) {
                    startMovementTo(mpCurrNode->mpExits[pressedDir]);
                    movingAgain = true;
                } else {
                    static u16 sc_direction[] = {-0x4000, 0x4000, -0x7FFF, 0};
                    daWMPlayer_c::m_instance->setTargetRotY(sc_direction[pressedDir]);
                }
            }

            if (!movingAgain) {
                player->startAnimation(dPyMdlBase_c::WAIT_SELECT, 1.2, 10.0, 0.0);
            }

        } else {
            startMovementTo(to->getOppositeAvailableExitTo(mpCurrPath));
            SpammyReport("Passthrough, continuing to next path\n");
        }
    }

    mIsFirstPathDone = true;
}

void dWMPathManager_c::copyWorldDefToSave(const dKPWorldDef_s *world) {
    if (world == nullptr) {
        OSReport("copyWorldDefToSave: Specified world is null!\n");
        return;
    }

    dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);

    // World Name
    strncpy(save->mWorldName, world->mpName, 32);
    save->mWorldName[31] = 0;

    save->mWorldID = world->mWorldID;
    save->mTrackID = world->mTrackID;

    // This is used to update and load world info without needing
    // to edit hardcoded values or exit and enter the world again
    save->mWorldDefKeyID = world->mKeyID;

    for (int i = 0; i < 2; i++) {
        save->mFileTextColors[i] = world->mFileTextColors[i];
        save->mFileBackColors[i] = world->mFileBackColors[i];
        save->mHudTextColors[i] = world->mHudTextColors[i];
    }

    save->mHudHue = world->mHudHue;
    save->mHudSat = world->mHudSat;
    save->mHudLight = world->mHudLight;

    if ((save->mTitleWorldNo == 3) && (save->mTitleLevelNo == 10)) {
        return;
    }

    save->mTitleWorldNo = world->mTitleWorldNo;
    save->mTitleLevelNo = world->mTitleLevelNo;
}

void dWMPathManager_c::activatePoint() {
    if (mLevelBeginWait >= 0) {
        return;
    }

    if (mpCurrNode->mNodeType == dKPNode_s::LEVEL) {
        int w = mpCurrNode->mLevelNo[0] - 1;
        int l = mpCurrNode->mLevelNo[1] - 1;

        // Shops
        if (l == 98) {
            dWMShop_c::m_instance->show(w);
            dWMHud_c::m_instance->hideAll();
            dScKoopatlas_c::m_instance->mStateMgr.changeState(dScKoopatlas_c::StateID_ShopWait);
            return;
        }

        // One-time levels
        if ((l >= 29) && (l <= 36)) {
            dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);
            u32 conds = save->getCourseDataFlag(w, l);

            SpammyReport("Toad House Flags: %x\n", conds);
            if (conds & dMj2dGame_c::GOAL_MASK) { 
                SndAudioMgr::sInstance->startSystemSe(SE_SYS_INVALID, 1);
                return;
            }
        }

        SndAudioMgr::sInstance->startSystemSe(SE_SYS_GAME_START, 1);

        nw4r::snd::SoundHandle vocHandle;
        SndAudioMgr::sInstance->startSound(&vocHandle, dKpLib::getPlayerSe("CS_COURSE_IN"), 1);
        if (daPyMng_c::mPlayerMode[daPyMng_c::mPlayerType[0]] == POWERUP_MINI_MUSHROOM) {
            vocHandle.SetPitch(1.5f);
        }

        daWMPlayer_c::m_instance->startAnimation(dPyMdlBase_c::COURSE_IN, 1.2f, 10.0f, 0.0f);
        daWMPlayer_c::m_instance->setTargetRotY(0);

        mIsEnterLevel = true;
        mLevelBeginWait = 40;
        mpLevelEntry = dLevelInfo_c::s_info.searchBySlot(w, l);

        dKPMusic::stop();
    }
}


void dWMPathManager_c::unlockAllPaths(UNLOCK_TYPE_e type) {
    if (type >= TYPE_COUNT) {
        return;
    }

    dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);
    SndAudioMgr::sInstance->startSystemSe(SE_SYS_ROUTE_OK, 1);

    // Unlock all normal/secret exits
    if (type == TYPE_ALL_NORMAL || type == TYPE_ALL_SECRET) {
        for (int w = 0; w < WORLD_COUNT; w++) {
            for (int l = 0; l < STAGE_COUNT; l++) {
                ulong goalFlag = (type == TYPE_ALL_SECRET) ? dMj2dGame_c::GOAL_SECRET : dMj2dGame_c::GOAL_NORMAL;
                save->onCourseDataFlag(w, l, (goalFlag | dMj2dGame_c::COIN_MASK));
            }
        }
    }

    // Unlock both exits for current node
    if (type == TYPE_CURR_NODE) {
        if (mpCurrNode->mNodeType == dKPNode_s::LEVEL) {
            int w = mpCurrNode->mLevelNo[0] - 1;
            int l = mpCurrNode->mLevelNo[1] - 1;
            
            save->onCourseDataFlag(w, l, (dMj2dGame_c::GOAL_MASK | dMj2dGame_c::COIN_MASK));
        }
    }

    unlockPaths();
    finalisePathUnlocks();

    // TODO: Split part of setupNodeExtra() into a function for getting
    // all anim CLR data (which we call here and use to update anims)
    /*for (int i = 0; i < mpPathLayer->mNodeNum; i++) {
        dKPNode_s *node = mpPathLayer->mpNodes[i];
        node->setupNodeExtra();
    }*/
}




void dWMPathManager_c::findCameraBoundsForUnlockedPaths() {
    dKPMapData_c *data = &dScKoopatlas_c::m_instance->mMapData;

    mCamMinX = 10000;
    mCamMaxX = 0;
    mCamMinY = 10000;
    mCamMaxY = 0;

    mNodeStackLen = 0;
    for (int i = 0; i < data->mpPathLayer->mNodeNum; i++) {
        data->mpPathLayer->mpNodes[i]->mIsVisited = false;
    }

    visitNodeForCamCheck(mpCurrNode);
    OSReport("Worked out camera bounds: %d,%d to %d,%d with validity %d\n", mCamMinX, mCamMinY, mCamMaxX, mCamMaxY, mAreCamBoundsValid);
}

void dWMPathManager_c::visitNodeForCamCheck(dKPNode_s *node) {
    mNodeStackLen++;
    node->mIsVisited = true;

    for (int i = 0; i < 4; i++) {
        dKPPath_s *path = node->mpExits[i];
        if (!path) {
            continue;
        }

        OSReport("Checking path %p, whose status is %d\n", path, path->mIsAvailable);
        if (path->mIsAvailable == dKPPath_s::NEWLY_AVAILABLE) {
            addNodeToCameraBounds(path->mpStartPoint);
            addNodeToCameraBounds(path->mpEndPoint);
        }

        // Should we follow the other node?
        dKPNode_s *otherNode = path->getOtherNodeTo(node);
        if (otherNode->mIsVisited) {
            continue;
        }

        if (otherNode->mNodeType == otherNode->LEVEL) {
            OSReport("Not travelling to %p because it's level %d-%d\n", otherNode, otherNode->mLevelNo[0], otherNode->mLevelNo[1]);
            continue;
        }
        if (otherNode->mNodeType == otherNode->CHANGE) {
            OSReport("Not travelling to %p because it's a change\n", otherNode);
            continue;
        }
        if (otherNode->mNodeType == otherNode->WORLD_CHANGE) {
            OSReport("Not travelling to %p because it's a world change\n", otherNode);
            continue;
        }

        visitNodeForCamCheck(otherNode);
    }

    mNodeStackLen--;
}

void dWMPathManager_c::addNodeToCameraBounds(dKPNode_s *node) {
    mAreCamBoundsValid = true;
    OSReport("Adding node to camera bounds: %p at %d,%d\n", node, node->mPosX, node->mPosY);

    if (node->mPosX < mCamMinX) {
        mCamMinX = node->mPosX;
    }

    if (node->mPosX > mCamMaxX) {
        mCamMaxX = node->mPosX;
    }

    if (node->mPosY < mCamMinY) {
        mCamMinY = node->mPosY;
    }

    if (node->mPosY > mCamMaxY) {
        mCamMaxY = node->mPosY;
    }
}
#endif
