#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_s_koopatlas.hpp>
#include <propelparts/bases/d_kp_map_data.hpp>
#include <game/bases/d_game_com.hpp>
#include <game/bases/d_res_mng.hpp>
#include <game/bases/d_save_mng.hpp>

// HELPER FUNCTIONS
dKPPath_s *dKPNode_s::getOppositeExitTo(dKPPath_s *path, bool mustBeAvailable) {
    for (int i = 0; i < 4; i++) {
        dKPPath_s *check = mpExits[i];

        if ((check != nullptr) && check != path) {
            if (mustBeAvailable && !check->mIsAvailable) {
                continue;
            }

            return check;
        }
    }

    return nullptr;
}

int dKPNode_s::getExitCount(bool mustBeAvailable) {
    int ct = 0;

    for (int i = 0; i < 4; i++) {
        if (mpExits[i] && (mustBeAvailable ? mpExits[i]->mIsAvailable : true)) {
            ct++;
        }
    }

    return ct;
}

bool dKPNode_s::isUnlocked() {
    for (int i = 0; i < 4; i++) {
        if (mpExits[i]) {
            if (mpExits[i]->mIsAvailable) {
                return true;
            }
        }
    }

    return false;
}

// TODO: Part of this (or all of it?) should be split off into a method in dKPNodeExtra_c
void dKPNode_s::setupNodeExtra() {
    int world = mLevelNo[0];
    int level = mLevelNo[1];

    dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);
    u32 conds = save->getCourseDataFlag(world - 1, level - 1);

    bool unlocked = isUnlocked();
    bool exitComplete = false;
    bool secretComplete = false;

    if (conds & dMj2dGame_c::GOAL_NORMAL) {
        exitComplete = true;
    }

    if (conds & dMj2dGame_c::GOAL_SECRET) {
        secretComplete = true;
    }

    //OSReport("Level %d-%d, unlocked: %d, exitComplete: %d", world, level, unlocked, exitComplete);

    // Default: Locked levels + completed one-time levels
    const char *anmClrName = "cobCourseClear";
    float patFrame = dKPNodeExtra_c::FRAME_COURSE;
    float clrFrame = 0.0f;
    float clrRate = 0.0f;

    // One-time levels
    if ((level >= 30) && (level <= 37)) {
        if (unlocked && !exitComplete) {
            anmClrName = "cobCourseOpen";
            clrRate = 1.0f;
        }
    }

    // Shop
    else if (level == 99) {
        anmClrName = "cobCourseClear";
#ifdef ADJUST_LEVEL_NODE_ANGLE
        patFrame = dKPNodeExtra_c::FRAME_SHOP_90DEG;
#else
        patFrame = dKPNodeExtra_c::FRAME_SHOP;
#endif
    }

    // Everything else
    else if (unlocked) {
        if (mHasSecretExit) {
            if (exitComplete && secretComplete) {
                anmClrName = "cobCourseClear";
                clrFrame = 1.0f;
            } else if (exitComplete || secretComplete) {
                anmClrName = "cobCourseSecret";
            } else {
                anmClrName = "cobCourseOpen";
                clrRate = 1.0f;
            }
        } else {
            if (exitComplete) {
                anmClrName = "cobCourseClear";
                clrFrame = 1.0f;
            } else {
                anmClrName = "cobCourseOpen";
                clrRate = 1.0f;
            }
        }
    }

#ifndef ANIMATE_LEVEL_NODES
    // Use the Super Guide anim if the user wants static node colors
    if (!strcmp(anmClrName, "cobCourseOpen")) {
        anmClrName = "cobCourseHelp";
    }
#endif

    if (!strcmp(anmClrName, "cobCourseOpen")) {
        if (mIsNew) {
            // Don't make the node red yet if its a new unlock
            anmClrName = "cobCourseClear";
            clrRate = 0.0f;
            clrFrame = 0.0f;
        } else if (dScKoopatlas_c::m_instance->mPathManager.mNewlyAvailableLevels != 0) {
            // Freeze the node here while we wait on new ones to unlock
            clrRate = 0.0f;
            clrFrame = 60.0f;
        }
    }

    mpExtra->mPatFrameType = patFrame;
    mpExtra->mpAnmClrName = anmClrName;

    // Setup the model
    mpExtra->mAllocator.createFrmHeap(-1, mHeap::g_gameHeaps[0], 0, 0x20);

    mpExtra->mResFile = dResMng_c::m_instance->getRes("cobCourse", "g3d/model.brres");
    nw4r::g3d::ResMdl resMdl = mpExtra->mResFile.GetResMdl("cobCourse");

    mpExtra->mModel.create(resMdl, &mpExtra->mAllocator, 0x32F, 1, 0);

    // Prepare the TexPAT anim
    nw4r::g3d::ResAnmTexPat resPat = mpExtra->mResFile.GetResAnmTexPat("cobCourse");
    mpExtra->mAnmTexPat.create(resMdl, resPat, &mpExtra->mAllocator);
    mpExtra->mAnmTexPat.setAnm(mpExtra->mModel, resPat, 0, m3d::FORWARD_ONCE);
    mpExtra->mModel.setAnm(mpExtra->mAnmTexPat);

    mpExtra->mAnmTexPat.setRate(0.0f, 0);
    mpExtra->mAnmTexPat.setFrame(patFrame, 0);

    // Prepare CLR animation
    nw4r::g3d::ResAnmClr resClr = mpExtra->mResFile.GetResAnmClr(anmClrName);
    mpExtra->mAnmClr.create(resMdl, resClr, &mpExtra->mAllocator, 0, 1);
    mpExtra->mAnmClr.setAnm(mpExtra->mModel, resClr, 0, m3d::FORWARD_LOOP);
    mpExtra->mModel.setAnm(mpExtra->mAnmClr);

    mpExtra->mAnmClr.setRate(clrRate, 0);
    mpExtra->mAnmClr.setFrame(clrFrame, 0);

    // Dummy CHR animation to rotate the node
    nw4r::g3d::ResAnmChr resChr = mpExtra->mResFile.GetResAnmChr("cobCourse");
    mpExtra->mAnmChr.create(resMdl, resChr, &mpExtra->mAllocator);
    mpExtra->mAnmChr.setAnm(mpExtra->mModel, resChr, m3d::FORWARD_ONCE);
    mpExtra->mModel.setAnm(mpExtra->mAnmChr);

    mpExtra->mAnmChr.setRate(0.0f);
#ifdef ADJUST_LEVEL_NODE_ANGLE
    mpExtra->mAnmChr.setFrame(1.0f);
#else
    mpExtra->mAnmChr.setFrame(0.0f);
#endif

    PSMTXIdentity(mpExtra->mMatrix);
    dGameCom::SetSoftLight_MapObj(mpExtra->mModel, 0);

    mpExtra->mAllocator.adjustFrmHeap();
}

void dKPNodeExtra_c::setAnmClr(const char *name, float frame, float rate, m3d::playMode_e playMode) {
    nw4r::g3d::ResAnmClr resClr = mResFile.GetResAnmClr(name);
    mpAnmClrName = name;

    mAnmClr.setAnm(mModel, resClr, 0, playMode);
    mModel.setAnm(mAnmClr);

    mAnmClr.setRate(rate, 0);
    mAnmClr.setFrame(frame, 0);
}

void dKPNode_s::setLayerAlpha(u8 tileAlpha, u8 doodadAlpha) {
    if (mpTileLayer != nullptr) {
        mpTileLayer->mAlpha = tileAlpha;
    }

    if (mpDoodadLayer != nullptr) {
        mpDoodadLayer->mAlpha = doodadAlpha;
    }
}

void dKPPath_s::setLayerAlpha(u8 tileAlpha, u8 doodadAlpha) {
    if (mpTileLayer != nullptr) {
        mpTileLayer->mAlpha = tileAlpha;
    }

    if (mpDoodadLayer != nullptr) {
        mpDoodadLayer->mAlpha = doodadAlpha;
    }
}

int dKPLayer_s::findNodeID(dKPNode_s *node) {
    for (int i = 0; i < mNodeNum; i++) {
        if (mpNodes[i] == node) {
            return i;
        }
    }

    return -1;
}

dKPMapData_c::dKPMapData_c() {
    mpData = nullptr;
    mFixedUp = false;
    mpLevelNodeExtraArray = nullptr;
    mpTilesetLoaders = nullptr;
    mTilesetsLoaded = false;
}

dKPMapData_c::~dKPMapData_c() {
    if (mpLevelNodeExtraArray) {
        delete[] mpLevelNodeExtraArray;
    }

    unloadTilesets();
    mFileLoader.freeResouce();
}

bool dKPMapData_c::load(const char *filename) {
    mpData = (dKPMapFile_s*)mFileLoader.request(filename, 0, mHeap::g_archiveHeap);
    if (mpData == nullptr) {
        return false;
    }

    if (!mFixedUp) {
        fixup();
    }

    bool didLoadTilesets = loadTilesets();
    bool didLoadBG = (mBgLoader.request(mpData->mpBackgroundName, 0, nullptr) != 0);

    return didLoadTilesets && didLoadBG;
}

bool dKPMapData_c::loadTilesets() {
    if (mTilesetsLoaded) {
        return true;
    }

    if (mpTilesetLoaders == nullptr) {
        mpTilesetLoaders = new dDvd::loader_c[mpData->mTilesetNum];
    }

    bool result = true;

    for (int i = 0; i < mpData->mTilesetNum; i++) {
        char *name = ((char*)mpData) + (mpData->mpTilesets[i].dummy[3] - 0x10000000);
        EGG::ExpHeap *heap = (i < 9) ? mHeap::g_gameHeaps[2] : mHeap::g_archiveHeap;
        result &= (mpTilesetLoaders[i].request(name, 0, heap) != 0);
    }

    if (result) {
        mTilesetsLoaded = true;

        for (int i = 0; i < mpData->mTilesetNum; i++) {
            mpData->mpTilesets[i].dummy[3] = (((u32)mpTilesetLoaders[i].getBuffer() & ~0xC0000000) >> 5);
        }
    }

    return mTilesetsLoaded;
}

void dKPMapData_c::unloadTilesets() {
    if (mpTilesetLoaders != nullptr) {
        for (int i = 0; i < mpData->mTilesetNum; i++) {
            mpTilesetLoaders[i].freeResouce();
        }

        delete[] mpTilesetLoaders;
    }

    mBgLoader.freeResouce();
}

void dKPMapData_c::fixup() {
    OSReport("Fixing pointers\n");
    mFixedUp = true;

    fixRef(mpData->mpLayers);
    fixRef(mpData->mpTilesets);
    fixRef(mpData->mpUnlockData);
    fixRef(mpData->mpSectors);
    fixRef(mpData->mpBackgroundName);

    if (mpData->mVersion >= 2) {
        fixRef(mpData->mpWorlds);
        for (int i = 0; i < mpData->mWorldNum; i++) {
            fixRef(mpData->mpWorlds[i].mpName);
        }
    }

    for (int iLayer = 0; iLayer < mpData->mLayerNum; iLayer++) {
        dKPLayer_s *layer = fixRef(mpData->mpLayers[iLayer]);

        switch (layer->mLayerType) {
            case dKPLayer_s::OBJECTS:
                fixRef(layer->mpTileset);
                break;

            case dKPLayer_s::DOODADS:
                for (int iDood = 0; iDood < layer->mDoodadNum; iDood++) {
                    dKPDoodad_s *doodad = fixRef(layer->mpDoodads[iDood]);

                    fixRef(doodad->mpTexObj);
                    fixTexObjSafe(doodad->mpTexObj);
                }
                break;
                
            case dKPLayer_s::PATHS:
                mpPathLayer = layer;

                fixRef(layer->mpPaths);
                fixRef(layer->mpNodes);

                for (int iPath = 0; iPath < layer->mPathNum; iPath++) {
                    dKPPath_s *path = fixRef(layer->mpPaths[iPath]);

                    fixRef(path->mpStartPoint);
                    fixRef(path->mpEndPoint);

                    fixRef(path->mpTileLayer);
                    fixRef(path->mpDoodadLayer);
                }

                for (int iNode = 0; iNode < layer->mNodeNum; iNode++) {
                    dKPNode_s *node = fixRef(layer->mpNodes[iNode]);

                    for (int i = 0; i < 4; i++) {
                        fixRef(node->mpExits[i]);
                    }

                    fixRef(node->mpTileLayer);
                    fixRef(node->mpDoodadLayer);

                    if (node->mNodeType == dKPNode_s::CHANGE) {
                        fixRef(node->mpDestMap);
                        OSReport("CHANGE Node: %x, %s\n", node->mpDestMap, node->mpDestMap);
                    }

                }
                break;
        }
    }

    
    // Before we finish here, create the Node Extra classes

    // First off, count how many we need...
    int count = 0;
    for (int nodeIdx = 0; nodeIdx < mpPathLayer->mNodeNum; nodeIdx++) {
        if (mpPathLayer->mpNodes[nodeIdx]->mNodeType == dKPNode_s::LEVEL) {
            count++;
        }
    }

    mpLevelNodeExtraArray = new dKPNodeExtra_c[count];

    int extraIdx = 0;

    for (int nodeIdx = 0; nodeIdx < mpPathLayer->mNodeNum; nodeIdx++) {
        if (mpPathLayer->mpNodes[nodeIdx]->mNodeType == dKPNode_s::LEVEL) {
            mpPathLayer->mpNodes[nodeIdx]->mpExtra = &mpLevelNodeExtraArray[extraIdx];
            extraIdx++;
        }
    }
}


const dKPWorldDef_s *dKPMapData_c::findWorldDef(int id) const {
    for (int i = 0; i < mpData->mWorldNum; i++) {
        if (mpData->mpWorlds[i].mKeyID == id) {
            return &mpData->mpWorlds[i];
        }
    }

    return nullptr;
}

const dKPWorldDef_s *dKPMapData_c::findWorldDefByWorldID(int id) const {
    for (int i = 0; i < mpData->mWorldNum; i++) {
        if (mpData->mpWorlds[i].mWorldID == id) {
            return &mpData->mpWorlds[i];
        }
    }

    return nullptr;
}
#endif
