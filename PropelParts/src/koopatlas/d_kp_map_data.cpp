#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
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

    const char *colour;
    //OSReport("Level %d-%d, unlocked: %d, exitComplete: %d", world, level, unlocked, exitComplete);

    // Default: non-unlocked levels AND completed one-time levels
    colour = "g3d/black.brres";

    // One-time levels
    if ((level >= 30) && (level <= 37)) {
        if (unlocked && !exitComplete) {
            colour = "g3d/red.brres";
        }
    }

    // Shop
    else if (level == 99) {
        colour = "g3d/shop.brres";
    }

    // Everything else
    else if (unlocked) {
        if (mHasSecretExit) {
            if (exitComplete && secretComplete) {
                colour = "g3d/blue.brres";
            } else if (exitComplete || secretComplete) {
                colour = "g3d/purple.brres";
            } else {
                colour = "g3d/red.brres";
            }
        } else {
            if (exitComplete) {
                colour = "g3d/blue.brres";
            } else {
                colour = "g3d/red.brres";
            }
        }
    }

    // Setup the model
    mpExtra->mAllocator.createFrmHeap(-1, mHeap::g_gameHeaps[0], 0, 0x20);

    nw4r::g3d::ResFile file(dResMng_c::m_instance->getRes("cobCourse", colour));
    mpExtra->mModel.create(file.GetResMdl("cobCourse"), &mpExtra->mAllocator, 0x224, 1, 0);
    PSMTXIdentity(mpExtra->mMatrix);
    dGameCom::SetSoftLight_MapObj(mpExtra->mModel, 0);

    mpExtra->mAllocator.adjustFrmHeap();
}

void dKPNode_s::setLayerAlpha(u8 alpha) {
    if (mpTileLayer != nullptr) {
        mpTileLayer->mAlpha = alpha;
    }

    if (mpDoodadLayer != nullptr) {
        mpDoodadLayer->mAlpha = alpha;
    }
}

void dKPPath_s::setLayerAlpha(u8 alpha) {
    if (mpTileLayer != nullptr) {
        mpTileLayer->mAlpha = alpha;
    }

    if (mpDoodadLayer != nullptr) {
        mpDoodadLayer->mAlpha = alpha;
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
