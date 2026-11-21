// A cluster of scenery pieces placed in a level, drawn and hit-tested as one world object.
#ifndef GAME_CSCENERYCLUSTER_H
#define GAME_CSCENERYCLUSTER_H

#include "game/cWorldObject.h"
#include "game/cObjectCreateArgs.h"
#include "game/sGroundColour.h"

struct sContactNode;

class cTypeList;
class cKeptDecal;
class sSceneryClusterBase;
struct sSceneryPiece;
struct sSphere;
struct sSegment;
struct sMatrix;
class cModelInstance;

class cSceneryCluster : public cWorldObject {
public:
    REFLECT_DECLARE(cSceneryCluster)

    cSceneryCluster();
    virtual ~cSceneryCluster();
    virtual void onPropertyChanged(const cFxString&, int);
    virtual void onLevelLoaded();                      // then files the cluster in the list when mBase's CollideType has its top bit
    virtual void draw();
    virtual int onUpdate();
    virtual int getDrawKey();                       // a type mask
    virtual int getUpdateKey();                       // a type mask
    virtual bool touchesSphere(const sSphere*, const sVector4* hit);
    virtual bool hitsSegment(const sSegment*, const void*, bool, sVector4*);
    virtual bool isIndestructible();                      // also cRenderableInterface's slotB6
    virtual s8 getSurfaceType();                // mBase->mSurfaceType
    virtual u16 getMaxHealth();                 // mBase->MaxHealth; 0 without a base
    virtual int countBrokenPieces();                      // returns 0
    virtual void rebuildPieces();                     // frees the pieces and builds them again

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

    void beginBuild();                          // empty
    void buildPieces();
    void destroyPieces();
    void removePieceNode(sSceneryPiece* piece);
    void freeShadows();
    u16 layoutScattered(u32 rectangle);
    u16 layoutAlongLine();
    bool placePieces();
    void findCentre(sVector4* centre);
    void recentre();
    void freeModels();
    cAnimatedModel* buildMergedModel();
    cAnimatedModel* createModel();
    f32 pieceRadius(int index);
    bool changeLevel(u32 level, u32 previous);
    void hideShadows();
    void updateShadows();
    bool drawPiece(sSceneryPiece* piece, const sVector4* position, const sVector4* sphere);
    u8 cameraFadeAlpha(const sVector4* sphere);
    void resetDrawState();                      // the default draw state

    // reflected: Seed and mBase; the others are set by the constructor
  u8 pad_84[4];
  sVector4 mBoundingSphere;                 // gOrigin
  u16 mBrokenCount;
  u16 mBuiltPieceCount;
  u16 mPlacedCount;
  u16 Seed;
    f32 mIntactFraction;
    f32 mHeightMax;
    f32 mHeightMin;
    u8 mLevel;
    u8 pad_AD;
    u16 mPieceCount;
    sSceneryPiece* mpPieces;
    u8 mMaxLod;
    u8 mBuildState;
    u8 pad_B6[2];
    f32 mMaxJointRadius;
    u8 mbShadowsShown;
    u8 pad_BD[3];
    sGroundColour mColour;           // the default light colour kColourByteGrey at first, then the ground's
    u8 mbCrushed;
    u8 pad_C5[3];
    sSceneryClusterBase* mBase;      // reflected "mBase"
    cKeptDecal** mpShadows;              // the shadow decals: one, or one per piece with mBase->mShadowPerNode
    u8 mFadeAlpha[3];                    // 0xFF each
    u8 pad_D3[5];
};

extern "C" cSceneryCluster* __dt__15cSceneryClusterFv(cSceneryCluster* self, int deleteFlag);    // the destructor with its delete flag

void drawPieceJoint(sContactNode* joint, cSceneryCluster* cluster);
void setPieceFade(sSceneryPiece* piece, f32 bias, f32 maximum);

#endif
