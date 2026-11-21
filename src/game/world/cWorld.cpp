// cWorld: the world object that a level file is loaded into (terrain grid, water, the engine's pools), and the default
// pool sizes (sWorldFreeListSizes).
#include "game/cWorld.h"
#include "game/cSkydome.h"
#include "game/cWorldFreeListSizeLoader.h"
#include "game/gamefile_calls.h"
#include "game/cProbeHit.h"
#include "game/cLog.h"
#include "game/cCollisionMesh.h"
#include "game/sHeapArena.h"
#include "game/cCompoundFileLoader.h"
#include "game/cGameFile.h"
#include "game/cAnimJoint.h"
#include "game/cAnimatedModel.h"
#include "game/cBatchArrayPool.h"
#include "game/cBezierDecal.h"
#include "game/cBlendNode.h"
#include "game/cFWAnimJoint.h"
#include "game/cFlatDecal.h"
#include "game/cJoint.h"
#include "game/cModelInstance.h"
#include "game/cNodeHierarchy.h"
#include "game/cShoreGrids.h"
#include "game/cWorldChunk.h"
#include "game/terrainParticleCell.h"
#include "game/terrainParticleGrid.h"
#include "game/cHardwarePad.h"

inline sWorldCellRect::sWorldCellRect() : mMinX(0), mMaxX(0), mMinZ(0), mMaxZ(0) {}
inline sWorldCellRectList::sWorldCellRectList() : mCount(0) {}

extern "C" {
void* memset(void* dst, int value, unsigned long size);
void* memcpy(void* dst, const void* src, unsigned long size);
}

extern cLog* gActiveLog;              // active log
extern s32 gCurrentMemoryFrame;                        // heap of the level being set up
extern s32 gWorldChunkElementSize;                        // terrain bytes of the loaded level
extern sWorldFreeListSizes gDefaultWorldFreeListSizes;        // default pool sizes
extern u8 gShoreGrids[];                       // the shore data (cShoreGrids)
extern f32 gFlatSurfaceNormalY;                        // defined below: cosine of the steepest slope that still counts as flat
extern const f32 kHeightSampleSpacing;                  // 16 / 3: distance between the heights sampled in a cell

sWorldFreeListSizes::sWorldFreeListSizes() {
    mObjectBytes = 0x300000;
    numQuadtreeNodes = 1024;
    numQuadtreeObjLists = 1024;
    numBezierDecals = 1000;
    numDecals = 500;
    numNodeHierarchies = 200;
    numPolynodes = 10000;
    numShadowVolumes = 200;
    numObjInstances = 4000;
    numJoints = 10000;
    numJointAnims = 3000;
    numBanJoints = 3000;
    numAnimationBlends = 500;
    numMaxTerrainMaterials = 200;
    numObjAnimInstances = 150;
    numParticleGrids = 24;
    numParticleCells = 96;
    numMaxTroopVoiceMessageQueueItems = 100;
}

void* cWorld::operator new(u32) {
    return heapAlloc(sizeof(cWorld), 1, 10);
}

void cWorld::operator delete(void* p) {
    heapReleaseNoop(p, sizeof(cWorld), 1, 10);
}

void cWorld::loadChunks(int file, int flag, u32 variant, const sWorldFreeListSizes* sizes, f32) {
    u32 gpnf[19];
    u32 terrainRecord[4];
    u32 waterRecord[4];
    cChunkHeader header;
    f32 heightRange[2];
    int reader;
    mFile = file;
    mVariant = flag;
    bool done = false;
    void* waterMesh = 0;
    if (mState == 0) {
        mCellsToRelease = 0;
        mParticleCellsToRelease = 0;
        mObjectBytes = sizes->mObjectBytes;
        if (variant == 0) {
            patchSystemInit();
        }
        worldChunkCreateFreelist(sizes->mObjectBytes);
        mTree1.createLevels();
        mTree0.createLevels();
        mTree2.createLevels();
        quadtreeCreateNodesFreelist(sizes->numQuadtreeNodes);
        quadtreeCreateObjectListsFreelist(sizes->numQuadtreeObjLists);
        jointCreateFreelist(sizes->numJoints);
        animJointCreateFreelist(sizes->numJointAnims);
        fwAnimJointCreateFreelist(sizes->numBanJoints);
        blendNodeCreateFreelists(sizes->numAnimationBlends, sizes->numAnimationBlends, sizes->numAnimationBlends,
                    sizes->numAnimationBlends, sizes->numAnimationBlends);
        objectInstanceCreateFreelist(sizes->numObjInstances);
        objectAnimInstanceCreateFreelist(sizes->numObjAnimInstances);
        polynodeCreateFreelist(sizes->numPolynodes);
        nodeHierarchyCreateFreelist(sizes->numNodeHierarchies);
        bezierDecalsInit(sizes->numBezierDecals);
        decalCreateFreelist(sizes->numDecals);
        particleGridCreateFreelist(sizes->numParticleGrids);
        particleCellCreateFreelist(sizes->numParticleCells);
        memset(terrainRecord, 0, sizeof(terrainRecord));
        memset(waterRecord, 0, sizeof(waterRecord));
        mCellRecordBytes = 0;
        mChunkPosition = 0;
        mKnhcPosition = 0;
        mpTerrain = 0;
        mLoadedCellCount = 0;
        mPendingReadCount = 0;
        mFailedReadCount = 0;
        mMaterialCount = 0;
        mNumMaterials = 0;
        mMaxMaterials = 0;
        mSuspended = 1;
        mTerrainBytes = 0x400000;
    }
    seekGameFile(mFile, 0);
    while (!done) {
        reader = mFile;
        gameFileReadChunkHeader(&reader, &header);
        switch (header.mTag) {
        case 'TERR': {
            gameFileReadSwap4Words(mFile, terrainRecord, header.mSize);
            mCellRecordBytes = ((terrainRecord[2] - 1) << 10) + 0xB40;
            gWorldChunkElementSize = mCellRecordBytes;
            u16 numMaterials = terrainRecord[3];
            mNumMaterials = numMaterials;
            if (sizes->numMaxTerrainMaterials > numMaterials) {
                mMaxMaterials = sizes->numMaxTerrainMaterials;
            } else {
                mMaxMaterials = numMaterials;
            }
            mMaterialCount = 0;
            break;
        }
        case 'CHNK':
            loadTerrain(mFile, &header);
            break;
        case 'CMAP': {
            void* data = heapAlloc(header.mSize, 1, 10);
            mpCmap = data;
            readGameFile(mFile, data, header.mSize);
            break;
        }
        case 'UWCT': {
            void* data = heapAlloc(header.mSize, 1, 10);
            mpUwct = data;
            readGameFile(mFile, data, header.mSize);
            break;
        }
        case 'GPNF':
            readGameFile(mFile, gpnf, header.mSize);
            gpnfSetRecord(gpnf);
            break;
        case 'KNHC':
            mKnhcPosition = getGameFilePosition(mFile);
            seekGameFileBy(mFile, header.mSize);
            break;
        case 'COLM':
            mpCollision = new cCollisionMesh;
            if (!mpCollision->load(mFile)) {
                mpCollision->release();
                delete mpCollision;
                mpCollision = 0;
            }
            break;
        case 'MATL':
            worldReadMaterials(this, mFile, &header);
            break;
        case 'WTRH':
            gameFileReadSwap4WordsWTRH(mFile, waterRecord, header.mSize);
            break;
        case 'WTRM':
            if (waterRecord[0] == variant) {
                if (waterRecord[2] * 2) {
                    waterMesh = arenaPushBlock('WTRM', waterRecord[2] * 2, 10);
                }
                worldReadTextureRequestSprites(this, mFile, &header, waterMesh, waterRecord[2]);
            } else {
                seekGameFileBy(mFile, header.mSize);
            }
            break;
        case 'WTRC':
            seekGameFileBy(mFile, header.mSize);
            break;
        case 'WTRP':
            if (waterRecord[0] == variant && header.mSize != 0) {
                void* data = arenaPushBlock('WTRP', header.mSize, 10);
                if (data) {
                    readGameFile(mFile, data, header.mSize);
                    arenaPopBlock('WTRP', 10);
                } else {
                    seekGameFileBy(mFile, header.mSize);
                }
            } else {
                seekGameFileBy(mFile, header.mSize);
            }
            break;
        case 'SHOR':
            mpShore = heapAlloc(header.mSize, 1, 10);
            mShoreBytes = header.mSize;
            readGameFile(mFile, mpShore, header.mSize);
            shoreSetChunkData(gShoreGrids, mpShore);
            break;
        default:
            seekGameFileBy(mFile, header.mSize);
            break;
        }
        u32 size = getGameFileSize(mFile);
        if (getGameFilePosition(mFile) >= size) {
            done = true;
        }
    }
    if (waterMesh) {
        arenaPopBlock('WTRM', 10);
    }
    if (mpUwct) {
        mSeabedHeight = 0.0625f * (f32) * (u16*)mpUwct;
        mInvWaterDepth = 1.0f / (mWaterHeight - mSeabedHeight);
    }
    if (mState == 0) {
        mTree1.clearViewRects();
        mTree0.clearViewRects();
        mTree2.clearViewRects();
        mbAllCellsLoaded = 0;
        heightRange[0] = 100.0f;
        heightRange[1] = 200.0f;
        setHeightRange(heightRange);
        mPatchDrawState = 0;
    }
    mState = 2;
}

void cWorld::init(const sWorldFreeListSizes* sizes) {
    u32 terrainRecord[4];
    u32 waterRecord[4];
    f32 heightRange[2];
    mCellsToRelease = 0;
    mParticleCellsToRelease = 0;
    mObjectBytes = sizes->mObjectBytes;
    patchSystemInit();
    worldChunkCreateFreelist(sizes->mObjectBytes);
    mTree0.createLevels();
    mTree1.createLevels();
    mTree2.createLevels();
    quadtreeCreateNodesFreelist(sizes->numQuadtreeNodes);
    quadtreeCreateObjectListsFreelist(sizes->numQuadtreeObjLists);
    jointCreateFreelist(sizes->numJoints);
    animJointCreateFreelist(sizes->numJointAnims);
    fwAnimJointCreateFreelist(sizes->numBanJoints);
    blendNodeCreateFreelists(sizes->numAnimationBlends, sizes->numAnimationBlends, sizes->numAnimationBlends,
                sizes->numAnimationBlends, sizes->numAnimationBlends);
    objectInstanceCreateFreelist(sizes->numObjInstances);
    objectAnimInstanceCreateFreelist(sizes->numObjAnimInstances);
    polynodeCreateFreelist(sizes->numPolynodes);
    nodeHierarchyCreateFreelist(sizes->numNodeHierarchies);
    bezierDecalsInit(sizes->numBezierDecals);
    decalCreateFreelist(sizes->numDecals);
    particleGridCreateFreelist(sizes->numParticleGrids);
    particleCellCreateFreelist(sizes->numParticleCells);
    memset(terrainRecord, 0, sizeof(terrainRecord));
    memset(waterRecord, 0, sizeof(waterRecord));
    mCellRecordBytes = 0;
    mChunkPosition = 0;
    mKnhcPosition = 0;
    mpTerrain = 0;
    mLoadedCellCount = 0;
    mPendingReadCount = 0;
    mFailedReadCount = 0;
    mMaterialCount = 0;
    mNumMaterials = 0;
    mMaxMaterials = 0;
    mSuspended = 1;
    mTerrainBytes = 0x400000;
    mTree0.clearViewRects();
    mTree1.clearViewRects();
    mTree2.clearViewRects();
    mbAllCellsLoaded = 0;
    heightRange[0] = 100.0f;
    heightRange[1] = 200.0f;
    setHeightRange(heightRange);
    mState = 1;
    mPatchDrawState = 0;
}

void cWorld::setQuadtreeRadii(f32 small, f32 medium) {
    treeLevelSetRange(&mTree0.mLevel[0], 0.0f, small);
    treeLevelSetRange(&mTree1.mLevel[0], 0.0f, small);
    treeLevelSetRange(&mTree2.mLevel[0], 0.0f, small);
    treeLevelSetRange(&mTree0.mLevel[1], small, medium);
    treeLevelSetRange(&mTree1.mLevel[1], small, medium);
    treeLevelSetRange(&mTree2.mLevel[1], small, medium);
    treeLevelSetRange(&mTree0.mLevel[2], medium, 10000.0f);
    treeLevelSetRange(&mTree1.mLevel[2], medium, 10000.0f);
    treeLevelSetRange(&mTree2.mLevel[2], medium, 10000.0f);
}

void cWorld::setHeightRange(const f32* range) {
    f32 scale = 1.0f / (range[1] - range[0]);
    mHeightScale = scale;
    mHeightBias = -range[0] * scale;
    mOriginX = 0.0f;
    mOriginZ = 0.0f;
}

void cWorld::setWaterDefaults() {
    mSeabedHeight = 34.0f;
    mWaterLevel = 42.5f;
    mWaterHeight = 42.5f;
    mInvWaterDepth = 1.0f / (mWaterHeight - mSeabedHeight);
    mSwellPeriod = 0.01f;
    mSwellAmplitude = 0.3f;
    mWaterOpacity = 0.7f;
    mWaterUVScale = 0.05f;
    mWaterBumpHeight = 128.0f;
    mFresnelBias = 0.0f;
    mFresnelScale = 1.0f;
    mReflectionLodBias = 1.0f;
    mReflectionScale[0] = 0.5f;
    mReflectionScale[1] = 0.5f;
    mReflectionScale[2] = 0.5f;
    mReflectionScale[3] = 0.5f;
    mReflectionVisible[0] = 1;
    mReflectionVisible[1] = 1;
    mReflectionVisible[2] = 1;
    mReflectionVisible[3] = 1;
    mDistortionUVScale = 0.05f;
    mSubDistortionScale = 0.05f;
    mpShore = 0;
    mShorelinePasses = 0;
    mShorelineTexture = 0;
    mShorelineOpacity = 0.7f;
    mShorelineDepthScale = 16.0f;
    mShoreOscillationScale = 0.025f;
    mShoreOscillationSpeed = 0.01f;
    mShoreUScaler = 0.125f;
    mShoreUScrollSpeed = 0.0f;
    mShoreViewDistanceScaler = 1.0f;
    mShoreMinOscillationSize = 0.0f;
    mShoreSlideUpLand = 0.2f;
    mWaterRender = 1;
}

cWorld::cWorld(const sWorldFreeListSizes* sizes) {
    mbMissionRunning = 0;
    mState = 0;
    mpMaterials = 0;
    init(sizes);
    mpModel = 0;
    mpCollision = 0;
    mpCmap = 0;
    mpUwct = 0;
    mCellRecordBytes = 0;
    mpTerrain = 0;
    mLoadedCellCount = 0;
    mPendingReadCount = 0;
    mFailedReadCount = 0;
    mCellsToRelease = 0;
    mParticleCellsToRelease = 0;
    mMaterialCount = 0;
    mNumMaterials = 0;
    mMaxMaterials = 0;
    mSuspended = 1;
    mTerrainBytes = 0x400000;
    mSphericalSkyMap = 0;
    mSwellPhase = 0.0f;
    setWaterDefaults();
    shoreInit();
    gWorldInstance = this;
}

bool cWorld::updateModel(void* arg) {
    mpModel->attachResource(arg, 0);
    return mpModel != 0;
}

void cWorld::load(const char* directory, const char* file, const char* modelDirectory, const char* modelFile, const char*, int flag,
                  int variant, f32 mipBias) {
    loadChunks(openGameFile(directory, file, 1), flag, variant, &gDefaultWorldFreeListSizes, mipBias);
    closeGameFile(mFile);
    mFile = openGameFile(directory, file, 1);
    mpModel = 0;
    if (modelDirectory && modelFile && *modelDirectory && *modelFile) {
        mpModel = modelFileLoad(modelDirectory, modelFile);
    } else {
        mpModel = objectCreateFromResource(0, 0);
    }
}

cWorld::~cWorld() {
    worldReleaseAllCells(this);
    worldDrainAndReleaseCellReads(this);
    if (mpModel) {
        delete mpModel;
        mpModel = 0;
    }
    if (mpMaterials) {
        heapReleaseNoop(mpMaterials, mMaxMaterials * 2, 1, 10);
        mpMaterials = 0;
        mMaterialCount = 0;
        mMaxMaterials = 0;
        mNumMaterials = 0;
    }
    if (mpCmap) {
        heapReleaseNoop(mpCmap, 0x4000, 1, 10);
        mpCmap = 0;
    }
    if (mpUwct) {
        heapReleaseNoop(mpUwct, mCellRecordBytes, 1, 10);
        mpUwct = 0;
    }
    if (mpShore) {
        heapReleaseNoop(mpShore, mShoreBytes, 1, 10);
        mpShore = 0;
    }
    if (mpCollision) {
        delete mpCollision;
        mpCollision = 0;
    }
    mTree0.deleteLevels();
    mTree1.deleteLevels();
    mTree2.deleteLevels();
    drawQueueReset();
    objectAnimInstanceDestroyFreelist();
    decalDeleteAll();
    objectChainShutdown();
    nodeHierarchyDeleteAll();
    polynodeDeleteAll();
    objectInstanceDestroyFreelist();
    jointDestroyFreelist();
    animJointDestroyFreelist();
    fwAnimJointDestroyFreelist();
    blendNodeDestroyFreelists();
    quadtreeObjectListsDeleteAll();
    quadtreeNodesDeleteAll();
    batchArenaReset();
    worldChunkDestroyFreelist();
    particleGridDestroyFreelist();
    particleCellDestroyFreelist();
    patchSystemShutDown();
    cWorldCell* cells = &mCells[0][0];
    for (int i = 0; i < 64 * 64; i++) {
        cells[i].mpData = 0;
    }
    closeGameFile(mFile);
    mParticleCellsToRelease = 0;
    mCellsToRelease = 0;
    shoreReleaseResources();
    gWorldInstance = 0;
}

u32 cWorld::getTerrainBytes() {
    return mTerrainBytes;
}

void cWorld::setTerrainBytes(u32 bytes) {
    mTerrainBytes = bytes;
}

void cWorld::loadTerrain(int file, const cChunkHeader* header) {
    mChunkPosition = getGameFilePosition(file);
    if (header->mSize > getTerrainBytes()) {
        gActiveLog->print("Terrain is too big, see korma output");
    }
    u32 size = header->mSize;
    heapAlignTop(0x20, gCurrentMemoryFrame, 4);
    mpTerrain = heapAlloc((size + 0x3F) & ~0x3F, gCurrentMemoryFrame, 4);
    if (mpTerrain) {
        char* buffer = (char*)(((u32)arenaPushBlock('TEMP', 0x8020, 10) + 0x1F) & ~0x1F);
        int remaining = header->mSize;
        char* destination = (char*)mpTerrain;
        while (remaining > 0) {
            u32 chunk = remaining < 0x8000u ? remaining : 0x8000;
            readGameFile(file, buffer, chunk);
            memcpy(destination, buffer, chunk);
            remaining -= chunk;
            destination += chunk;
        }
        arenaPopBlock('TEMP', 10);
    } else {
        seekGameFileBy(file, header->mSize);
    }
}

inline cWorldCell* cWorld::getCell(int x, int y) {
    return &mCells[y][x];
}

inline cWorldChunk* cWorld::getChunk(int x, int y) {
    return (cWorldChunk*)getCell(x, y)->mpData;
}

// the coordinates are read at each use (cse_read_order_result_first: the chunk, x, y, the row, x * 0x28, left)
void cWorld::linkCell(const u8* cell) {
    cWorldChunk* left = 0;
    cWorldChunk* right = 0;
    cWorldChunk* up = 0;
    cWorldChunk* down = 0;
    cWorldChunk* center = getChunk(cell[0], cell[1]);
    if (cell[0]) {
        left = getChunk(cell[0] - 1, cell[1]);
    }
    if (cell[0] < 63) {
        right = getChunk(cell[0] + 1, cell[1]);
    }
    if (cell[1]) {
        up = getChunk(cell[0], cell[1] - 1);
    }
    if (cell[1] < 63) {
        down = getChunk(cell[0], cell[1] + 1);
    }
    worldChunkMergePatchEdges(center, left, right, up, down);
}

bool cWorld::sampleHeights(const f32* corner, f32* heights, int* kinds) {
    int n = 0;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++, n++) {
            f32 position[2];
            position[0] = corner[0] + i * kHeightSampleSpacing;
            position[1] = corner[1] + j * kHeightSampleSpacing;
            cProbeHit hit(3);
            worldProbeTerrainAt(this, position, &hit);
            bool found = hit.mPosition.y > -1.0f;
            if (!found) {
                return false;
            }
            heights[n] = hit.mPosition.y;
            if ((hit.mFlags & 2) && hit.mNormal.y < gFlatSurfaceNormalY) {
                kinds[n] = 3;
            } else {
                kinds[n] = 1;
            }
        }
    }
    return true;
}

// (the defaults the loader falls back on)
sWorldFreeListSizes gDefaultWorldFreeListSizes;

f32 gFlatSurfaceNormalY = 0.866f;
