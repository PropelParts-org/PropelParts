#include <kamek.h>
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_kp_map.hpp>
#include <propelparts/bases/d_kp_camera.hpp>
#include <game/bases/d_res_mng.hpp>
#include <game/cLib/c_counter.hpp>
#include <game/mLib/m_3d/global.hpp>

template <typename T>
inline T min(T one, T two) { return (one < two) ? one : two; }

template <typename T>
inline T max(T one, T two) { return (one > two) ? one : two; }

#define M_PI_2 (M_PI / 2)
#define DEGREE_TO_RAD(a) ((a) *  0.01745329252f)

//#define TILE_DEBUGGING
//#define BOUND_DEBUGGING
//#define DOODAD_DEBUGGING

#ifdef TILE_DEBUGGING
#define TileReport OSReport
#else
#define TileReport(...)
#endif

#ifdef BOUND_DEBUGGING
#define BoundReport OSReport
#else
#define BoundReport(...)
#endif

#ifdef DOODAD_DEBUGGING
#define DoodadReport OSReport
#else
#define DoodadReport(...)
#endif

dWMMap_c *dWMMap_c::m_instance = nullptr;

dWMMap_c *dWMMap_c_classInit() {
    dWMMap_c *c = new dWMMap_c;
    dWMMap_c::m_instance = c;
    return c;
}

// Replace WM_MAP actor
kmWritePointer(0x80984710, &dWMMap_c_classInit);

int dWMMap_c::create() {
    mRenderer.mAllocator.attach(mHeap::g_gameHeaps[0], 0x20);
    mRenderer.create(&mRenderer.mAllocator, nullptr);

    PSMTXTrans(mBgMatrix, 0.0f, 0.0f, -500.0f);

    mAllocator.createFrmHeap(-1, mHeap::g_gameHeaps[0], 0, 0x20);
    nw4r::g3d::ResFile file(dScKoopatlas_c::m_instance->mMapData.mBgLoader.getBuffer());
    file.CheckRevision();
    file.Init();
    file.Bind(file);

    nw4r::g3d::ResMdl resMdl = file.GetResMdl("KpBG");
    nw4r::g3d::ResAnmTexSrt resTexSrt = file.GetResAnmTexSrt("KpBG");

    mBgModel.create(resMdl, &mAllocator, 0x32C, 1, 0);
    mBgAnmSrt.create(resMdl, resTexSrt, &mAllocator, 0, 1);
    mBgAnmSrt.setAnm(mBgModel, resTexSrt, 0, m3d::FORWARD_LOOP);
    mBgModel.setAnm(mBgAnmSrt, 0.0f);

    static int sc_effectGroups[] = {1, 0, 4, 5, 7, 8, 9, 10, 11, 12, 13, 14};
    static int sc_effectPrios[] = {141, 142, 143, 129, 144, 145, 146, 147, 148, 149, 150, 151};
    for (int i = 0; i < EFFECT_RENDERER_COUNT; i++) {
        mEffectProcs[i].create(&mAllocator, -1, sc_effectPrios[i], sc_effectGroups[i]);
    }

    bool lsRotate = false;
    switch (dScKoopatlas_c::m_instance->mCurrMapID) {
        case 5: // Starry Sky
            mLaunchStarPos.x = 5424.0f;
            mLaunchStarPos.y = -4416.0f;
            mShowLaunchStar = true;
            break;
        /*case 11: // Sky City
            mLaunchStarPos.x = 3216.0f;
            mLaunchStarPos.y = -3120.0f;
            mShowLaunchStar = true;
            break;*/
        case 6: // Planet Koopa
            lsRotate = true;
            mLaunchStarPos.x = 2268.0f;
            mLaunchStarPos.y = -3420.0f;
            mShowLaunchStar = true;
            break;
    }

    if (mShowLaunchStar) {
        nw4r::g3d::ResFile lsRes(dResMng_c::m_instance->getRes("StarRing", "g3d/StarRing.brres"));
        nw4r::g3d::ResMdl lsMdl = lsRes.GetResMdl("StarRing");
        mLaunchStarModel.create(lsMdl, &mAllocator, 0x32C, 1, 0);

        nw4r::g3d::ResAnmChr lsAnm = lsRes.GetResAnmChr("StarRing_wait");
        mLaunchStarAnmChr.create(lsMdl, lsAnm, &mAllocator, 0);

        mLaunchStarAnmChr.setAnm(mLaunchStarModel, lsAnm, m3d::FORWARD_LOOP);
        mLaunchStarModel.setAnm(mLaunchStarAnmChr);

        PSMTXTrans(mLaunchStarMatrix, mLaunchStarPos.x, mLaunchStarPos.y, 1000.0f);
        mAng3_c lsAngle(0x2000, (lsRotate) ? 0x6200 : -0x5C00, 0);
        mLaunchStarMatrix.ZXYrotM(lsAngle);
    }

    mAllocator.adjustFrmHeap();

    // This is a temporary fix and should be removed once the path manager is implemented
    dKPLayer_s *pathLayer = dScKoopatlas_c::m_instance->mMapData.mpPathLayer;
    for (int i = 0; i < pathLayer->mNodeNum; i++)
		if (pathLayer->mpNodes[i]->mNodeType == dKPNode_s::LEVEL)
			pathLayer->mpNodes[i]->setupNodeExtra();

    return true;
}

int dWMMap_c::execute() {
    mBgAnmSrt.play();

    mBgModel.setLocalMtx(&mBgMatrix);
    mBgModel.setScale(1.0f, 1.0f, 1.0f);
    mBgModel.calc(false);

    doEffects();

    if (mShowLaunchStar) {
        mLaunchStarAnmChr.play();
        mLaunchStarModel.play();
        mLaunchStarModel.setLocalMtx(&mLaunchStarMatrix);
        mLaunchStarModel.setScale(0.035f, 0.035f, 0.035f);
        mLaunchStarModel.calc(false);
    }

    return true;
}

int dWMMap_c::draw() {
    mRenderer.entry();
    mBgModel.entry();

    if (mShowLaunchStar) {
        mLaunchStarModel.entry();
    }

    for (int i = 0; i < EFFECT_RENDERER_COUNT; i++) {
        mEffectProcs[i].entry();
    }

    dKPMapData_c *dataCls = &dScKoopatlas_c::m_instance->mMapData;
    renderPathLayer(dataCls->mpPathLayer);
    return true;
}


void dWMMap_c::renderer_c::drawOpa() { }

void dWMMap_c::renderer_c::drawXlu() {
    drawLayers();
}

void dWMMap_c::renderer_c::drawLayers() {
    dScKoopatlas_c *wm = dScKoopatlas_c::m_instance;
    dKPMapData_c *dataCls = &wm->mMapData;
    dKPMapFile_s *data = dataCls->mpData;

    mBasePosZ = -100.0f - (2 * data->mLayerNum);

    bool skipFirstLayer = (wm->mCurrMapID == 0) && !(wm->mIsFirstPlay);

    beginRendering();

    for (int iLayer = data->mLayerNum - 1; iLayer >= 0; iLayer--) {
        if (skipFirstLayer && iLayer == 0) {
            continue;
        }

        dKPLayer_s *layer = data->mpLayers[iLayer];

        // Adjust Z position
        mVec3_c mtxTrans = mRenderMtx.getTranslation();
        mRenderMtx.trans(mtxTrans.x, mtxTrans.y, mtxTrans.z + 2.0f);

        if (layer->mLayerType == dKPLayer_s::PATHS) {
            // Rebase the camera matrix
            mBasePosZ = 3500.0f;
            nw4r::g3d::Camera cam3d(m3d::getCamera(0));
            cam3d.GetCameraMtx(&mRenderMtx);
            PSMTXTransApply(mRenderMtx, mRenderMtx, 0.0f, 0.0f, mBasePosZ);
        }

        // Skip invisible layers
        if (layer->mAlpha == 0) {
            continue;
        }

        TileReport("Checking layer %d with type %d\n", iLayer, layer->type);

        GXColor tevColor0 = {255, 255, 255, layer->mAlpha};
        GXSetTevColor(GX_TEVREG0, tevColor0);

        if (layer->mLayerType == dKPLayer_s::OBJECTS) {
            renderTileLayer(layer, data->mpSectors);
        } else if (layer->mLayerType == dKPLayer_s::DOODADS) {
            renderDoodadLayer(layer);
        }
    }

    endRendering();
}

void dWMMap_c::renderer_c::beginRendering() {
    mpCurrTexture = nullptr;

    nw4r::g3d::Camera cam3d(m3d::getCamera(0));
    cam3d.GetCameraMtx(&mRenderMtx);
    PSMTXTransApply(mRenderMtx, mRenderMtx, 0, 0, mBasePosZ);

    GXSetCurrentMtx(GX_PNMTX0);

    dWorldCamera_c *camera = dWorldCamera_c::m_instance;
    mMinX = ((int)camera->mScreenLeft) / 24;
    mMinY = ((int)(-camera->mScreenTop) - 23) / 24;
    mMaxX = (((int)(camera->mScreenLeft + camera->mScreenWidth)) + 23) / 24;
    mMaxY = ((int)(-camera->mScreenTop + camera->mScreenHeight)) / 24;

    GXClearVtxDesc();

    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);

    // Tiles
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_S16, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);

    // Doodads
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX0, GX_TEX_ST, GX_U8, 8);

    GXSetNumIndStages(0);
    for (int i = 0; i < 0x10; i++) {
        GXSetTevDirect((GXTevStageID)i);
    }

    GXSetNumChans(0);
    GXSetNumTexGens(1);

    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);

    GXSetNumTevStages(1);
    GXSetNumIndStages(0);

    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);

    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_C1, GX_CC_C0, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);

    GXSetZCompLoc(GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_SET);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_OR, GX_GREATER, 0);

    GXColor fogColor = {0, 0, 0, 0};
    GXSetFog(GX_FOG_NONE, fogColor, 0.0f, 0.0f, 0.0f, 0.0f);
    GXSetFogRangeAdj(GX_FALSE, 0, 0);

    GXSetCullMode(GX_CULL_NONE);

    GXSetDither(GX_TRUE);

    GXColor tevColor0 = {255, 255, 255, 255};
    GXColor tevColor1 = {0, 0, 0, 255};
    GXSetTevColor(GX_TEVREG0, tevColor0);
    GXSetTevColor(GX_TEVREG1, tevColor1);
}

void dWMMap_c::renderer_c::renderTileLayer(dKPLayer_s *layer, dKPLayer_s::sector_s *sectors) {
    //TileReport("Rendering layer %p\n", layer);

    // Don't render it if we don't need to
    if ((mMaxX < layer->mLeft) || (mMinX > layer->mRight)) {
        return;
    }

    if ((mMaxY < layer->mTop) || (mMinY > layer->mBottom)) {
        return;
    }

    // Setup
    loadCamera();
    loadTexture(layer->mpTileset);

    // Figure out what to render
    BoundReport("Regular render area: %d,%d to %d,%d\n", minX, minY, maxX, maxY);
    BoundReport("Layer bounds: %d,%d to %d,%d\n", layer->left, layer->top, layer->right, layer->bottom);
    int toRenderMinX = max(mMinX, layer->mLeft);
    int toRenderMinY = max(mMinY, layer->mTop);

    int toRenderMaxX = min(mMaxX, layer->mRight);
    int toRenderMaxY = min(mMaxY, layer->mBottom);

    int sectorBaseX = layer->mSectorLeft;
    int sectorBaseY = layer->mSectorTop;
    int sectorIndexStride = (layer->mSectorRight - layer->mSectorLeft + 1);

    int sectorMinX = toRenderMinX / 16;
    int sectorMinY = toRenderMinY / 16;
    int sectorMaxX = toRenderMaxX / 16;
    int sectorMaxY = toRenderMaxY / 16;
    BoundReport("To render: %d,%d to %d,%d\n", toRenderMinX, toRenderMinY, toRenderMaxX, toRenderMaxY);
    BoundReport("sectors %d,%d to %d,%d\n", sectorMinX, sectorMinY, sectorMaxX, sectorMaxY);

    for (int sectorY = sectorMinY; sectorY <= sectorMaxY; sectorY++) {
        int baseIndex = (sectorY - sectorBaseY) * sectorIndexStride;

        int iMinY = (sectorY == sectorMinY) ? (toRenderMinY & 0xF) : 0;
        int iMaxY = (sectorY == sectorMaxY) ? (toRenderMaxY & 0xF) : 15;

        int worldSectorY = sectorY << 4;

        for (int sectorX = sectorMinX; sectorX <= sectorMaxX; sectorX++) {
            u16 index = layer->mIndices[baseIndex + sectorX - sectorBaseX];
            TileReport("Sector index @ %d,%d: %d\n", sectorX, sectorY, index);
            if (index == 0xFFFF)
                continue;

            dKPLayer_s::sector_s *sector = &sectors[index];

            int iMinX = (sectorX == sectorMinX) ? (toRenderMinX & 0xF) : 0;
            int iMaxX = (sectorX == sectorMaxX) ? (toRenderMaxX & 0xF) : 15;
            TileReport("Min/Max: X: %d,%d Y: %d,%d\n", iMinX, iMaxX, iMinY, iMaxY);

            int worldSectorX = sectorX << 4;

            for (int inY = iMinY; inY <= iMaxY; inY++) {
                for (int inX = iMinX; inX <= iMaxX; inX++) {
                    u16 tileID = (*sector)[inY][inX];
                    if (tileID == 0xFFFF)
                        continue;

                    s16 worldX = (worldSectorX | inX) * 24;
                    s16 worldY = -((worldSectorY | inY) * 24);

                    TileReport("Drawing tile %d at %d,%d\n", tileID, worldX, worldY);
                    
                    float tileX = (float)((tileID & 0x1F) * 28);
                    float tileY = (float)(((tileID & 0x1E0) >> 5) * 28);

                    float xMult = (1.0f / 896.0f);
                    float yMult = (1.0f / 448.0f);

                    float coordX1 = xMult * (tileX + 2.0f);
                    float coordX2 = xMult * (tileX + 26.0f);
                    float coordY1 = yMult * (tileY + 2.0f);
                    float coordY2 = yMult * (tileY + 26.0f);


                    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
                    GXPosition2s16(worldX + 24, worldY - 24);
                    GXTexCoord2f32(coordX2, coordY2);
                    GXPosition2s16(worldX + 24, worldY);
                    GXTexCoord2f32(coordX2, coordY1);
                    GXPosition2s16(worldX, worldY);
                    GXTexCoord2f32(coordX1, coordY1);
                    GXPosition2s16(worldX, worldY - 24);
                    GXTexCoord2f32(coordX1, coordY2);
                    GXEnd();
                }
            }

            TileReport("Sector complete\n");
        }
    }

    //TileReport("Layer complete\n");
}
#include <lib/MSL/math.h>
void dWMMap_c::renderer_c::renderDoodadLayer(dKPLayer_s *layer) {
    for (int i = 0; i < layer->mDoodadNum; i++) {
        dKPDoodad_s *doodad = layer->mpDoodads[i];
        DoodadReport("Doodad @ %f,%f sized %f,%f with angle %f\n", doodad->x, doodad->y, doodad->width, doodad->height, doodad->angle);

        // Animate the doodad
        float effectiveX = doodad->mPos.x;
        float effectiveY = doodad->mPos.y;
        float effectiveWidth = doodad->mWidth, effectiveHeight = doodad->mHeight;
        float effectiveAngle = doodad->mAngle;
        int effectiveAlpha = layer->mAlpha;

        if (doodad->mAnimNum > 0) {
            for (int j = 0; j < doodad->mAnimNum; j++) {
                dKPDoodad_s::animation_s *anim = &doodad->mAnims[j];

                if (anim->mInitialDelay == 0) {
                    u32 baseTick = anim->mBaseTick;
                    if (baseTick == 0) {
                        anim->mBaseTick = baseTick = cCounter_c::m_gameFrame;
                    }

                    u32 elapsed = cCounter_c::m_gameFrame - baseTick;
                    if (anim->mIsReversed) {
                        elapsed = anim->mFrameNum - 1 - elapsed;
                    }
                    u32 elapsedAdjusted = elapsed;

                    if (elapsed >= anim->mFrameNum) {
                        if (elapsed >= (anim->mFrameNum + anim->mDelay)) {

                            // We've reached the end
                            switch (anim->mLoopType) {
                                // Stop here
                                case dKPDoodad_s::animation_s::CONTIGUOUS:
                                    elapsed = anim->mFrameNum - 1;
                                    break;

                                // Start over
                                case dKPDoodad_s::animation_s::LOOP:
                                    elapsed = 0;
                                    anim->mBaseTick = cCounter_c::m_gameFrame;
                                    break;

                                // Change direction
                                case dKPDoodad_s::animation_s::REVERSE_LOOP:
                                    anim->mIsReversed = !anim->mIsReversed;
                                    elapsed = (anim->mIsReversed) ? (anim->mFrameNum - 1) : 0;
                                    anim->mBaseTick = cCounter_c::m_gameFrame;
                                    break;
                            }
                            elapsedAdjusted = elapsed;
                        } else {
                            elapsedAdjusted = anim->mFrameNum;
                        }
                    }

                    // now calculate the thing
                    float progress = elapsedAdjusted / (float)anim->mFrameNum;
                    // float progress = elapsed / (float)anim->frameCount;
                    float value;

                    switch (anim->mCurveType) {
                        case dKPDoodad_s::animation_s::LINEAR:
                            value = progress;
                            break;
                        case dKPDoodad_s::animation_s::SIN:
                            value = (sin(((progress * M_PI * 2)) - M_PI_2) + 1) / 2;
                            break;
                        case dKPDoodad_s::animation_s::COS:
                            value = (cos(((progress * M_PI * 2)) - M_PI_2) + 1) / 2;
                            break;
                    }

                    float delta = anim->mEndValue - anim->mStartValue;
                    float frame;

                    // Note: We removed the ceil() call here if mIsReversed
                    // This fixes anims being choopy on every other loop
                    frame = anim->mStartValue + (delta * value);

                    float scaleYMod;

                    // Apply the animation
                    switch (anim->mAnimType) {
                        case dKPDoodad_s::animation_s::X_POS:
                            effectiveX += frame;
                            break;
                        case dKPDoodad_s::animation_s::Y_POS:
                            effectiveY += frame;
                            break;
                        case dKPDoodad_s::animation_s::ANGLE:
                            effectiveAngle += frame;
                            break;
                        case dKPDoodad_s::animation_s::X_SCALE:
                            effectiveWidth = (effectiveWidth * frame / 100.0);
                            break;
                        case dKPDoodad_s::animation_s::Y_SCALE:
                            effectiveHeight = (effectiveHeight * frame / 100.0);

                            scaleYMod = doodad->mHeight - effectiveHeight;
                            effectiveY += scaleYMod;
                            break;
                        case dKPDoodad_s::animation_s::OPACITY:
                            effectiveAlpha = (effectiveAlpha * (frame * 2.55f)) / 255;
                            break;
                    }
                } else { 
                    anim->mInitialDelay -= 1;
                }
            }
        }

        float halfW = effectiveWidth * 0.5f, halfH = effectiveHeight * 0.5f;

        Mtx doodadMtx;
        PSMTXTransApply(mRenderMtx, doodadMtx, effectiveX + halfW, -effectiveY - halfH, 0);

        if (effectiveAngle != 0) {
            Mtx rotMtx;
            PSMTXRotRad(rotMtx, 'z', DEGREE_TO_RAD(-effectiveAngle));
            PSMTXConcat(doodadMtx, rotMtx, doodadMtx);
        }

        GXColor tevColor0 = {255, 255, 255, u8(effectiveAlpha)};
        GXSetTevColor(GX_TEVREG0, tevColor0);

        loadCamera(doodadMtx);
        loadTexture(doodad->mpTexObj);

        GXBegin(GX_QUADS, GX_VTXFMT1, 4);
        GXPosition2f32(halfW, -halfH);
        GXTexCoord2u8(255, 255);
        GXPosition2f32(halfW, halfH);
        GXTexCoord2u8(255, 0);
        GXPosition2f32(-halfW, halfH);
        GXTexCoord2u8(0, 0);
        GXPosition2f32(-halfW, -halfH);
        GXTexCoord2u8(0, 255);
        GXEnd();
    }
}

void dWMMap_c::renderPathLayer(dKPLayer_s *layer) {
    for (int i = 0; i < layer->mNodeNum; i++) {
        dKPNode_s *node = layer->mpNodes[i];

        if (node->mNodeType == dKPNode_s::LEVEL) {
            // Skip rendering 80-XX nodes (used on Yoshi's Island for the ending scene)
            if (node->mLevelNo[0] == 80) {
                continue;
            }

            mAng3_c angle(0x4000, 0x8000, 0x6000);
            PSMTXTrans(node->mpExtra->mMatrix, node->mPosX, -node->mPosY + 4.0f, 498.0f);
            node->mpExtra->mMatrix.ZXYrotM(angle.y, angle.x, angle.z);

            node->mpExtra->mModel.setLocalMtx(&node->mpExtra->mMatrix);
            node->mpExtra->mModel.setScale(0.8f, 0.8f, 0.8f);
            node->mpExtra->mModel.calc(false);

            node->mpExtra->mModel.entry();
        }
    }
}


void dWMMap_c::renderer_c::endRendering() {
}

void dWMMap_c::renderer_c::loadTexture(GXTexObj *obj) {
    if (mpCurrTexture == obj) {
        return;
    }

    GXLoadTexObj(obj, GX_TEXMAP0);
    mpCurrTexture = obj;
}

void dWMMap_c::renderer_c::loadCamera() {
    GXLoadPosMtxImm(mRenderMtx, GX_PNMTX0);
}

void dWMMap_c::renderer_c::loadCamera(Mtx m) {
    GXLoadPosMtxImm(m, GX_PNMTX0);
}



void dWMMap_c::doEffects() {
    int mapID = dScKoopatlas_c::m_instance->mCurrMapID;
    const mAng3_c effAngle(0x1800, 0, 0);

    // Effects for Newer Falling Leaf
    /*if (mapID == 0) {
        // Torches
        static const mVec3_c sc_torchPos[6] = {
            {5122.0f, -5750.0f, 7000.0f},
            {4980.0f, -5700.0f, 7000.0f},
            {5035.0f, -5674.0f, 7000.0f},
            {5110.0f, -5674.0f, 7000.0f},
            {4980.0f, -5510.0f, 7000.0f},
            {5144.0f, -5474.0f, 7000.0f},
        };

        const mVec3_c reallyBigScale = {1.6f, 1.6f, 1.6f};
        const mVec3_c bigScale = {1.2f, 1.2f, 1.2f};
        const mVec3_c smallScale = {0.75f, 0.75f, 0.75f};

        for (int i = 0; i < 6; i++) {
            const mVec3_c *effScale = &smallScale;
            if (i == 1) {
                effScale = &bigScale;
            } else if (i == 3 || i == 5) {
                effScale = &reallyBigScale;
            }

            mEffects[i].createEffect("Wm_cs_torch", 0, &sc_torchPos[i], &effAngle, effScale);
        }

        // Mountain Snow
        const mVec3_c effPos(5500.0f, -5050.0f, 7000.0f};
        mEffects[6].createEffect("Wm_cs_snow_b", 0, &effPos, &effAngle, 0);
    }*/

    // Fullmap
    if (mapID == 1) {
        // Torches
        static const f32 sc_torchPos[6][3] = {
            {8402.0f, -5528.0f, 7000.0f}, // Big Tower
            {8444.0f, -5524.0f, 7000.0f}, // Tower
            {8358.0f, -5524.0f, 7000.0f}, // Tower
            {8420.0f, -5534.0f, 7000.0f}, // Tower
            {8380.0f, -5534.0f, 7000.0f}, // Tower
            {7804.0f, -5064.0f, 7000.0f}, // Castle
        };

        const mVec3_c reallyBigScale(1.6f, 1.6f, 1.6f);
        const mVec3_c bigScale(1.2f, 1.2f, 1.2f);
        const mVec3_c smallScale(0.25f, 0.25f, 0.25f);

        for (int i = 0; i < 6; i++) {
            const mVec3_c *effScale = &smallScale;
            if (i == 0) {
                effScale = &bigScale;
            } else if (i == 5) {
                effScale = &reallyBigScale;
            }

            mVec3_c effPos(sc_torchPos[i]);
            mEffects[i].createEffect("Wm_cs_torch", 0, &effPos, &effAngle, effScale);
        }

        // Mountain Snow
        const mVec3_c effPos(6000.0f, -5250.0f, 7000.0f);
        mEffects[6].createEffect("Wm_cs_snow_b", 0, &effPos, &effAngle, 0);
    }

    // Freezeflame Volcano
    if (mapID == 4) {
        const mVec3_c effPos(2200.0f, -2000.0f, 7000.0f);
        mEffects[0].createEffect("Wm_cs_firespark", 0, &effPos, &effAngle, 0);
    }

    // Koopa Planet
    if (mapID == 6) {
        const mVec3_c effPos(2200.0f, -2000.0f, 7000.0f);
        mEffects[0].createEffect("Wm_cs_firespark", 0, &effPos, &effAngle, 0);
    }

    // Koopa Core
    if (mapID == 7) {
        // Main area
        const mVec3_c effPos(2500.0f, -2900.0f, 7000.0f);
        mEffects[0].createEffect("Wm_cs_firespark", 0, &effPos, &effAngle, 0);

        // Castle area
        const mVec3_c effPos2(4500.0f, -3800.0f, 7000.0f);
        mEffects[1].createEffect("Wm_cs_firespark", 0, &effPos2, &effAngle, 0);

        // Challenge House area
        const mVec3_c effPos3(2500.0f, -5500.0f, 7000.0f);
        mEffects[2].createEffect("Wm_cs_firespark", 0, &effPos2, &effAngle, 0);
    }

    // Mountain Backside
    if (mapID == 3) {
        mVec3_c effPos(3930.0f, -2700.0f, 7000.0f);
        mEffects[0].createEffect("Wm_cs_snow_a", 0, &effPos, &effAngle, 0);
        effPos.y -= 700.0f;
        mEffects[1].createEffect("Wm_cs_snow_a", 0, &effPos, &effAngle, 0);
    }
}


void dWMMap_c::spinLaunchStar() {
    nw4r::g3d::ResFile lsRes(dResMng_c::m_instance->getRes("StarRing", "g3d/StarRing.brres"));
    nw4r::g3d::ResAnmChr lsAnm = lsRes.GetResAnmChr("StarRing_shot");
    mLaunchStarAnmChr.setAnm(mLaunchStarModel, lsAnm, m3d::FORWARD_LOOP);
    mLaunchStarModel.setAnm(mLaunchStarAnmChr);
}
#endif
