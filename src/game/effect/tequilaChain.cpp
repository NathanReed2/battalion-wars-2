// The chain of definitions the particle engine loads by name (sorted, case-insensitive) and the
// constructors of the definition classes.
#include "game/tequila.h"
#include "game/cParticleInterface.h"
#include "game/sVector4.h"
#include "game/cTequilaModifier.h"
#include "game/cTequilaSelector.h"
#include "game/cTequilaFunction.h"
#include "game/cTequilaMesh.h"
#include "game/cTequilaFrameOfReference.h"
#include "game/cTequilaCommand.h"
#include "game/cTequilaPomPom.h"
#include "game/cTequilaSimpleSprite.h"
#include "game/cTequilaEmitter.h"
#include "game/cTequilaColourRange.h"
#include "game/cTequilaTimeline.h"
#include "game/cTequilaShape.h"
#include "game/cTequilaTrail.h"
#include "game/cTequilaMover.h"
#include "game/cTequilaProcMesh.h"
#include "game/sTequilaParam.h"
#include "game/tequilaFile.h"
#include "game/cTequilaTextFile.h"
#include "game/sTequilaReader.h"
#include "game/kuju_ps.h"
#include "game/tequilaChain.h"

extern "C" {
int stricmp(const char* a, const char* b);
char* strcpy(char* dst, const char* src);
char* strcat(char* dst, const char* src);
char* strncpy(char* dst, const char* src, unsigned long count);
int sprintf(char* dst, const char* format, ...);
}

extern cParticleInterface* gParticleInterface;

inline sTequilaReader::sTequilaReader(cTequilaTextFile* file) : mpFile(file), mFileState(file->getStreamSize()), mCount(0) {}

// the start of every definition constructor: the name, the chain links and the flags (kind 2); the vtable store follows in the
// derived constructor
inline cTequilaNode::cTequilaNode() {
    mFlags = 0;
    mpNext = 0;
    mpSetPrev = 0;
    mpSetNext = 0;
    mpIterNext = 0;
    mMarkFlags = 0;
    mLiveCount = 0;
    mpTail = 0;
    mpHead = 0;
    mpUpdateTail = 0;
    mSorted = 2;
    mMode = 0;
    mDrawFlags = 0;
    mName[0] = 0;
}

extern "C" {

void tequilaChainDeleteNodes(sTequilaNodeChain* list) {
    cTequilaNode* node;
    while ((node = list->mpHead) != 0) {
        cTequilaNode* next = node->mpNext;
        delete node;
        int count = list->mCount;
        list->mpHead = next;
        list->mCount = count - 1;
    }
}

int tequilaChainCountNodes(sTequilaNodeChain* list) {
    int count = 0;
    for (cTequilaNode* node = list->mpHead; node; node = node->mpNext) {
        count++;
    }
    return count;
}

cTequilaNode* tequilaChainCreateNode(sTequilaNodeChain* list, const char* name, int type, int) {
    if (tequilaChainFindNode(list, name)) {
        return 0;
    }
    cTequilaNode* node = 0;
    switch (type) {
    case 1:
        node = new cTequilaSimpleSprite;
        break;
    case 2:
        node = new cTequilaEmitter;
        break;
    case 3:
        node = new cTequilaModifier;
        break;
    case 4:
        node = new cTequilaSelector;
        break;
    case 5:
        node = new cTequilaColourRange;
        break;
    case 6:
        node = new cTequilaTimeline;
        break;
    case 7:
        node = new cTequilaShape;
        break;
    case 8:
        node = new cTequilaTrail;
        break;
    case 9:
        node = new cTequilaMover;
        break;
    case 10:
        node = new cTequilaFunction;
        break;
    case 11:
        node = new cTequilaMesh;
        break;
    case 12:
        node = new cTequilaFrameOfReference;
        break;
    case 13:
        node = new cTequilaProcMesh;
        break;
    case 14:
        node = new cTequilaCommand;
        break;
    case 15:
        node = new cTequilaPomPom;
        break;
    }
    strncpy(node->mName, name, 0x31);
    node->mName[0x31] = 0;
    tequilaChainInsertSorted(list, node);
    return node;
}

}

cTequilaSimpleSprite::cTequilaSimpleSprite() {
    mRadius.mfValue = 0.5f;
    mRadius.mpNode = 0;
    mTexUGenMin.mfValue = 0.0f;
    mTexUGenMin.mpNode = 0;
    mTexVGenMin.mfValue = 0.0f;
    mTexVGenMin.mpNode = 0;
    mTexUGenMax.mfValue = 1.0f;
    mTexUGenMax.mpNode = 0;
    mTexVGenMax.mfValue = 1.0f;
    mTexVGenMax.mpNode = 0;
    mpXImpulse = 0;
    mpYImpulse = 0;
    mfFinalRadius = 0.0f;
    mLife = 100;
    mfLifePct = 0.0f;
    mfGravityScalar = 0.0f;
    mpTexture = 0;
    mBounce = 0;
    mFadeCol = 1;
    mpModifier = 0;
    mpColourRange = 0;
    mBlendMode = 0;
    mTextureNumber = 0;
    mAxisAligned = 0;
    mfVelocityDamp = 1.0f;
    mLengthParam.mfValue = 1.0f;
    mLengthParam.mpNode = 0;
    m2D = 0;
    mPositionFromBottom = 0;
    mAnimType = 0;
    mEndFrame = 0;
    mfAnimSpeed = 1.0f;
    mTextureSize = 2;
    mRandomStartFrame = 0;
    mRotation.mfValue = 0.0f;
    mRotation.mpNode = 0;
    mVMin = 0.0f;
    mUMin = 0.0f;
    mVMax = 1.0f;
    mUMax = 1.0f;
    mfLODBias = 1.0f;
    mFadeLargeParticles = 1;
    mLength = -1.0f;
    mfWrappingBoxAlphaBand = 0.0f;
}

// The body sets every member in address order
cTequilaEmitter::cTequilaEmitter() {
    mEmitPerTurn.mfValue = 10.0f;
    mEmitPerTurn.mpNode = 0;
    mLife = 10;
    mpParticleDescriptor = 0;
    mInitialVelocityX.mfValue = 0.0f;
    mInitialVelocityX.mpNode = 0;
    mInitialVelocityY.mfValue = 0.0f;
    mInitialVelocityY.mpNode = 0;
    mInitialVelocityZ.mfValue = -0.1f;
    mInitialVelocityZ.mpNode = 0;
    mVelocityRandomness.mfValue = 0.1f;
    mVelocityRandomness.mpNode = 0;
    mTransmitLife = 0;
    mTransmitFoR = 0;
    mTransmitVelocity.mfValue = 0.0f;
    mTransmitVelocity.mpNode = 0;
    mInterpolatedEmission = 0;
    mTransmitFoRVelocity.mfValue = 0.0f;
    mTransmitFoRVelocity.mpNode = 0;
    mpShape = 0;
    mPassNumParticles = 0;
    mOutwardVelocity.mfValue = 0.0f;
    mOutwardVelocity.mpNode = 0;
    mpMover = 0;
    mfEmitPerMetre = -1.0f;
    mSnapToWater = 0;
}

cTequilaModifier::cTequilaModifier() {
}

cTequilaSelector::cTequilaSelector() {
    for (int i = 0; i < 4; i++) {
        mpChildren[i] = 0;
        mChildWeights[i] = 0;
    }
}

inline sTequilaTimelineEntry::sTequilaTimelineEntry() : mpNode(0), mTime(-1), mTransmitFoR(1) {
}

inline sTequilaColourKey::sTequilaColourKey() {
    mColour = -1;
    mUsed = 0;
}

// the ColourRange's key packing, inlined in the constructor: packs the key's four channels to bytes
// while none of them is driven by a node
static inline void updateColourKey(sTequilaColourKey& key) {
    if (key.mRed.mpNode || key.mGreen.mpNode || key.mBlue.mpNode || key.mAlpha.mpNode) {
        key.mUsed = 0;
    } else {
        f32 channels[4];
        channels[0] = key.mRed.mfValue;
        channels[1] = key.mGreen.mfValue;
        channels[2] = key.mBlue.mfValue;
        channels[3] = key.mAlpha.mfValue;
        psPackU8x4(&key.mColour, channels);
        key.mUsed = 1;
    }
}

static inline void setColourKey(sTequilaColourKey& key, f32 red, f32 green, f32 blue, f32 alpha) {
    key.mRed.mfValue = red;
    key.mRed.mpNode = 0;
    key.mGreen.mfValue = green;
    key.mGreen.mpNode = 0;
    key.mBlue.mfValue = blue;
    key.mBlue.mpNode = 0;
    key.mAlpha.mfValue = alpha;
    key.mAlpha.mpNode = 0;
    updateColourKey(key);
}

cTequilaColourRange::cTequilaColourRange() {
    mColourMode = 0;
    mConstantColour = -1;
    setColourKey(mKey0, 1.0f, 1.0f, 1.0f, 1.0f);
    setColourKey(mKey1, 0.0f, 0.0f, 0.0f, 1.0f);
    setColourKey(mKey2, 1.0f, 0.0f, 0.0f, 1.0f);
    mUseEnd = 1;
    mUseTransition = 0;
    mfTransitionPoint = 0.5f;
}

cTequilaTimeline::cTequilaTimeline() {
    mCount = 0;
}

cTequilaShape::cTequilaShape() {
    mType = 0;
    mRingAxis = 2;
    mHemisphere = 0;
    mNumParticles = 10;
    mRadius.mfValue = 1.0f;
    mRadius.mpNode = 0;
    mHollow = 1;
    mfRandomSX = 1.0f;
    mfRandomSY = 1.0f;
    mfRandomSZ = 1.0f;
    mPosX.mfValue = 0.0f;
    mPosX.mpNode = 0;
    mPosY.mfValue = 0.0f;
    mPosY.mpNode = 0;
    mPosZ.mfValue = 0.0f;
    mPosZ.mpNode = 0;
}

cTequilaTrail::cTequilaTrail() {
    mpTexture = 0;
    mBlendMode = 0;
    mNumPoints = 10;
    mfWidth = 1.0f;
    mfStartWidth = 0.0f;
    mpColourRange = 0;
    mfWiggleFactor = 0.0f;
    mfDisperseRate = 0.0f;
    mGravity = 0;
    mLife = -2;
    mTaperStart = 0;
    mWidthWithLife = 0;
    mType = 0;
    mpImpactSpawnee = 0;
    mTransmitFoR = 1;
    mFadePoint = 0;
    mUseSegmentLength = 0;
    mfSegmentLength = 10.0f;
    mfVStart = 0.0f;
    mfUStart = 0.0f;
    mfVEnd = 1.0f;
    mfUEnd = 1.0f;
    mManualWiggleEnabled = 0;
    mWiggleLength.mfValue = 0.0f;
    mWiggleLength.mpNode = 0;
    mYawLength.mfValue = 0.0f;
    mYawLength.mpNode = 0;
    mFlat = 0;
    mFadeTail = 1;
    mTrailTile = 0;
    mXFrameNum = 4;
    mXFrameStart = 0;
    mXFrameCount = 1;
    mYFrameNum = 4;
    mYFrameStart = 0;
    mYFrameCount = 1;
    mfAnimSpeed = 1.0f;
}

cTequilaMover::cTequilaMover() {
    mGravityPC.mfValue = 0.0f;
    mGravityPC.mpNode = 0;
    mMoverVelocityDamp.mfValue = 1.0f;
    mMoverVelocityDamp.mpNode = 0;
    mYaw.mfValue = 0.0f;
    mYaw.mpNode = 0;
    mPitch.mfValue = 0.0f;
    mPitch.mpNode = 0;
    mRoll.mfValue = 0.0f;
    mRoll.mpNode = 0;
    mPosX.mfValue = 0.0f;
    mPosX.mpNode = 0;
    mPosY.mfValue = 0.0f;
    mPosY.mpNode = 0;
    mPosZ.mfValue = 0.0f;
    mPosZ.mpNode = 0;
    mOrientationActive = 1;
    mPosActive = 0;
    mOrientationAdd = 0;
}

cTequilaFunction::cTequilaFunction() {
    mParamA.mfValue = 1.0f;
    mParamA.mpNode = 0;
    mParamB.mfValue = 1.0f;
    mParamB.mpNode = 0;
    mParamC.mfValue = 0.0f;
    mParamC.mpNode = 0;
    mParamD.mfValue = 0.0f;
    mParamD.mpNode = 0;
    mParamFunction = 1;
    mClip = 0;
}

cTequilaMesh::cTequilaMesh() {
    mpMesh = 0;
    mLife = 100;
    mGravity = 0;
    mBounce = 0;
    mfAngularMomentum = 0.0f;
    mTransmitFoR = 0;
    mAutoCentre = 1;
    mpImpactSpawnee = 0;
}

cTequilaFrameOfReference::cTequilaFrameOfReference() {
    mpInitial = 0;
    mpDeath = 0;
    mpMover = 0;
}

cTequilaProcMesh::cTequilaProcMesh() {
    mType = 0;
    mLife = 100;
    mpTexture = 0;
    mBlendMode = 0;
    mpColourRange = 0;
    mpColourRange2 = 0;
    mTileU.mfValue = 1.0f;
    mTileU.mpNode = 0;
    mTileV.mfValue = 1.0f;
    mTileV.mpNode = 0;
    mScrollU.mfValue = 0.0f;
    mScrollU.mpNode = 0;
    mScrollV.mfValue = 0.0f;
    mScrollV.mpNode = 0;
    mCylinderNumPtsAxial = 2;
    mCylinderNumPtsRadial = 10;
    mCylinderRadius.mfValue = 0.5f;
    mCylinderRadius.mpNode = 0;
    mCylinderRadius2.mfValue = 1.0f;
    mCylinderRadius2.mpNode = 0;
    mCylinderLength.mfValue = 5.0f;
    mCylinderLength.mpNode = 0;
    mCylinderCentre = 0;
    mSphereNumPtsAx = 10;
    mSphereNumPtsRad = 10;
    mSphereLatitudeStart.mfValue = 0.0f;
    mSphereLatitudeStart.mpNode = 0;
    mSphereLatitudeEnd.mfValue = 180.0f;
    mSphereLatitudeEnd.mpNode = 0;
    mSphereLongitudeStart.mfValue = 0.0f;
    mSphereLongitudeStart.mpNode = 0;
    mSphereLongitudeEnd.mfValue = 360.0f;
    mSphereLongitudeEnd.mpNode = 0;
    mSphereRadiusTime.mfValue = 1.0f;
    mSphereRadiusTime.mpNode = 0;
    mSeed = 0x688;
}

cTequilaCommand::cTequilaCommand() {
    mText[0] = 0;
    mLife = 0;
    mCommand = -1;
}

cTequilaPomPom::cTequilaPomPom() {
    mpPomPomColourRange = 0;
    mpPomPomSpawnPd = 0;
    mPomPomLife = -2;
    mPomPomAxis = 0;
    mPomPomNumParticles = 6;
    mPomPomLen.mfValue = 1.0f;
    mPomPomLen.mpNode = 0;
    mPomPomRadius.mfValue = 1.0f;
    mPomPomRadius.mpNode = 0;
}

extern "C" {

void tequilaChainInsertSorted(sTequilaNodeChain* list, cTequilaNode* node) {
    if (!list->mpHead) {
        list->mpHead = node;
        node->mpNext = 0;
    } else if (stricmp(node->mName, list->mpHead->mName) < 0) {
        node->mpNext = list->mpHead;
        list->mpHead = node;
    } else {
        cTequilaNode* previous = list->mpHead;
        while (previous->mpNext) {
            if (stricmp(node->mName, previous->mpNext->mName) < 0) {
                node->mpNext = previous->mpNext;
                previous->mpNext = node;
                break;
            }
            previous = previous->mpNext;
        }
        if (!previous->mpNext) {
            previous->mpNext = node;
            node->mpNext = 0;
        }
    }
    list->mCount = list->mCount + 1;
}

cTequilaNode* tequilaChainFindNode(sTequilaNodeChain* list, const char* name) {
    cTequilaNode* node = list->mpHead;
    while (node) {
        if (stricmp(name, node->mName) == 0) {
            break;
        }
        node = node->mpNext;
    }
    return node;
}

cTequilaNode* tequilaChainGetFirstNode(sTequilaNodeChain* list) {
    return list->mpHead;
}

// 0 when the file is malformed or a name is taken (an existing chain is kept when flag is set)
int tequilaChainReadParticleFile(sTequilaNodeChain* list, cTequilaTextFile* file, int flag) {
    int count;
    int tag;
    f32 version;
    int type;
    char message[0x200];
    char name[0x3E8];
    if (!flag) {
        tequilaChainDeleteNodes(list);
    }
    sTequilaReader* reader = new sTequilaReader(file);
    tequilaReaderClearSlots(reader);
    if (!tequilaReadParameterLine(reader, &tag, 0, 0, 0, 0) || (tag != 0 && tag != 1)) {
        delete reader;
        return 0;
    }
    if (!tequilaReadParameterLine(reader, &tag, 0, &version, 0, 0) || tag != 2) {
        delete reader;
        return 0;
    }
    if (!tequilaReadParameterLine(reader, &tag, &count, 0, 0, 0) || tag != 3) {
        delete reader;
        return 0;
    }
    for (int i = 0; i < count; i++) {
        if (!tequilaReadParameterLine(reader, &tag, &type, 0, 0, 0) && tag != 4) {
            delete reader;
            return 0;
        }
        if (!tequilaReadParameterLine(reader, &tag, 0, 0, name, 0) && tag != 5) {
            delete reader;
            return 0;
        }
        cTequilaNode* node = tequilaChainCreateNode(list, name, type, 1);
        if (!node) {
            sprintf(message, "Failed reading particle descriptor '%s' because it already exists! This is likely to be a DATA problem.\n", name);
            gParticleInterface->logMessage(message);
            delete reader;
            return 0;
        }
        if (!node->readProperties(reader)) {
            delete reader;
            return 0;
        }
    }
    tequilaReaderResolveNodeRefs(reader, list);
    delete reader;
    if (version != 2.0f && version == 1.0f) {
        for (cTequilaNode* node = list->mpHead; node; node = node->mpNext) {
            node->convertFromVersion1();
        }
    }
    for (cTequilaNode* node = list->mpHead; node; node = node->mpNext) {
        node->finishLoading();
    }
    return 1;
}

int tequilaChainLoadParticleFile(sTequilaNodeChain* list, const char* name, int flag) {
    char path[0x130];
    char message[0x200];
    if (!flag) {
        tequilaChainDeleteNodes(list);
    }
    strcpy(path, gParticleInterface->getParticleDirectory());
    strcat(path, name);
    cTequilaTextFile reader;
    if (reader.open(path)) {
        if (!tequilaChainReadParticleFile(list, &reader, flag)) {
            sprintf(message, "Failed reading particle-file: '%s'\n", path);
            gParticleInterface->logMessage(message);
        }
        reader.close();
    }
    return 1;
}

}

__declspec(weak) sVector4 gTequilaChainZeroVector(0.0f, 0.0f, 0.0f, 0.0f);
sTequilaNodeChain gTequilaNodeChain;
