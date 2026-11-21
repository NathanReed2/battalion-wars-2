// cCoverPointBase, sDestroyBase and cDestroyableObject: reflection boilerplate, factories, constructors and the cover
// slots, the object logic and the static initialiser (the classes' property definitions).
#include "game/cObject.h"
#include "game/cCoverPointBase.h"
#include "game/sDestroyBase.h"
#include "game/cDestroyableObject.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/cNodeHierarchy.h"
#include "game/cAnimatedModel.h"
#include "game/cEffectHandle.h"
#include "game/cPathObjectPoolEntry.h"
#include "game/cPathObjectPool.h"
#include "game/cGridBlockerPoolEntry.h"
#include "game/cGridBlockerPool.h"
#include "game/cDestroyableObjectPoolEntry.h"
#include "game/cKeptDecal.h"
#include "game/cWorld.h"
#include "game/net/sProbe.h"
#include "game/net/cGame.h"
#include "game/net/cNetObject.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/placement_new.h"
#include "game/net/sTreeNode.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/cCamera.h"
#include "game/cGroundProbe.h"
#include "game/cDamagedMessage.h"
#include "game/cDestroyableMaterial.h"
#include "game/sNodeTagQuery.h"
#include "game/cViewer.h"
#include "game/cSceneRenderer.h"
#include "game/sDamageSource.h"
#include "game/sExplodeBase.h"
#include "game/cPhysicsObject.h"
#include "game/cHandleBase.h"
#include "game/cEffectManager.h"
#include "game/cProbeHit.h"
#include "game/cMatrix4x4.h"
#include "game/ReflectObject.h"
#include "game/cNodeHierarchyResource.h"
#include "game/cTextureResource.h"
#include "game/cTequilaEffectResource.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSVector4PropertyDef.h"
#include "game/cSInt8PropertyDef.h"
#include "game/cSUInt16PropertyDef.h"
#include "game/cFlagsDescriptor.h"
#include "game/cEnumDescriptor.h"
#include "game/cPropertyGroupEnd.h"
#include "game/sU8Color.h"
#include "game/collision_tests.h"
#include "game/msl_math_calls.h"
#include "game/vector_matrix_calls.h"     // matrixTransformDirection
#include "game/sprite_unit_calls.h"
#include "game/cWaterVehicleSounds.h"
#include "game/collision_box_calls.h"
#include "game/net/net6_calls.h"
#include "game/cCompoundFileLoader.h"
#include "game/net/relation_calls.h"
#include "game/vec_ops.h"
#include "game/frame_time.h"
#include "game/scalar_ops.h"
#include "game/sSprite.h"
#include "game/cWorldObject.h"
#include "game/cWorldQuadtree.h"
#include "game/cModelInstance.h"
#include "game/cSoundBase.h"
#include "game/cShoreGrids.h"
#include "game/cCutsceneSkip.h"
#include "game/cWeapon.h"
#include "game/eObjtag.h"
#include "game/cUnit.h"
#include "game/soundEngine.h"
#include "game/cExplosion.h"

extern "C" void* memset(void* dst, int value, unsigned long size);

// --- cCoverPointBase ---

// (inlined)
inline cCoverPointBase::cCoverPointBase() {
    mTagIndex = 0;
    mArcOfFire = 0.7853982f;
    mArcOfProtection = 1.5707964f;
    mFlankingRadius = 2.0f;
    mbDistanceOnly = 0;
    mHighCover = 0;
}

REFLECT_REGISTER_PROPERTY(cCoverPointBase)

REFLECT_SAVE(cCoverPointBase)

REFLECT_CREATE(cCoverPointBase)

REFLECT_ISKINDOF(cCoverPointBase, cBase)

REFLECT_RESOLVE(cCoverPointBase, cBase)
REFLECT_GET_CLASS(cCoverPointBase)
REFLECT_PROPERTIES(cCoverPointBase, cBase)

// --- sDestroyBase ---

REFLECT_REGISTER_PROPERTY(sDestroyBase)

REFLECT_SAVE(sDestroyBase)

REFLECT_CREATE(sDestroyBase)

REFLECT_ISKINDOF(sDestroyBase, cDamageableBase)

REFLECT_RESOLVE(sDestroyBase, cDamageableBase)
REFLECT_GET_CLASS(sDestroyBase)
REFLECT_PROPERTIES(sDestroyBase, cDamageableBase)

// --- cDestroyableObject ---

REFLECT_REGISTER_PROPERTY(cDestroyableObject)

REFLECT_SAVE(cDestroyableObject)

REFLECT_CREATE(cDestroyableObject)

REFLECT_ISKINDOF(cDestroyableObject, cScriptable)

REFLECT_RESOLVE(cDestroyableObject, cScriptable)
REFLECT_GET_CLASS(cDestroyableObject)
REFLECT_PROPERTIES(cDestroyableObject, cScriptable)

sDestroyBase::sDestroyBase() {
    Model = 0;
    DamagedModel = 0;
    DeadModel = 0;
    Mass = 1.0f;
    CollideType = 0;
    ObjFlags = 0;
    MaxHealth = 1;
    ExplodeType = 0;
    mSoftCollisionImpactTable = 0;
    mHardCollisionImpactTable = 0;
    UseAnim = 0;
    AnimPos = 0.0f;
    mfGroundLightFactor = 1.0f;
    mfGroundLightColourSaturation = 0.0f;
    mfAlphaFadeDistBias = 0.0f;
    mfAlphaFadeDistMax = 600.0f;
    mLoopingAliveSB = 0;
    mpScorchTexture = 0;
    mCoverPointDecalTexture = 0;
    mpCoverPointDecalSprite = 0;
    mCameraClampHeight = 0.0f;
    memset(DamageType, 0, sizeof(DamageType));
    memset(DamageFactor, 0, sizeof(DamageFactor));
    for (int i = 0; i < 4; i++) {
        mCoverPointBase[i] = 0;
    }
    for (int i = 0; i < 10; i++) {
        DamageType[i] = 0;
        DamageFactor[i] = 1.0f;
    }
    mEffectWesternFrontier = 0;
    mEffectXylvanian = 0;
    mEffectTundran = 0;
    mEffectSolar = 0;
    mEffectUnderWorld = 0;
    mEffectNeutral = 0;
    mEffectAnglo = 0;
}

int sDestroyBase::getPool() {
    return 0;
}

void sDestroyBase::endCreate() {
}

int cCoverPointBase::getPool() {
    return 0;
}

void cCoverPointBase::endCreate() {
}

extern "C" {
void* animatedModelConstruct(void* memory, cNodeHierarchy* resource, cDestroyableObject* owner, int flag);
void modelDrawJoints(cAnimatedModel* model, bool (*filter)(sTreeNode*, void*), void* data);
int fadeComputeAlpha(void* fade, const f32* position, u8* alpha);
void objectSetLightColourFromColour(cWorldObject* object, f32 factor, f32 saturation, const u8* colour);
}

extern u8 kColourByteGrey[4];      // a colour
u8 gObjectDistanceFadeEnabled = 1;                            // draws the objects' fade distances
f32 gDestroyableFlatModelEpsilon = 0.001f;

extern f32 gFrameTime;                           // the time of one frame
extern u8 gAlphaLevel;                            // the global alpha
extern u8 gDrawPass;
extern u8 gMaterialColour[4];                         // the colour the draw uses
extern u32 gDrawStateFlags;
// grey, read by cBuildingImp, overwritten by cRenderParams
// (the struct only gives the global its constructor: one in sU8Color.h would move other units' counters)
struct sGreyColour : sU8Color {
    sGreyColour() {
        r = 0x80;
        g = 0x80;
        b = 0x80;
        a = 0xFF;
    }
};
extern sGreyColour gDestroyableBurntColour;
extern f32 gAlphaFadeBiasDestroyables;   // added to the fade distance bias (defined at the end)

// The distance bias the draw adds to the shape's.
static inline f32 fadeDistanceBias() {
    return gAlphaFadeBiasDestroyables;
}

struct sMatrix;

// What the ray test hit (gContactHitNode): the box of its record and its matrix.
struct sGroundBox {
  u8 pad_00[0x20];
  sVector4 mMin;
  sVector4 mMax;
};

struct sGroundObject {
  u8 pad_00[0x10];
  sGroundBox* mpBox;
  u8 pad_14[4];
  cMatrix4x4 mMatrix;
};

static inline sGroundObject* groundOf(const cDestroyableObject* object) {
    return (sGroundObject*)object->mpGroundObject;
}

// What the ray test against one shape fills.
struct sRayResult {
    sRayResult() {
        psCopyVec4Pairs(mNormal, &gOrigin);
        psCopyVec4(&mPoint, &gOrigin);
        mHit = 0;
    }
  sVector4 mNormal;
  sVector4 mPoint;
  u8 pad_20[4];
  u8 mHit;
};

// A cGroundProbe (cGroundProbe.h) built with the hit mask 1 and the vectors copied by paired singles;
// constructs one and never reads it.
struct sMaskedProbe {
    sMaskedProbe() {
        psCopyVec4(&mEnd, &gOrigin);
        mEnd.y = -1.0f;
        mObjectId = gNoObject[0];
        mScale = 1.0f;
        mFlag = 0;
        mpOwner = 0;
        mSurface = -1;
        psCopyVec4(&mStart, &gOrigin);
        mStart.y = -1.0f;
        psCopyVec4(&mAim, &gAxisY);
        mHit.mMask = 1;
    }
  sVector4 mStart;
  sVector4 mAim;
  cProbeHit mHit;
  sVector4 mEnd;
  s32 mObjectId;
  f32 mScale;
  u8 mFlag;
  sProbeOwner* mpOwner;
  s8 mSurface;
};

extern "C" {
void fadeSetDistances(void* fade, const f32* params, f32 a, f32 b, f32 c);
cNodeHierarchy* modelGetResource(cAnimatedModel* model);
u32 modelGetShapeFlags(cAnimatedModel* model);
}

// The damage interface base. A reference: no null test on the conversion.
static inline cDestroyableMaterial& base88(cDestroyableObject* object) {
    return *object;
}

// The object table (net ids) of the destroyable objects and the next free id, defined here.
extern cDestroyableObject* gDestroyableObjectsById[2047];
extern u16 gDestroyableNextIndex;        // defined at the end

void sDestroyBase::onLevelLoaded() {
    cDamageableBase::onLevelLoaded();
    ObjFlags &= ~5;
    for (u8 i = 0; i < 4; i++) {
        if (mCoverPointBase[i] && mCoverPointBase[i]->mTagIndex) {
            // two cover points do not share a tag: the later ones lose theirs
            for (u8 j = 1; j < 4; j++) {
                if (j != i) {
                    if (mCoverPointBase[i]->mTagIndex == mCoverPointBase[j]->mTagIndex) {
                        mCoverPointBase[j]->mTagIndex = 0;
                    }
                }
            }
            if (mCoverPointBase[i]->mTagIndex) {
                mCoverPointBase[i]->mbDistanceOnly = 0;
                mCoverPointBase[i]->mArcOfFire = (f32)cos(0.017453292f * mCoverPointBase[i]->mArcOfFire);
                mCoverPointBase[i]->mArcOfProtection = (f32)cos(0.017453292f * mCoverPointBase[i]->mArcOfProtection);
            }
        }
    }
    if (mCoverPointDecalTexture) {
        mpCoverPointDecalSprite = spriteFindByTexture(mCoverPointDecalTexture);
        if (!mpCoverPointDecalSprite) {
            void* memory = spriteFreelistTake(0x4C);
            if (memory) {
                memory = spriteConstructFromTexture(memory, mCoverPointDecalTexture);
            }
            mpCoverPointDecalSprite = memory;
        }
        if (mpCoverPointDecalSprite) {
            spriteSetKind((sSprite*)mpCoverPointDecalSprite, 0, 2);
            spriteSetKind((sSprite*)mpCoverPointDecalSprite, 1, 2);
            spriteSetLayerWrap((sSprite*)mpCoverPointDecalSprite, 0, 5);
            spriteSetLayerWrap((sSprite*)mpCoverPointDecalSprite, 1, 5);
        }
    }
    f32 maxHealth = MaxHealth;  // unused
    if (Model && Model->mSize > 50.0f) {
        ObjFlags |= 0x800;
    }
}

extern "C" void destroyableResetIndexTable() {
    gDestroyableNextIndex = 0;
    for (int i = 0; i < 2047; i++) {
        gDestroyableObjectsById[i] = 0;
    }
}

// (inlined): the damage interface base's data
inline sProbeMaterial::sProbeMaterial()
    : mAlpha(255.0f), mFadeTimer(0.0f), mHeat(0.0f), mFireLevel(0.0f), mCurrentHealth(0.0f), mMaterialFlags(0), mbOnFire(0) {
}

// (inlined): the vptr, then the radius and the list head
inline cTaggedEffectList::cTaggedEffectList() : mRadius(0.0f), mpHead(0) {
}

// (inlined)
inline cDestroyableMaterial::cDestroyableMaterial() {
}

// (inlined)
inline sUnitBounds::sUnitBounds() {
    mMin.z = -1.0f;
    mMin.y = -1.0f;
    mMin.x = -1.0f;
    mMax.z = 1.0f;
    mMax.y = 1.0f;
    mMax.x = 1.0f;
    mMax.w = 1.0f;
    mMin.w = 1.0f;
}

// (inlined)
inline sGroundColour::sGroundColour() {
    for (int i = 0; i < 4; i++) {
        c[i] = kColourByteGrey[i];
    }
}

// (inlined): each of the four cover slots
inline sCoverSlot::sCoverSlot()
    : mpReservedBy(0), mpOccupiedBy(0), mPosition(gOrigin), mDirection(gOrigin), mDistance(0.0f), mpMarker(0) {
}

inline void* operator new(unsigned long size, cGrowPoolListBase& list) {
    return list.alloc(size);
}

cDestroyableObject::cDestroyableObject()
    : mpChainHead(0), mpShape(0), mpDecal(0), mInitialY(0.0f), mDamagedThreshold(1), mHealth(1), mStickToFloor(1),
      NextLinkObject(0), mpPrevLink(0), LinkOffset(gOrigin), mBlockedSides(0), mPickFlags(0), mState(4),
      mGroundHeight(-1.0f), mpGroundObject(0), mLoopSoundHandle(0), mNumCoverSlots(0), mCameraDistance(1.0f), mpPathObject(0), mpPoolEntry(0) {
    mbSkipUpdate = 0;
    mpPoolEntry = new (gDestroyableObjectPoolList) cDestroyableObjectPoolEntry(this);
    worldObjectSetPoolItem(this, 1);
    static_cast<cHandleOwner&>(*this).setHandle(1);  // the handle owner base; no null test
}

cDestroyableObject::~cDestroyableObject() {
    if (mpDecal) {
        if (mpDecal->mpOwner == this) {
            mpDecal->release();
        }
        mpDecal = 0;
    }
    if (mpPathObject) {
        delete mpPathObject;
        mpPathObject = 0;
    }
    if (mpPoolEntry) {
        delete mpPoolEntry;
        mpPoolEntry = 0;
    }
}

void cDestroyableObject::onLevelLoaded() {
    if (mpShape) {
        mpDecal = 0;
        for (int i = 0; i < 4; i++) {
            mColour.c[i] = kColourByteGrey[i];
        }
        f32 y = mPosition.y;
        if (y > 999.99f && y < 1000.01f) {
            mPosition.y = 0.0f;
        }
        mInitialY = mPosition.y;
        mFlags |= 0x2000000;
        if (mFlags & 0x80) {
            mFlags |= 0x1200;
        }
        mFlags |= 8;
        if (NextLinkObject) {
            NextLinkObject->mpPrevLink = this;
        }
        if (mPickFlags & 0x100801) {
            mpPathObject = new cPathObjectPoolEntry(this);
            if (mpPathObject) {
                worldObjectSetPoolItem(this, 0);
            }
        }
        u32 probeFlags = mpShape->CollideType;
        if ((probeFlags & 0x400000) || (probeFlags & 8)) {
            new cGridBlockerPoolEntry(this);
        }
        mState = 4;
        initFromShape();
        if (gGame.mIsNetworkGame) {
            mIndex = gDestroyableNextIndex++;
            if (mIndex < 2047) {
                gDestroyableObjectsById[mIndex] = this;
            }
        }
    }
}

void cDestroyableObject::onLevelStart() {
    if (mpPrevLink && !NextLinkObject) {
        probeGround();
        updateLinkedObjects();
    }
}

void cDestroyableObject::updateLinkedObjects() {
    for (cDestroyableObject* object = mpPrevLink; object; object = object->mpPrevLink) {
        if (object->alignToLinkObject(object->NextLinkObject)) {
            object->copyGroundLight(this);
            worldPlaceModel(gWorld, object->mpModel, &object->mRight, 0);
            object->mpModel->placeJoints();
            if ((object->mpShape->CollideType & 8) && (object->mPickFlags & 1)) {
                object->probeGround();
                if (object->mGroundHeight != object->NextLinkObject->mGroundHeight) {
                    f32 step = object->NextLinkObject->mGroundHeight - object->mGroundHeight;
                    mPosition.y += step;
                    worldPlaceModel(gWorld, object->mpModel, &object->mRight, 0);
                    object->mpModel->placeJoints();
                    object->probeGround();
                }
            }
        }
    }
}

void cDestroyableObject::onPropertyChanged(const cFxString& name, int index) {
}

void cDestroyableObject::initFromShape() {
    if (mpShape) {
        getMaterial()->setFullHealth();
        mHealth = (s16)getMaterial()->getHealth();
        mDamagedThreshold = mHealth / 2;
        if (mpShape->Model->mAnimationCount) {
            void* memory = animatedModelAllocate(0xE0);
            if (memory) {
                memory = animatedModelConstruct(memory, mpShape->Model, this, 0);
            }
            mpModel = static_cast<cAnimatedModel*>(memory);
            mpModel->playAnimationAt((u16)mpShape->UseAnim, 0, mpShape->AnimPos, 0.0f);
        } else {
            mpModel = static_cast<cAnimatedModel*>(new cModelInstance(mpShape->Model, this, 0));
        }
        psCopyVec4(&mpModel->mMatrix[0], &mRight);
        psCopyVec4(&mpModel->mMatrix[1], &mUp);
        psCopyVec4(&mpModel->mMatrix[2], &mForward);
        psCopyVec4(&mpModel->mMatrix[3], &mPosition);
        mpModel->placeJoints();
        u32 collide = mpShape->CollideType;
        if (collide) {
            modelSetShapeFlags(mpModel, collide | 0x80000000);
            if (mpShape->mCameraClampHeight > 0.0f) {
                modelSetShapeFlags(mpModel, mpModel->mShapeFlags | 0x40000);
            }
        } else {
            f32 top = mpModel->mpResource->mMax.y;
            if (top - top > gDestroyableFlatModelEpsilon) {  // always false for finite values
                modelSetShapeFlags(mpModel, collide | 0x80000000);
            } else {
                modelSetShapeFlags(mpModel, 0);
            }
        }
        placeOnGround();
        mpModel->placeJoints();
        mFlags &= ~0x20000;
        if (mpModel) {
            attachTaggedEffects(this, mpModel->mpNode, mpShape->mTaggedEffectBase, 0);
        }
        if (mPosition.y < 0.0f) {
            mFlags |= 0x10000;
        }
        if (mpPrevLink && (mPickFlags & 1)) {
            probeGround();
        }
        mState = 5;
        if (!mpDecal && !mEffects.mpHead && !mpScript && !mNumCoverSlots && !mpShape->mLoopingAliveSB) {
            mbSkipUpdate = 1;
        }
    }
}

int cDestroyableObject::getPool() {
    return 0;
}

void cDestroyableObject::endCreate() {
}

// ---- cover slots ----

static inline f32 lengthOfNewton(const sVector4& v) {
    return psSqrtNewton(psLengthSq3(&v));
}

// Takes `node` out of the child list of `parent`.
static inline void detachChild(cModelNode* parent, cModelNode* node) {
    cModelNode** link = &parent->mpChild;
    cModelNode* child = *link;
    if (child == node) {
        *link = child->mpNext;
        node->mpNext = 0;
    } else {
        for (; child; child = child->mpNext) {
            if (child->mpNext == node) {
                child->mpNext = node->mpNext;
                node->mpNext = 0;
                break;
            }
        }
    }
}

// finds the model's nodes tagged for the shape's cover points and makes a cover slot of each
s8 cDestroyableObject::buildCoverSlots(bool detachNodes) {
    mNumCoverSlots = 0;
    cAnimatedModel* model = mpModel;
    const u8 tagType[10] = {0x00, 0x7D, 0x7E, 0x7F, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85};
    if (model && model->mpNode) {
        for (u32 i = 0; i < 4; i++) {
            cCoverPointBase* cover = mpShape->mCoverPointBase[i];
            if (cover && cover->mTagIndex) {
                u8 type = tagType[cover->mTagIndex];
                cModelNode* node = 0;
                cModelNode* parent = 0;
                sNodeTagQuery query;
                query.mType = (s16)type;
                query.mMaximum = 1;
                query.mCount = 0;
                query.mpNodes = &node;
                query.mpParents = &parent;
                modelNodeTreeWalk(mpModel->mpNode, modelNodeCollectByType, 0, &query);
                if (node) {
                    if (cover->mbDistanceOnly) {
                        sVector4 offset = psSub3(mPosition, node->mPosition);
                        mCoverSlots[mNumCoverSlots].mDistance = vecLength(&offset);
                    } else {
                        psCopyVec4(&mCoverSlots[mNumCoverSlots].mPosition, &node->mPosition);
                        psCopyVec4(&mCoverSlots[mNumCoverSlots].mDirection, &node->mForward);
                    }
                    if (parent && detachNodes) {
                        if (!objtagCoverFlag(type) && !objtagCollideFlag(type)) {
                            detachChild(parent, node);
                        }
                    }
                    mNumCoverSlots++;
                }
            }
        }
    }
    return mNumCoverSlots;
}

// is one of the slots occupied by a unit related to `unit`
bool cDestroyableObject::isCoverUsedBy(const cNetObject* unit) {
    sCoverSlot* slot = mCoverSlots;
    for (u32 i = 0; i < mNumCoverSlots; i++) {
        if (slot->mpOccupiedBy && unitOwnersAreHostile(static_cast<cNetObject*>(slot->mpOccupiedBy), const_cast<cNetObject*>(unit))) {
            return true;
        }
        slot++;
    }
    return false;
}

// Scales the horizontal vector `flat` (y is zero) to length 1; zero when it is shorter than 1e-6.
static inline void normalizeFlat(sVector4& flat) {
    f32 length = psSqrtNewton(psLengthSq3(&flat));
    if (length > 1e-6f) {
        f32 inverse = 1.0f / length;
        flat.x *= inverse;
        flat.y *= inverse;
        flat.z *= inverse;
    } else {
        flat.x = flat.y = flat.z = 0.0f;
    }
}

// normalizeFlat with a Newton square root, for findCoverBehind
static inline void normalizeFlatNewton(sVector4& flat) {
    f32 length = lengthOfNewton(flat);
    if (length > 1e-6f) {
        f32 inverse = 1.0f / length;
        flat.x *= inverse;
        flat.y *= inverse;
        flat.z *= inverse;
    } else {
        flat.x = flat.y = flat.z = 0.0f;
    }
}

// The horizontal direction of `delta`, normalised.
static inline sVector4 flatDirection(const sVector4& delta) {
    sVector4 flat = delta;
    flat.y = 0.0f;
    normalizeFlat(flat);
    return flat;
}

// the nearest free cover slot that covers `target` from `from` (shorter than *distance); *distance is lowered
bool cDestroyableObject::findCoverFacing(f32 range, const sVector4* from, const sVector4* target, u8* slotOut, f32* distance) {
    bool found = false;
    if (mNumCoverSlots) {
        for (u32 i = 0; i < mNumCoverSlots; i++) {
            if (!isCoverSlotTaken(i) && !isCoverSlotReserved(i)) {
                cCoverPointBase* cover = mpShape->mCoverPointBase[i];
                sCoverSlot* slot = &mCoverSlots[i];
                sVector4 delta = psSub3(*target, mPosition);
                if (lengthOfNewton(delta) < range) {
                    sVector4 direction = flatDirection(delta);
                    bool covers = false;
                    if (cover->mbDistanceOnly) {
                        covers = true;
                        sVector4 position = psSub3(mPosition, psScale4XyFirst(direction, slot->mDistance));
                        psCopyVec4(&slot->mPosition, &position);
                        psCopyVec4(&slot->mDirection, &direction);
                    } else {
                        f32 facing = psDot3(&direction, &slot->mDirection);
                        if (facing > cover->mArcOfProtection && facing > cover->mArcOfFire) {
                            covers = true;
                        }
                    }
                    if (covers) {
                        f32 slotDistance = lengthOfNewton(psSub3(slot->mPosition, *from));
                        if (slotDistance < *distance) {
                            *distance = slotDistance;
                            found = true;
                            *slotOut = i;
                        }
                    }
                }
            }
        }
    }
    return found;
}

// the free cover slot whose direction best faces away from `from` (the largest dot product above 0)
bool cDestroyableObject::findCoverBehind(const sVector4* from, u8* slotOut, f32* value) {
    f32 best = 0.0f;
    for (u16 i = 0; i < mNumCoverSlots; i++) {
        if (!isCoverSlotReserved(i) && !isCoverSlotTaken(i)) {
            if (mpShape->mCoverPointBase[i]->mbDistanceOnly) {
                *slotOut = i;
                *value = 1.0f;
                return true;
            }
            sCoverSlot* slot = &mCoverSlots[i];
            sVector4 direction = psSub3(mPosition, *from);
            direction.y = 0.0f;
            normalizeFlatNewton(direction);
            f32 facing = psDot3(&slot->mDirection, &direction);
            if (facing > best) {
                best = facing;
                *slotOut = i;
            }
        }
    }
    if (best > 0.0f) {
        *value = best;
        return true;
    }
    return false;
}

bool cDestroyableObject::isCoverSlotReserved(u8 slot) {
    return mCoverSlots[slot].mpReservedBy != 0;
}

// reserves a free slot for `by`
bool cDestroyableObject::reserveCoverSlot(u8 slot, void* by) {
    if (mCoverSlots[slot].mpReservedBy == 0) {
        mCoverSlots[slot].mpReservedBy = by;
        return true;
    }
    return false;
}

void cDestroyableObject::releaseCoverSlot(u8 slot, void* by) {
    if (mCoverSlots[slot].mpReservedBy == by) {
        mCoverSlots[slot].mpReservedBy = 0;
    }
}

extern "C" bool destroyableObjectOccupyCoverSlot(cDestroyableObject* object, u8 slot, cNetObject* unit) {
    if (slot < object->mNumCoverSlots) {
        if (object->mCoverSlots[slot].mpOccupiedBy == 0 || object->mCoverSlots[slot].mpOccupiedBy == unit) {
            if (object->mCoverSlots[slot].mpOccupiedBy == 0) {
                object->mCoverSlots[slot].mpReservedBy = unit;
                object->mCoverSlots[slot].mpOccupiedBy = unit;
                if (gGame.mIsNetworkGame) {
                    cNetObjectTable* messages = gGame.mpSession->mpMessages;
                    if (gGame.isLocalPlayerFirst()) {
                        messages->sendSlotOccupant(unit, object->mIndex, slot, 0);
                    } else if (!unit->mRemote) {
                        messages->sendSlotRequestForCover(unit, reinterpret_cast<cCoverObject*>(object), slot);
                    }
                }
            }
            return true;
        }
    }
    return false;
}

extern "C" void destroyableObjectVacateCoverSlot(cDestroyableObject* object, u8 slot, cNetObject* unit) {
    object->releaseCoverSlot(slot, unit);
    sCoverSlot* entry = &object->mCoverSlots[slot];
    if (entry->mpOccupiedBy == unit) {
        entry->mpOccupiedBy = 0;
        if (gGame.mIsNetworkGame && !unit->mRemote) {
            gGame.mpSession->mpMessages->sendSlotVacateForCover(unit, reinterpret_cast<cCoverObject*>(object), slot);
        }
    }
}

// true for a slot that does not exist or that a unit occupies
bool cDestroyableObject::isCoverSlotTaken(u8 slot) {
    if (slot < mNumCoverSlots && mCoverSlots[slot].mpOccupiedBy == 0) {
        return false;
    }
    return true;
}

bool cDestroyableObject::isCoverSlotOccupiedBy(u8 slot, const cNetObject* unit) {
    if (slot < mNumCoverSlots && mCoverSlots[slot].mpOccupiedBy == unit) {
        return true;
    }
    return false;
}

// SetUnitInvulnerable
extern "C" void destroyableSetInvulnerable(cDestroyableObject* object, bool on) {
    if (on) {
        object->mPickFlags |= 0x80000;
    } else {
        object->mPickFlags &= ~0x80000;
    }
}

// damage from an attacker; returns 0 when it was applied, 2 when the object is not hurt, and the fraction of
// the health taken (or given back) through `ratio`
int cDestroyableObject::takeDamage(f32 amount, cObject* attacker, int fixed, int points, f32* ratio) {
    if (!mpShape) {
        return 0;
    }
    f32 unused;
    f32* out = ratio ? ratio : &unused;
    f32 damage = 0.0f;
    *out = damage;
    if ((mFlags & 0x100000) || !attacker || (mpShape->ObjFlags & 0x80) || (mPickFlags & 0x80000)) {
        return 2;
    }
    if (fixed && points) {
        damage = amount * base88(this).scaleDamage((f32)points, 0, fixed);
    } else if (attacker) {
        if (attacker->getDamageSource()) {
            damage = amount * attacker->getDamageSource()->getDamageFactor(0, getDamageTypes(0), getDamageFactors(0), 10, getDefaultDamageFactor(0));
        }
    }
    if (damage) {
        int hit = (int)damage;
        damage = getMaterial()->addHealth((f32)-hit);
        sVector4 matrix[4];
        matrix[0] = mRight;
        matrix[1] = mUp;
        matrix[2] = mForward;
        matrix[3] = mPosition;
        if (mpModel && mpModel->mpResource) {
            cNodeHierarchy* resource = mpModel->mpResource;
            sVector4 offset = gOrigin;
            offset.y = (resource->mMax.y - resource->mMin.y) / 2.0f;
            turnDirection(&offset, &offset, matrix);
            psAddVec3(&matrix[3], &matrix[3], &offset);
        }
        healthChangeStartEffect(&base88(this), damage / (f32)getMaxHealth(), matrix, 0, 0);
        if ((mpShape->ObjFlags & 8) && attacker) {
            if (attacker->getDamageSource() && attacker->getDamageSource()->hasDamageType(6)) {
                getMaterial()->setHealthPercent(0);
            }
        }
        if (getMaterial()->getHealth() <= 0.0f) {
            destroyableKill(this, 1);
        } else {
            s16 threshold = mDamagedThreshold;
            if (getMaterial()->getHealth() <= (f32)threshold && mHealth > threshold && mpShape->DamagedModel) {
                base88(this).setDamagedFlag();
                if (mpShape->ExplodeType) {
                    cObjectId owner;
                    owner.mValue = mId;
                    explosionSpawn(mpShape->ExplodeType, reinterpret_cast<const sMatrix*>(&mRight), this, 0, &owner, 0, 0, 0.0f);
                }
            }
        }
        mHealth = (s16)getMaterial()->getHealth();
        if (damage < 0.0f) {
            *out = -damage / (-damage + base88(this).getHealth());
        } else if (damage > 0.0f) {
            *out = damage / base88(this).getHealth();
        }
        return 0;
    }
    return 2;
}

// Is the model drawn in the view? (its flags: bit 31 per-view mode, then a bit and two bits per view)
static inline bool isDrawnInView(const cAnimatedModel* model, const cViewer* view) {
    u32 flags = model->mFlags;
    s32 id = view->mId;
    if ((flags & (1u << 31)) && (flags & (0x40000000 >> id)) && ((flags >> (id * 2)) & 3) == 0) {
        return false;
    }
    return true;
}

// slot 65, draws the object
void cDestroyableObject::draw() {
    cAnimatedModel* model = mpModel;
    u8 oldAlpha;
    u8 oldBlend;
    if (model && isDrawnInView(model, gCurrentView) && !(mFlags & 0x1000)) {
        sDestroyBase* shape = mpShape;
        oldAlpha = 0xFF;
        oldBlend = 0;
        u8 alpha = (u8)mAlpha;
        u8 blend = 1;
        if (shape && !(shape->ObjFlags & 0x800) && gObjectDistanceFadeEnabled) {
            f32 maximum;
            cViewer* view = gCurrentView;
            if (view == 0) {
                maximum = shape->mfAlphaFadeDistMax;
            } else {
                maximum = view->mRangeScale * shape->mfAlphaFadeDistMax;
            }
            setFadeDistances(shape->mfAlphaFadeDistBias + fadeDistanceBias(), maximum);
            f32 position[4];
            position[0] = model->mWorldEntry[0];
            position[1] = model->mWorldEntry[1];
            position[2] = model->mWorldEntry[2];
            position[3] = 1.0f;
            u8 fade;
            if (fadeComputeAlpha(&mDistanceFade, position, &fade)) {
                blend = 0;
                alpha = (u32)alpha * fade / 255;
            } else {
                alpha = 0;
            }
        }
        if (alpha) {
            if (alpha < 0xFF) {
                oldAlpha = gAlphaLevel;
                oldBlend = gDrawPass;
                if (gAlphaLevel != alpha) {
                    gAlphaLevel = alpha;
                }
                gDrawPass = blend;
            }
            if (base88(this).getHealth() <= 0.0f && !(shape->ObjFlags & 0x1000)) {
                sU8Color lit;
                lit = gDestroyableBurntColour;
                psModulateColourBLow(&lit, mLightColour);
                gMaterialColour[0] = lit.r;
                gMaterialColour[1] = lit.g;
                gMaterialColour[2] = lit.b;
                gMaterialColour[3] = lit.a;
            } else {
                gMaterialColour[0] = mLightColour[0];
                gMaterialColour[1] = mLightColour[1];
                gMaterialColour[2] = mLightColour[2];
                gMaterialColour[3] = mLightColour[3];
            }
            scorchTextureApplyForHealth(&base88(this), shape->mpScorchTexture);
            modelDrawJoints(model, isPlayerOwned, 0);
            gDrawStateFlags &= ~2;
            if (alpha < 0xFF) {
                if (gAlphaLevel != oldAlpha) {
                    gAlphaLevel = oldAlpha;
                }
                gDrawPass = oldBlend;
            }
        }
        modelFinishDraw(model, 0.0f, 0);
    }
}

extern "C" void destroyableKillByIndex(u16 id) {
    cDestroyableObject* object = gDestroyableObjectsById[id];
    if (object) {
        destroyableKill(object, 0);
    }
}

extern "C" void destroyableKill(cDestroyableObject* object, int tell) {
    if (!(object->mFlags & 0x100000)) {
        object->mState = 1;
        if (gGame.mIsNetworkGame && tell) {
            gGame.mpSession->mpMessages->sendDestroyableKill(object->mIndex);
        }
        if (object->mpShape) {
            if (object->mpModel) {
                pathWorldResetObjectBlocking(gGame.mpPathWorld, object);
            }
            base88(object).clearTaggedEffects();
            if (object->mpShape->ObjFlags & 2) {
                if (object->mpShape->ExplodeType) {
                    cObjectId owner;
                    owner.mValue = object->mId;
                    explosionSpawn(object->mpShape->ExplodeType, reinterpret_cast<const sMatrix*>(&object->mRight), object, 0, &owner, 0, 0, 0.0f);
                }
            } else if (object->mpShape->ObjFlags & 0x10) {
                object->mFlags |= 0x80000;
            } else {
                base88(object).setBlastFlag();
            }
            object->mFlags |= 0x100000;
            if (object->mLoopSoundHandle) {
                soundHandleMuteAndRelease(&object->mLoopSoundHandle);
            }
            for (u32 i = 0; i < object->mNumCoverSlots; i++) {
                sCoverSlot* slot = &object->mCoverSlots[(u8)i];
                if (slot->mpMarker) {
                    if (slot->mpMarker->mpOwner == object) {
                        slot->mpMarker->release();
                    }
                    slot->mpMarker = 0;
                }
            }
        }
    }
}

// takes the ground light of the object it is linked to (or its own shape's) and applies it
// The object's shape (mpShape), read again where it is written
static inline sDestroyBase* shapeOf(const cDestroyableObject* object) { return object->mpShape; }

// The ground light taken from source, else the object's own
void cDestroyableObject::copyGroundLight(cDestroyableObject* source) {
    sDestroyBase* shape = mpShape;
    if (!(shape->ObjFlags & 0x40) && source) {
        shapeOf(this)->mfGroundLightFactor = source->mpShape->mfGroundLightFactor;
        shapeOf(this)->mfGroundLightColourSaturation = source->mpShape->mfGroundLightColourSaturation;
        setGroundLight(source->mpShape->mfGroundLightFactor, source->mpShape->mfGroundLightColourSaturation, source->mColour.c);
    } else {
        setGroundLight(shape->mfGroundLightFactor, shape->mfGroundLightColourSaturation, 0);
    }
}

// lights the object from the ground under it (or with the colour it is given)
void cDestroyableObject::setGroundLight(f32 factor, f32 saturation, const u8* colour) {
    cProbeHit hit;
    bool onGround = objectProbeTerrainHeight(this, &hit) >= 0.0f;
    if (mpModel) {
        modelUpdateBelowHeightFlag(mpModel, 0, 0.0f);
    }
    if (!colour) {
        if (onGround && hit.isHit() && !(hit.mFlags & 0x10)) {
            mColour.c[0] = hit.mColour[0];
            mColour.c[1] = hit.mColour[1];
            mColour.c[2] = hit.mColour[2];
            mColour.c[3] = hit.mColour[3];
            mFlags &= ~8;
        } else {
            mColour.c[0] = kColourByteGrey[0];
            mColour.c[1] = kColourByteGrey[1];
            mColour.c[2] = kColourByteGrey[2];
            mColour.c[3] = kColourByteGrey[3];
            mFlags |= 8;
        }
    } else {
        mColour.c[0] = colour[0];
        mColour.c[1] = colour[1];
        mColour.c[2] = colour[2];
        mColour.c[3] = colour[3];
    }
    objectSetLightColourFromColour(this, factor, saturation, mColour.c);
}

// slot 104
void cDestroyableObject::refreshPathBlocking() {
}

// slot 67, the per-frame update; returns 0 when the object is gone
int cDestroyableObject::onUpdate() {
    sDestroyBase* shape = mpShape;
    if (!shape) {
        return 1;
    }
    objectVisitTileGridIfFlagged(this);
    if (mFlags & 0x80000) {
        updateFade();
        return 0;
    }
    if (mFlags & 0x10000) {
        if (placeOnGround()) {
            mFlags &= ~0x10000;
        }
    }
    switch (mState) {
    case 4:
        initFromShape();
        return 1;
    case 3:
        updateLinkChain();
        break;
    case 5:
        buildCoverSlots(true);
        if (mNumCoverSlots) {
            modelSetShapeFlags(mpModel, mpModel->mShapeFlags | 0x404000);
            worldPlaceModel(gWorld, mpModel, &mRight, 0);
        }
        if ((mpShape->CollideType & 8) && NextLinkObject && !mpPrevLink && (mPickFlags & 1)) {
            mState = 6;
        } else {
            mState = 0;
        }
        break;
    case 6: {
        int result = computeChainBounds();
        if (result == 0 || result == 2) {
            mState = 0;
        }
        break;
    }
    case 0:
        if (mpShape->Model->mAnimationCount) {
            mpModel->advanceAnimation(gFrameTime);
            mFlags |= 0x20000;
        }
        break;
    case 1:
        updateDying();
        break;
    case 2:
        updateDead();
        break;
    }
    if (mHeat != 20.0f) {
        f32 health = burningUpdate(&base88(this), shape, gFrameTime);
        if (health < 0.0f) {
            cDamagedMessage message;
            message.mpSource = (cNetObject*)this;
            message.mFlag14 = 0;
            message.mFlag15 = 1;
            message.mFlag16 = 1;
            message.send(&static_cast<cMsgQueue&>(*this));  // the message queue base, no null test
        }
    }
    if (!mbSkipUpdate) {
        if (shape->mLoopingAliveSB && !mLoopSoundHandle && !(mFlags & 0x100000)) {
            mLoopSoundHandle = soundPlay(mpShape->mLoopingAliveSB, 0x44455330, &mLoopSoundHandle, &mPosition, soundClearOwnerHandle, 0, 0, 0);
        }
        if (mpDecal) {
            updateDecal(getLodLevel());
        }
        if (mEffects.mpHead) {
            bool visible = isSphereInFrustum(getLodLevel() != 100, &mPosition, 0, mEffects.mRadius);
            base88(this).updateTaggedEffects(this, visible);
        }
        if (mpScript) {
            if (!gGame.mIsNetworkGame || gGame.isLocalPlayerFirst()) {
                mpScript->update(reinterpret_cast<const sScriptTick*>(this));  // update is called every frame with the owner in place of the tick
            }
        }
        if (mNumCoverSlots) {
            cCamera* nearest = 0;
            f32 height = (f32)(double)cameraNearestDistance(&mPosition, &nearest, 1);
            f32 aboveOne = height - 1.0f;
            mCameraDistance = (aboveOne >= 0.0f) ? height : 1.0f;
        }
    }
    if (mFlags & 0x20000) {
        worldPlaceModel(gWorld, mpModel, &mRight, 0);
        mpModel->placeJoints();
        mFlags &= ~0x20000;
    }
    return 1;
}

// state 3, waits until the whole chain of linked objects is ready, then attaches to the next one
void cDestroyableObject::updateLinkChain() {
    u32 ready;
    cDestroyableObject* object = NextLinkObject;
    if (object && mpPrevLink) {
        ready = 1;
        while (object) {
            if (object->mState != 3) {
                ready = 0;
            }
            object = object->NextLinkObject;
            if (object == this) {
                if (ready == 1) {
                    mState = 5;
                }
                break;
            }
        }
    }
    cDestroyableObject* next = NextLinkObject;
    if (next) {
        if (!(next->mFlags & 0x10000) && (next->mState == 0 || next->mState == 6)) {
            if (alignToLinkObject(next)) {
                worldPlaceModel(gWorld, mpModel, &mRight, 0);
                mpModel->placeJoints();
                mState = 5;
                copyGroundLight(NextLinkObject);
                if (NextLinkObject && (mpShape->CollideType & 8) && (mPickFlags & 1)) {
                    probeGround();
                    if (mGroundHeight != NextLinkObject->mGroundHeight) {
                        f32 step = NextLinkObject->mGroundHeight - mGroundHeight;
                        mPosition.y += step;
                        worldPlaceModel(gWorld, mpModel, &mRight, 0);
                        mpModel->placeJoints();
                        probeGround();
                    }
                }
            }
        }
    } else {
        mState = 5;
    }
}

// state 1, the object is dying
void cDestroyableObject::updateDying() {
    if (base88(this).isDestroyed()) {
        mFlags |= 0x81000;
    } else if (base88(this).getMaterialFlags() & 1) {
        if (mpShape->DeadModel) {
            setModelFromResource(mpShape->DeadModel);
            if (isTankCrushable()) {
                modelSetShapeFlags(mpModel, 0);
            }
        } else {
            mFlags |= 0x80000;
        }
        base88(this).setMaterialFlags(2);
        if (mpShape->ObjFlags & 0x10) {
            mFlags |= 0x80000;
        }
        mState = 2;
    }
}

// state 2, the object is dead
void cDestroyableObject::updateDead() {
    if (base88(this).isBurnt()) {
        if (base88(this).isDestroyed()) {
            mFlags |= 0x80000;
        } else {
            mFlags |= 0x200;
            static_cast<cHandleOwner&>(*this).setHandle(0);
        }
    }
}

// fades the decal with the distance to the nearest view and drops it when far away
void cDestroyableObject::updateDecal(u8 detail) {
    if (mpDecal) {
        cCamera* viewer = cameraFindNearestToPosition(&mPosition, 0);
        if (viewer) {
            f32 distance = viewer->getDistanceSqXZToPoint(&mPosition);
            f32 fov = viewer->mpView->mFov;
            f32 weighted = distance * (fov * fov);
            if (!(weighted < 40000.0f) || detail == 100) {
                if (mpDecal) {
                    if (mpDecal->mpOwner == this) {
                        mpDecal->release();
                    }
                    mpDecal = 0;
                }
            }
            if (mpDecal) {
                if (weighted > 400.0f) {
                    u8 colour[4];
                    colour[0] = 0;
                    colour[1] = 0;
                    colour[2] = 0;
                    colour[3] = 64;
                    f32 length = psSqrtNewton(weighted);
                    f32 factor = 1.0f - (1.0f / 180.0f) * (length - 20.0f);
                    f32 alpha = (f32)colour[3] * factor;
                    colour[3] = (u8)maxByDifference(alpha, 0.0f);
                    decalSetColourOfOwner(mpDecal, this, colour);
                }
            }
        }
    }
}

// slot 155, fades the dead model out and removes it
void cDestroyableObject::updateFade() {
    if (!(mFlags & 0x1000)) {
        sDestroyBase* shape = mpShape;
        if (shape->mDeadModelDecayTime >= 0.0f) {
            mFadeTimer += frameTime();
            f32 decay = shape->mDeadModelDecayTime;
            if (mFadeTimer < decay) {
                if (decay > 0.0f) {
                    mAlpha = (u8)(255.0f * (decay - mFadeTimer) / decay);
                }
            } else {
                worldRemoveEntry(gWorld, mpModel->mWorldEntry);
                mFlags |= 0x1000;
                mAlpha = 0.0f;
                if (mpDecal) {
                    if (mpDecal->mpOwner == this) {
                        mpDecal->release();
                    }
                    mpDecal = 0;
                }
            }
        }
    }
}

// slot 29, true when the dead model fades out over a positive time
int cDestroyableObject::decaysWhenDead() {
    return mpShape->mDeadModelDecayTime > 0.0f;
}

// puts the object on the ground under it; true when it moved
bool cDestroyableObject::placeOnGround() {
    if (!mpShape) {
        return false;
    }
    if (mpModel) {
        copyGroundLight(0);
        if (mStickToFloor == 1) {
            cGroundProbe probe;
            f32 height = probe.mStart.y;
            if (mpShape->ObjFlags & 0x20) {
                if (alignToGround(&probe)) {
                    height = probe.mStart.y;
                }
            } else {
                height = traceGround(&probe);
            }
            if (height >= 0.0f) {
                mPosition.y = height + mInitialY;
                mFlags |= 0x20000;
                worldPlaceModel(gWorld, mpModel, &mRight, 0);
                copyGroundLight(0);
                return true;
            }
        } else {
            mFlags |= 0x20000;
            worldPlaceModel(gWorld, mpModel, &mRight, 0);
        }
    }
    return false;
}

// slot 156
f32 cDestroyableObject::getMass() {
    sDestroyBase* shape = mpShape;
    if (shape == 0) {
        return 1.0f;
    }
    return shape->Mass;
}

// snaps this object next to its link neighbour `other`: turns to the side of `other` it already faces and
// moves so the two boxes touch; sides that touch with equal length are marked blocked
bool cDestroyableObject::alignToLinkObject(cDestroyableObject* other) {
    if (!destroyableGetShape(this)) {
        return false;
    }
    if (mpModel && other && other->mpModel) {
        f32 alongForward = vec3Dot(&mForward, &other->mForward);
        f32 alongRight = vec3Dot(&mForward, &other->mRight);
        int angle;
        if (floatAbs(alongForward) > floatAbs(alongRight)) {
            if (alongForward > 0.0f) {
                vec4Copy(&mRight, &other->mRight);
                vec4Copy(&mUp, &other->mUp);
                vec4Copy(&mForward, &other->mForward);
                angle = 0;
            } else {
                vec4Copy(&mRight, &vectorNegate3(other->mRight));
                vec4Copy(&mUp, &other->mUp);
                vec4Copy(&mForward, &vectorNegate3(other->mForward));
                angle = 180;
            }
        } else if (alongRight > 0.0f) {
            vec4Copy(&mForward, &other->mRight);
            vec4Copy(&mRight, &vectorNegate3(other->mForward));
            vec4Copy(&mUp, &other->mUp);
            angle = 90;
        } else {
            vec4Copy(&mRight, &other->mForward);
            vec4Copy(&mUp, &other->mUp);
            vec4Copy(&mForward, &vectorNegate3(other->mRight));
            angle = 270;
        }

        // the side of `other` this object lies on (side 0: this lies behind other, -z)
        sVector4 toOther = vec3Sub(other->mPosition, mPosition);
        toOther.y = 0.0f;
        vec3Normalize(&toOther);
        f32 towardFront = vec3Dot(&toOther, &other->mForward);
        f32 towardRight = vec3Dot(&toOther, &other->mRight);
        int side;
        if (floatAbs(towardFront) > floatAbs(towardRight)) {
            side = towardFront > 0.0f ? 0 : 180;
        } else {
            side = towardRight > 0.0f ? 90 : 270;
        }
        u32 relative = (u32)(side - angle + 360) % 360;

        f32 extent;
        switch (relative) {
        case 0:
        default:
            extent = modelGetResource(mpModel)->mMax.z;
            break;
        case 180:
            extent = modelGetResource(mpModel)->mMin.z;
            break;
        case 90:
            extent = modelGetResource(mpModel)->mMax.x;
            break;
        case 270:
            extent = modelGetResource(mpModel)->mMin.x;
            break;
        }
        extent *= 0.9990234375f;

        sVector4 offset;
        vec4CopyByFloats(&offset, &gOrigin);
        switch (side) {
        case 0:
            offset.z = modelGetResource(other->mpModel)->mMin.z - floatAbs(extent);
            break;
        case 180:
            offset.z = modelGetResource(other->mpModel)->mMax.z + floatAbs(extent);
            break;
        case 90:
            offset.x = modelGetResource(other->mpModel)->mMin.x - floatAbs(extent);
            break;
        case 270:
            offset.x = modelGetResource(other->mpModel)->mMax.x + floatAbs(extent);
            break;
        }

        if (destroyableGetPickFlags(this) & 0x200000) {
            if (offset.x) {
                f32 otherSize = modelGetResource(other->mpModel)->mMax.z - modelGetResource(other->mpModel)->mMin.z;
                f32 mySize;
                if (relative == 0 || relative == 180) {
                    mySize = modelGetResource(mpModel)->mMax.x - modelGetResource(mpModel)->mMin.x;
                } else {
                    mySize = modelGetResource(mpModel)->mMax.z - modelGetResource(mpModel)->mMin.z;
                }
                if (floatAbs(mySize - otherSize) < 0.5f) {
                    if (offset.x > 0.0f) {
                        addBlockedSides(4);
                        other->addBlockedSides(1);
                    } else {
                        addBlockedSides(1);
                        other->addBlockedSides(4);
                    }
                }
            }
            if (offset.z) {
                f32 otherSize = modelGetResource(other->mpModel)->mMax.x - modelGetResource(other->mpModel)->mMin.x;
                f32 mySize;
                if (relative == 0 || relative == 180) {
                    mySize = modelGetResource(mpModel)->mMax.x - modelGetResource(mpModel)->mMin.x;
                } else {
                    mySize = modelGetResource(mpModel)->mMax.z - modelGetResource(mpModel)->mMin.z;
                }
                if (floatAbs(mySize - otherSize) < 0.5f) {
                    if (offset.z > 0.0f) {
                        addBlockedSides(8);
                        other->addBlockedSides(2);
                    } else {
                        addBlockedSides(2);
                        other->addBlockedSides(8);
                    }
                }
            }
        }

        vec3AddInPlace(&offset, &LinkOffset);
        matrixTransformDirection(&offset, (const sMatrix*)&other->mRight, &offset);
        mPosition.x = other->mPosition.x + offset.x;
        mPosition.y = other->mPosition.y + offset.y;
        mPosition.z = other->mPosition.z + offset.z;
        return true;
    }
    return false;
}

f32 destroyableFractionToByteRange(f32 value) {
    value *= 192.0f;
    return value + 63.0f;
}

// (slot 99)
void cDestroyableObject::vanish() {
    cWorldObject::vanish();
    if (mpModel) {
        base88(this).clearTaggedEffects();
        pathWorldResetObjectBlocking(gGame.mpPathWorld, this);
    }
}

cTequilaEffect* cDestroyableObject::getTakingDamageEffect() {
    return mpShape->mTakingDamageEffect;
}

cTequilaEffect* cDestroyableObject::getDrowningEffect() {
    return mpShape->mDrowningEffect;
}

cTequilaEffect* cDestroyableObject::getTakingHealingEffect() {
    return mpShape->mTakingHealingEffect;
}

s8 cDestroyableObject::getSurface() {
    return mpShape->mSurfaceType;
}

// (called by the Lua binding DeactivateArmyEffect, scriptBindings)
extern "C" void destroyableStopArmyEffect(cDestroyableObject* object) {
    object->mArmyEffect.stop(0);
}

// (ActivateArmyEffect(destroyable, army), scriptBindings); the army's effect of the shape
extern "C" void destroyableStartArmyEffect(cDestroyableObject* object, int army) {
    destroyableStopArmyEffect(object);
    cTequilaEffect* effect = (&object->mpShape->mEffectWesternFrontier)[army];
    if (effect) {
        gEffectManager->start((const cEffectDef*)effect, &object->mArmyEffect, 0, 0, 0);
        object->mArmyEffect.setAttachPoint((const cAttachPoint*)&object->mRight);
    }
}

// the attached object gets the fade distances (25, 100 and 15 are scaled by the current view's factor)
void cDestroyableObject::setFadeDistances(f32 bias, f32 maximum) {
    cAnimatedModel* model = mpModel;
    if (model) {
        f32 scale = gCurrentView ? gCurrentView->mRangeScale : 1.0f;
        f32 params[4];
        params[0] = 25.0f;
        params[1] = 100.0f * scale;
        params[2] = 0.4f;
        params[3] = 15.0f * scale;
        fadeSetDistances(&mDistanceFade, params, model->mLocalRadius, bias, maximum);
    }
}

// (slot 103)
int cDestroyableObject::blocksPathfinding() {
    if (getModel() && (mpModel->mShapeFlags & 0x400000)) {
        if (objectIsLive(this)) {
            return 1;
        }
        sExplodeBase* explode = mpShape->ExplodeType;
        if (explode && (explodeGetObjFlags(explode) & 4) && !decaysWhenDead()) {
            return 1;
        }
        if (getDeadModel()) {
            return 1;
        }
    }
    return 0;
}

// the centre of a box: x and z halfway between the extremes, y the top
static inline void boxTopCentreOf(sVector4* centre, const sBounds* box) {
    centre->x = (box->mMin.x + box->mMax.x) / 2.0f;
    centre->z = (box->mMin.z + box->mMax.z) / 2.0f;
    centre->y = box->mMax.y;
}

// the height of the object's own collision surface under the centre of its model's box (a ray against its
// model, not the world)
f32 cDestroyableObject::probeGround() {
    if ((mpShape->CollideType & 8) && (mPickFlags & 1)) {
        sSegment segment;
        sVector4 centre;
        sMaskedProbe probe;
        boxTopCentreOf(&centre, reinterpret_cast<const sBounds*>(&mpModel->mpResource->mMin));
        psXformPointXyFirstChain(&segment.mStart, &centre, &mRight);
        segment.mStart.y += 10.0f;
        psCopyVec4(&segment.mEnd, &segment.mStart);
        segment.mEnd.y -= 100.0f;
        gSegmentTolerance = 0.5f;
        sRayResult result;
        // the model is the shape of the ray test; sRayResult is the sContact record (normal, then point) with its own constructor
        collisionSegmentVsShape(&segment, reinterpret_cast<sCollisionShape*>(mpModel), reinterpret_cast<sContact*>(&result), 0.0f);
        gSegmentTolerance = 0.0f;
        mGroundHeight = gContactHitPoint.y;
        mpGroundObject = gContactHitNode;
        return mGroundHeight;
    }
    return -1.0f;
}

// gives every object of the link chain the box that holds the ground objects of all of them
int cDestroyableObject::computeChainBounds() {
    for (cDestroyableObject* object = this; object; object = object->NextLinkObject) {
        if (object->mState == 3) {
            return 1;
        }
        if (!object->mpGroundObject) {
            return 2;
        }
    }
    cDestroyableObject* object = this;
    sUnitBox total;
    vec4Copy(&total.mMax, &gOrigin);
    vec4Copy(&total.mMin, &gOrigin);
    for (; object; object = object->NextLinkObject) {
        sUnitBox corners;
        cMatrix4x4 matrix;
        matrixCopyByFloats(&matrix, &groundOf(object)->mMatrix);
        matrixTransformPoint(&groundOf(object)->mpBox->mMax, (const sMatrix*)&matrix, &corners.mMax);
        matrixTransformPoint(&groundOf(object)->mpBox->mMin, (const sMatrix*)&matrix, &corners.mMin);
        matrixInverseTransformPoint(&corners.mMax, objectGetMatrix(this), &corners.mMax);
        matrixInverseTransformPoint(&corners.mMin, objectGetMatrix(this), &corners.mMin);
        sUnitBox sorted;
        sorted.mMax.x = mathMax(corners.mMax.x, corners.mMin.x);
        sorted.mMin.x = mathMin(corners.mMax.x, corners.mMin.x);
        sorted.mMax.y = mathMax(corners.mMax.y, corners.mMin.y);
        sorted.mMin.y = mathMin(corners.mMax.y, corners.mMin.y);
        sorted.mMax.z = mathMax(corners.mMax.z, corners.mMin.z);
        sorted.mMin.z = mathMin(corners.mMax.z, corners.mMin.z);
        total.mMax.x = mathMax(total.mMax.x, sorted.mMax.x);
        total.mMin.x = mathMin(total.mMin.x, sorted.mMin.x);
        total.mMax.z = mathMax(total.mMax.z, sorted.mMax.z);
        total.mMin.z = mathMin(total.mMin.z, sorted.mMin.z);
        total.mMax.y = mathMax(total.mMax.y, sorted.mMax.y);
        total.mMin.y = mathMax(total.mMin.y, sorted.mMin.y);  // the maximum
    }
    for (object = this; object; object = object->NextLinkObject) {
        static_cast<sUnitBox&>(object->mBounds) = total;
        object->mpChainHead = this;
        modelSetShapeFlags(object->mpModel, modelGetShapeFlags(object->mpModel) | 0x40000);
    }
    return 0;
}

bool cDestroyableObject::isLowObstacle() {
    if (mpModel && (mpModel->mShapeFlags & 0x01000000) && !(mpShape->ObjFlags & 0x4000)) {
        return true;
    }
    return false;
}

// (slot 30): called by the vehicle physics on the target of an impact with `other`, the vehicle
bool cDestroyableObject::isCrushableBy(cPhysicsObject* other) {
    if (mpModel && (mpModel->mShapeFlags & 0x01000000)) {
        if (!(mpShape->ObjFlags & 0x4000) || other->mpDriver) {
            return true;
        }
    }
    return false;
}

sUnitBox::sUnitBox() {
}

extern "C" sDestroyBase* destroyableGetShape(cDestroyableObject* object) {
    return object->mpShape;
}

// (cCamera and cPlayerAim call it under this name)
extern "C" u32 destroyableGetPickFlags(cDestroyableObject* object) {
    return object->mPickFlags;
}

// (slot 17): the material base (a derived-to-base conversion: null stays null)
sProbeMaterial* cDestroyableObject::getMaterial() {
    return this;
}

const u32* cDestroyableObject::getDamageTypes(int) {
    return mpShape->DamageType;
}

const f32* cDestroyableObject::getDamageFactors(int) {
    return mpShape->DamageFactor;
}

f32 cDestroyableObject::getDefaultDamageFactor(int) {
    return mpShape->mDefaultDamageFactor;
}

u16 cDestroyableObject::getMaxHealth() {
    return mpShape->MaxHealth;
}

// bits 1, 2, 4, 8 mark the sides that touch a neighbour
void cDestroyableObject::addBlockedSides(u8 sides) {
    mBlockedSides |= sides;
}

cNodeHierarchy* cDestroyableObject::getDeadModel() {
    return mpShape->DeadModel;
}

u32 cDestroyableObject::getNumLeftBehindCollisionNodes() {
    return mpShape->mNumLeftBehindCollisionNodes;
}

// (slot 69): a type mask, not an address
int cDestroyableObject::getUpdateKey() {
    return 0xA0000000;
}

// (slot 68): a type mask, not an address
int cDestroyableObject::getDrawKey() {
    return 0x90000000;
}

// (slot 151, cRenderableInterface's 6)
bool cDestroyableObject::isIndestructible() {
    return (mpShape->ObjFlags >> 7) & 1;
}

// (slot 102)
u8* cDestroyableObject::getGroundLightColour() {
    return mColour.c;
}

// (slot 153): the mass base (as getMaterial)
cMassInterface* cDestroyableObject::getMassBase() {
    return this;
}

// a virtual of the class with the vtable (cModelInstance)
extern "C" int modelInstanceStartAnimation() {
    return 0;
}

extern "C" u32 modelGetShapeFlags(cAnimatedModel* model) {
    return model->mShapeFlags;
}

// (other units call it under this name)
extern "C" cNodeHierarchy* modelGetResource(cAnimatedModel* model) {
    return model->mpResource;
}

// -v, w unchanged
// (__vec2x32float__ has no unary minus: psNeg3 in kuju_ps.h)
extern "C" sVector4 vectorNegate3(const sVector4& v) {
    sVector4 negated;
    psNeg3(&negated, v);
    return negated;
}

extern "C" void matrixCopyByFloats(cMatrix4x4* copy, const cMatrix4x4* source) {
    for (int row = 0; row < 4; row++) {
        copy->m[row][0] = source->m[row][0];
        copy->m[row][1] = source->m[row][1];
        copy->m[row][2] = source->m[row][2];
        copy->m[row][3] = source->m[row][3];
    }
}

extern "C" f32 mathMax(f32 a, f32 b) {
    return a >= b ? a : b;
}

sUnitBox& sUnitBox::operator=(const sUnitBox& other) {
    psCopyVec4(&mMin, &other.mMin);
    psCopyVec4(&mMax, &other.mMax);
    return *this;
}

// --- static initialiser: the enum and flags types, then each class's name, type list, descriptor, "Default"
// group and property definitions ---

// The resource members' definitions.
inline cNodeHierarchyResource::cNodeHierarchyResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cTextureResource::cTextureResource(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                                          int offset, int count, int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

// A group's description is a string buffer where a cFxString is expected (same layout)
#define DESCRIPTION(text) cFxStringBuf(text)

#define FLAG(name, value) cFlagValue(name, value)
#define ENUM_VALUE(name, value) cEnumValue(name, value)

// a property whose registered name differs from the member's
#define PROPERTY_AS(DefClass, Class, TypeName, Name, Member, Count, ElemSize) \
    static DefClass s_##Name(TypeName, #Name, Class::registerProperty, offsetof(Class, Member), Count, ElemSize)

static cEnumDescriptor sHighLow("eHighLow", ENUM_VALUE("eHigh", 1) | ENUM_VALUE("eLow", 0));

static cEnumDescriptor sCoverTagList("eCoverTagList",
    ENUM_VALUE("COVER_NONE", 0) | ENUM_VALUE("COVER_A", 1) | ENUM_VALUE("COVER_B", 2) | ENUM_VALUE("COVER_C", 3)
    | ENUM_VALUE("COVER_D", 4) | ENUM_VALUE("COVER_E", 5) | ENUM_VALUE("COVER_F", 6) | ENUM_VALUE("COVER_G", 7)
    | ENUM_VALUE("COVER_H", 8));

REFLECT_STATICS(cCoverPointBase, cBase, cCoverPointBase::create, cTypeLink(0))

REFLECT_REGISTRAR(cCoverPointBaseRegistrar, sCoverPointBaseRegistrar)

inline cCoverPointBaseRegistrar::cCoverPointBaseRegistrar() {
    REFLECT_PROPERTY(cEnumPropertyDef, cCoverPointBase, "eCoverTagList", mTagIndex, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cCoverPointBase, "sFloat", mArcOfFire, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cCoverPointBase, "sFloat", mArcOfProtection, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cCoverPointBase, "sFloat", mFlankingRadius, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cCoverPointBase, "eHighLow", mHighCover, 1, 4);
}

static cFlagsDescriptor sDestroyFlags("eDestroyFlags",
    FLAG("DESTROYFLAG_EXPLODE_ON_DEATH", 0x2) | FLAG("DESTROYFLAG_DIE_ON_IGNITE", 0x8)
    | FLAG("DESTROYFLAG_VANISH_ON_DEATH", 0x10) | FLAG("DESTROYFLAG_MATCHSLOPE", 0x20)
    | FLAG("DESTROYFLAG_DONT_INHERIT_COLOUR_LINK_OBJECTS", 0x40) | FLAG("DESTROYFLAG_INVINCIBLE", 0x80)
    | FLAG("DESTROYFLAG_BLOCKVEHICLESNEARBY", 0x100) | FLAG("DESTROYFLAG_USE_OBJECT_MASS", 0x200)
    | FLAG("DESTROYFLAG_MELEE_INVINCIBLE", 0x400) | FLAG("DESTROYFLAG_NO_ALPHA_FADE", 0x800)
    | FLAG("DESTROYFLAG_NO_BURNT_COLOUR", 0x1000) | FLAG("DESTROYFLAG_DONT_HIDE_BEHIND", 0x2000)
    | FLAG("DESTROYFLAG_PLAYER_CRUSH_ONLY", 0x4000));

static cFlagsDescriptor sDestroyableInstanceFlags("eDestroyableInstanceFlags",
    FLAG("DIFLAG_IS_NAVIGABLE_BRIDGE", 0x1) | FLAG("DIFLAG_DONT_LINK_ROAD_TRACKS", 0x2)
    | FLAG("DIFLAG_DONT_LINK_ARCH_TRACKS", 0x4) | FLAG("DIFLAG_ROAD_IS_BLOCKED", 0x8)
    | FLAG("DIFLAG_ARCH_IS_BLOCKED", 0x10) | FLAG("DIFLAG_INFANTRY_ONLY_BRIDGE", 0x20)
    | FLAG("DIFLAG_IS_NAVIGABLE_WALL", 0x100) | FLAG("DIFLAG_DONT_LINK_WALL_TRACKS", 0x200)
    | FLAG("DIFLAG_RAMP_FROM_WALL_TO_FLOOR", 0x400) | FLAG("DIFLAG_WALL_HAS_ARCH_OR_GATEWAY", 0x800)
    | FLAG("DIFLAG_NODEGRAPH_RES_HINT_8M", 0x10000) | FLAG("DIFLAG_NODEGRAPH_RES_HINT_4M", 0x20000)
    | FLAG("DIFLAG_BLOCKVEHICLESNEARBY", 0x40000) | FLAG("DIFLAG_SCRIPTED_INVINCIBLE", 0x80000)
    | FLAG("DIFLAG_FORCE_BRIDGE_RENDER", 0x100000) | FLAG("DIFLAG_IGNORE_LINKED_COLISIONS", 0x200000));

REFLECT_STATICS(sDestroyBase, cDamageableBase, sDestroyBase::create,
                cTypeLink("cSimpleTequilaTaggedEffectBase") | cTypeLink("cCoverPointBase") | cTypeLink("cSoundBase"))

REFLECT_REGISTRAR(sDestroyBaseRegistrar, sSDestroyBaseRegistrar)

inline sDestroyBaseRegistrar::sDestroyBaseRegistrar() {
    REFLECT_PROPERTY(cNodeHierarchyResource, sDestroyBase, "cNodeHierarchy", Model, 1, 4);
    REFLECT_PROPERTY(cNodeHierarchyResource, sDestroyBase, "cNodeHierarchy", DamagedModel, 1, 4);
    REFLECT_PROPERTY(cTextureResource, sDestroyBase, "cTexture", mpScorchTexture, 1, 4);
    REFLECT_PROPERTY(cNodeHierarchyResource, sDestroyBase, "cNodeHierarchy", DeadModel, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sDestroyBase, "sFloat", Mass, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, sDestroyBase, "sUInt32", CollideType, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, sDestroyBase, "sUInt32", ObjFlags, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sDestroyBase, "sFloat", mCameraClampHeight, 1, 4);

    static cPropertyGroup sHealth(cFxString("Health_And_Damage"), DESCRIPTION("Collision and Health"),
                                  &sDestroyBase::sClass);
    REFLECT_PROPERTY(cSUInt16PropertyDef, sDestroyBase, "sUInt16", MaxHealth, 1, 2);
    REFLECT_PROPERTY(cEnumPropertyDef, sDestroyBase, "eDamageType", DamageType, 10, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sDestroyBase, "sFloat", DamageFactor, 10, 4);
    static cPropertyGroupEnd sHealthEnd;

    REFLECT_PROPERTY(cObjectPropertyDef, sDestroyBase, "sExplodeBase", ExplodeType, 1, 4);
    REFLECT_PROPERTY(cSInt8PropertyDef, sDestroyBase, "sInt8", UseAnim, 1, 1);
    REFLECT_PROPERTY(cSFloatPropertyDef, sDestroyBase, "sFloat", AnimPos, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sDestroyBase, "sFloat", mfGroundLightFactor, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sDestroyBase, "sFloat", mfGroundLightColourSaturation, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sDestroyBase, "sFloat", mfAlphaFadeDistBias, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sDestroyBase, "sFloat", mfAlphaFadeDistMax, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sDestroyBase, "cImpactTableBase", mSoftCollisionImpactTable, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sDestroyBase, "cImpactTableBase", mHardCollisionImpactTable, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sDestroyBase, "cSoundBase", mLoopingAliveSB, 1, 4);

    static cPropertyGroup sCover(cFxString("CoverPoints"), DESCRIPTION("CoverPoints"), &sDestroyBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, sDestroyBase, "cCoverPointBase", mCoverPointBase, 4, 4);
    REFLECT_PROPERTY(cTextureResource, sDestroyBase, "cTexture", mCoverPointDecalTexture, 1, 4);
    static cPropertyGroupEnd sCoverEnd;

    static cPropertyGroup sEffects(cFxString("ArmyEffects"), DESCRIPTION("Army Specific Effects"),
                                   &sDestroyBase::sClass);
    REFLECT_PROPERTY(cTequilaEffectResource, sDestroyBase, "cTequilaEffect", mEffectWesternFrontier, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, sDestroyBase, "cTequilaEffect", mEffectXylvanian, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, sDestroyBase, "cTequilaEffect", mEffectTundran, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, sDestroyBase, "cTequilaEffect", mEffectSolar, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, sDestroyBase, "cTequilaEffect", mEffectUnderWorld, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, sDestroyBase, "cTequilaEffect", mEffectAnglo, 1, 4);
    static cPropertyGroupEnd sEffectsEnd;
}

REFLECT_STATICS(cDestroyableObject, cScriptable, cDestroyableObject::create, cTypeLink("sDestroyBase"))

REFLECT_REGISTRAR(cDestroyableObjectRegistrar, sDestroyableObjectRegistrar)

inline cDestroyableObjectRegistrar::cDestroyableObjectRegistrar() {
    PROPERTY_AS(cObjectPropertyDef, cDestroyableObject, "sDestroyBase", mBase, mpShape, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cDestroyableObject, "eBoolean", mStickToFloor, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cDestroyableObject, "cDestroyableObject", NextLinkObject, 1, 4);
    REFLECT_PROPERTY(cSVector4PropertyDef, cDestroyableObject, "sVector4", LinkOffset, 1, 16);
    PROPERTY_AS(cSUInt32PropertyDef, cDestroyableObject, "sUInt32", mInstanceFlags, mPickFlags, 1, 4);
}

f32 gAlphaFadeBiasDestroyables;
sGreyColour gDestroyableBurntColour;
u16 gDestroyableNextIndex;

// (declared above)
cDestroyableObject* gDestroyableObjectsById[2047];
