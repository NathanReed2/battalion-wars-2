// Explosions: the reflected definition sExplodeBase and the live cExplosion.
#pragma sym on
#include "game/sDamageSource.h"
#pragma sym off
#include "game/cProjectileSounds.h"
#include "game/cProjectileSoundBase.h"
#include "game/sExplodeBase.h"
#include "game/cExplosion.h"
#include "game/sExplosionGlobals.h"
#include "game/cCamera.h"
#include "game/cCameraBase.h"
#include "game/cKeptDecal.h"
#include "game/sQuad.h"
#include "game/cVelocityInterface.h"
#include "game/cCameraFade.h"
#include "game/cAttachPoint.h"
#include "game/cEffectManager.h"
#include "game/cOwnedDecal.h"
#include "game/cPointLight.h"
#include "game/net/sProbe.h"
#include "game/fastSqrt.h"
#include "game/sWeaponBase.h"
#include "game/cWeapon.h"
#include "game/net/cGame.h"
#include "game/cProjectile.h"
#include "game/cCharacter.h"
#include "game/cUnit.h"
#include "game/cWorld.h"
#include "game/cWaterVehicle.h"
#include "game/cSoundBase.h"
#include "game/cAnimatedModel.h"
#include "game/cJoint.h"
#include "game/sProbeMaterial.h"
#include "game/cMatrix4x4.h"
#include "game/frame_time.h"
#include "game/kuju_ps.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/cMemTag.h"
#include "game/cObjectCreateArgs.h"
#include "game/cReflectionManager.h"
#include "game/net/libc.h"
#include "game/net/sTreeNode.h"
#include "game/cWaterVehicleSounds.h"
#include "game/sprite_unit_calls.h"
#include "game/cCompoundFileLoader.h"

#include "game/sSphere.h"
#include "game/sCapsule.h"
#include "game/collision_box_calls.h"
#include "game/tree_walks.h"
#include "game/cFixedPoolLists.h"
#include "game/cFixedPoolListBase.h"
#include "game/cKeptDecal.h"
#include "game/zoneProjection.h"
#include "game/cPhysicsObject.h"
#include "game/ReflectObject.h"
#include "game/sU8ColorInit.h"
#include "game/cFlagsDescriptor.h"
#include "game/cFlagValue.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSInt16PropertyDef.h"
#include "game/cSInt32PropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSU8ColorPropertyDef.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cSInt8PropertyDef.h"
#include "game/cTequilaEffectResource.h"
#include "game/cTextureResource.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"

// the explosion's definition
static inline const sExplodeBase* defOf(const cExplosion* self) { return self->mpDef; }

static inline void normalizeXyzNewton(sVector4& v) {
    divideXyz(v, vecLength(&v));
}

#include "game/cWorldObject.h"
#include "game/cCubicCurve.h"
#include "game/cCutsceneSkip.h"
#include "game/cModelInstance.h"

// A joint walk's running sum (treeWalk's query of jointAddBoxSize, gJointSizeSum)
struct sJointSizeSum {
  f32 mSum;
  s32 mCount;
};
extern sJointSizeSum gJointSizeSum;                                      // explosionDetonate sums the joints, then keeps the mean

extern "C" {
u32 randomU32Below(u32 limit);

f32 objectQueryGroundHeight(cWorldObject* object);                      // (cWorldObject)
u8 objtagExplodeFlag(u16 kind);                                               // the table byte of a contact kind, 1 out of range

int modelAddLightCallback(u8* entry, sPointLight* light);
void explosionDetonate(cExplosion* explosion, cWorldObject* owner, u32 flags, const struct sExplosionScale* scale);
void jointShatterIntoDebris(sContactNode* node, sContactNode* parent, struct sShatterQuery* query);
}

extern u32 gGameFrame;                                                // the frame counter
extern cMemTag gGameTag;
extern sU8Color kColourByteYellow;                                           // the default colour (white)
extern sU8ColorInit gExplosionDiffuseColour;                                       // the explosions' diffuse colour (defined with the statics)
extern s32 gExplosionCount;                                                // explosions set up so far
f32 gExplosionScale = 1.0f;                                                // the explosions' scale
extern sVector4 gAxisX;
extern sVector4 gAxisZ;
extern cClassDescriptor sClass__10cExplosion;                                   // cExplosion's descriptor

// the colour the explosions light with: alpha opaque
extern "C" void explosionSetDiffuseColour(sU8Color* __restrict colour) {
    gExplosionDiffuseColour.r = colour->r;
    gExplosionDiffuseColour.g = colour->g;
    gExplosionDiffuseColour.b = colour->b;
    gExplosionDiffuseColour.a = 0xFF;
}

// ---- sExplodeBase ----

// copies a colour
inline void copyColour(sU8Color& colour, const sU8Color& from) {
    colour.r = from.r;
    colour.g = from.g;
    colour.b = from.b;
    colour.a = from.a;
}

sExplodeBase::sExplodeBase() {
    mUnderwaterDamageFactor = 1.0f;
    mFlashTime = 0.0f;
    mWaveTime = 0.0f;
    mMaxBlastRadius = 0.0f;
    mMinBlastRadius = 0.0f;
    mTroopForceFactor = 0.5f;
    mCollideType = 0;
    mCollideWith = 0;
    mObjFlags = 0;
    mTequilaEffect = 0;
    mTequilaEffectRadius = 10;
    mFlashTimeIn = 0.0f;
    mFlashTimeOut = 0.0f;
    copyColour(mFlashColour, kColourByteYellow);
    mFlashState = 0;
    copyColour(mLightColour, kColourByteYellow);
    mEffectLightRadius = 25.0f;
    copyColour(mEffectLightColour, kColourByteYellow);
    mEffectLightDuration = 30;
    mNumFragmentTrails = 4;
    mFragmentType = 0;
    mScorchTexturePtr = 0;
    mpScorchSprite = 0;
    mGroundGlowTexturePtr = 0;
    mpGroundGlowSprite = 0;
    mGlowSize = 0.0f;
    mBoomSoundBase = 0;
    mNumRubbleBits = 0;
    mRubbleType = 0;
    mNumExtraExplosions = 0;
    mExtraExplosionDelay = 0.0f;
    mNextExplosionType1 = 0;
    mNextExplosionType2 = 0;
    mNextExplosion1Probability = 0;
    mNextExplosionDelay = 0.0f;
    mUnderwaterExplosionType = 0;
    mShakeFactor = 1.0f;
    memset(mDamageType, 0, sizeof(mDamageType));
    memset(mDamageAmount, 0, sizeof(mDamageAmount));
    memset(mTaggedEffectBase, 0, sizeof(mTaggedEffectBase));
}

// the same code as colourCopyU8; cExplosion's update calls it
extern "C" void explodeColourCopyU8(sU8Color* dst, const sU8Color* src) {
    dst->r = src->r;
    dst->g = src->g;
    dst->b = src->b;
    dst->a = src->a;
}

int sExplodeBase::getPool() {
    return 0;
}

void sExplodeBase::endCreate() {
}

REFLECT_REGISTER_PROPERTY(sExplodeBase)

REFLECT_SAVE(sExplodeBase)

REFLECT_CREATE(sExplodeBase)

REFLECT_ISKINDOF(sExplodeBase, cBase)

REFLECT_RESOLVE(sExplodeBase, cBase)
REFLECT_GET_CLASS(sExplodeBase)
REFLECT_PROPERTIES(sExplodeBase, cBase)

// ---- cExplosion (first part) ----

bool cExplosion::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass__10cExplosion == descriptor) {
        return true;
    }
    return cWorldObject::isKindOf(descriptor);
}

sExplosionGlobals::sExplosionGlobals() {
    gExplosionGlobals = 0;
    mFlashPlayer = 0;
    mFlashStartTime = 0;
    mFlashEndTime = 0;
    mbFlashActive = 0;
    mbFlashFading = 0;
}

// deletes the joints below parent whose contact kind breaks off (objtagExplodeFlag), every one when all is set
void cExplosion::removeJoints(cAnimatedModel* model, sContactNode* parent, bool all) {
    sContactNode* node = parent->mpSecond;
    while (node) {
        sContactNode* next = node->mpFirst;
        if (node->mpSecond) {
            removeJoints(model, node, all);
        }
        bool breaks = node->mpInfo ? objtagExplodeFlag(node->mpInfo->mKind) : 0;
        if (all || breaks) {
            if (reinterpret_cast<cModelNode*>(node) == model->mpFirstJoint) {
                model->mpFirstJoint = 0;
            }
            jointTreeUnlinkAndDelete(static_cast<cJoint*>(node), static_cast<cJoint*>(parent));
        }
        node = next;
    }
}

// deletes every joint below the given depth of the model's tree (all of them for depth 0)
void cExplosion::removeJointsBelow(cAnimatedModel* model, int depth) {
    if (model->mpNode) {
        if (depth == 0) {
            removeJoints(model, reinterpret_cast<sContactNode*>(model->mpNode), true);
        } else {
            u16 kind;
            sContactNode* parent = collisionShapeGetTree(reinterpret_cast<sCollisionShape*>(model), &kind);
            if (parent) {
                sContactNode* node = parent->mpSecond;
                depth--;
                while (node && depth) {
                    parent = node;
                    node = node->mpSecond;
                    depth--;
                }
                if (parent && node) {
                    removeJoints(model, parent, true);
                }
            }
        }
    }
}

// the joints below parent fly off as debris (jointShatterIntoDebris), then the breakable ones are deleted
void cExplosion::shatterJoints(cAnimatedModel* model, sContactNode* parent, void* query) {
    treeWalk(reinterpret_cast<sTreeNode*>(parent->mpSecond), (void (*)(sTreeNode*, sTreeNode*, void*))jointShatterIntoDebris,
             reinterpret_cast<sTreeNode*>(parent), query);
    removeJoints(model, parent, false);
}

extern "C" void explosionCreateGlobalState() {
    gExplosionGlobals = new (gGameTag, 0) sExplosionGlobals;
}

// after loading: the sprites of the two textures, the flags whose asset is missing dropped, the effect light's size
// clamped to two steps, bit 0x800000 when a damage amount counts
void sExplodeBase::onLevelLoaded() {
    if (mBoomSoundBase && !mBoomSoundBase->isStationary()) {
        mBoomSoundBase->mFlags |= 0x10;
    }
    if (mGroundGlowTexturePtr) {
        mpGroundGlowSprite = static_cast<sSprite*>(spriteFindByTexture(mGroundGlowTexturePtr));
        if (!mpGroundGlowSprite) {
            void* memory = spriteFreelistTake(0x4C);
            if (memory) {
                memory = spriteConstructFromTexture(memory, mGroundGlowTexturePtr);
            }
            mpGroundGlowSprite = static_cast<sSprite*>(memory);
        }
        if (mpGroundGlowSprite) {
            spriteSetKind(mpGroundGlowSprite, 0, 2);
            spriteSetKind(mpGroundGlowSprite, 1, 2);
            spriteSetLayerWrap(mpGroundGlowSprite, 0, 5);
            spriteSetLayerWrap(mpGroundGlowSprite, 1, 5);
        }
    }
    if (mScorchTexturePtr) {
        mpScorchSprite = static_cast<sSprite*>(spriteFindByTexture(mScorchTexturePtr));
        if (!mpScorchSprite) {
            void* memory = spriteFreelistTake(0x4C);
            if (memory) {
                memory = spriteConstructFromTexture(memory, mScorchTexturePtr);
            }
            mpScorchSprite = static_cast<sSprite*>(memory);
        }
        if (mpScorchSprite) {
            spriteSetKind(mpScorchSprite, 0, 1);
            spriteSetKind(mpScorchSprite, 1, 1);
            spriteSetLayerWrap(mpScorchSprite, 0, 5);
            spriteSetLayerWrap(mpScorchSprite, 1, 5);
        }
    }
    if ((mObjFlags & 0x4407) && !mFragmentType) {
        mObjFlags &= ~0x4407;
    }
    if ((mObjFlags & 0x20) && !mGroundGlowTexturePtr) {
        mObjFlags &= ~0x20;
    }
    if ((mObjFlags & 0x200) && !mScorchTexturePtr) {
        mObjFlags &= ~0x200;
    }
    if (mEffectLightDuration && mEffectLightRadius > 0.0f) {
        if (mEffectLightRadius > 30.0f) {
            mEffectLightDuration = 45;
            mEffectLightRadius = 80.0f;
        } else {
            mEffectLightDuration = 30;
            mEffectLightRadius = 25.0f;
        }
    }
    int damage = 0;
    if (mDamageType[0]) {
        damage = mDamageAmount[0];
    }
    if (mDamageType[1]) {
        damage += mDamageAmount[1];
    }
    if (mDamageType[2]) {
        damage += mDamageAmount[2];
    }
    if (mDamageType[3]) {
        damage += mDamageAmount[3];
    }
    if (damage) {
        mObjFlags |= 0x800000;
    }
}

// placed at a position, upright
cExplosion::cExplosion(const sExplodeBase* def, const sVector4* position, cWorldObject* owner, u32 flags, const cObjectId* id,
                       int extraExplosionIndex, int scale, f32 value)
    : mScale(1.0f), mBlastRadius(1.0f), mFlashAlpha(0.0f), mFlashAlphaStep(0.0f), mWaveAlpha(0.0f), mpGroundGlowDecal(0), mpDetachedJoint(0), mpDetachedJointParent(0), mExtraExplosionTimer(0.0f),
      mExplosionState(0), mLight(position, &def->mEffectLightColour.r, def->mEffectLightRadius, 0.0f),
      mLightFramesLeft(def->mEffectLightDuration), mDamageFactor(1.0f), mRadiusFactor(1.0f), mHitObjectCount(0), mpTarget(0), mpWeapon(0) {
    psCopyMtx44(&mRight, &gIdentityMatrix);
    psCopyVec4(&mPosition, position);
    mPosition.w = 1.0f;
    sDamageSource::mSourceId = *id;
    psCopyVec4(&mDamagePosition, position);
    mDamageScale = gExplosionScale;
    mScale *= mDamageScale;
    setUp(def, owner, flags, extraExplosionIndex, scale, value);
}

static inline const sVector4* translationOf(const sMatrix* matrix) {
    return &matrix->mRow[3];
}

// placed by a matrix
#pragma opt_propagation off
cExplosion::cExplosion(const sExplodeBase* def, const sMatrix* matrix, cWorldObject* owner, u32 flags, const cObjectId* id,
                       int extraExplosionIndex, int scale, f32 value)
    : mScale(1.0f), mBlastRadius(1.0f), mFlashAlpha(0.0f), mFlashAlphaStep(0.0f), mWaveAlpha(0.0f), mpGroundGlowDecal(0), mpDetachedJoint(0), mpDetachedJointParent(0), mExtraExplosionTimer(0.0f),
      mExplosionState(0), mLight(translationOf(matrix), &def->mEffectLightColour.r, def->mEffectLightRadius, 0.0f),
      mLightFramesLeft(def->mEffectLightDuration), mDamageFactor(1.0f), mRadiusFactor(1.0f), mHitObjectCount(0), mpTarget(0), mpWeapon(0) {
    psCopyMtx44(&mRight, matrix);
    sDamageSource::mSourceId = *id;
    psCopyVec4(&mDamagePosition, &matrix->mRow[3]);
    mDamageScale = gExplosionScale;
    mScale *= mDamageScale;
    setUp(def, owner, flags, extraExplosionIndex, scale, value);
}
#pragma opt_propagation reset

// the explosion's world object through a reference
inline cWorldObject& asWorldObject(cExplosion& explosion) {
    return explosion;
}

// the constructors' common part: the underwater type below the water, the camera's fade nearby, the owner's damage
// bookkeeping (explosionDetonate), an empty model and the effect light on the models in its reach
void cExplosion::setUp(const sExplodeBase* def, cWorldObject* owner, u32 flags, int extraExplosionIndex, int scale, f32 value) {
    gExplosionCount++;
    mpDef = def;
    if (mPosition.y < 0.0f) {
        mPosition.y = objectProbeGroundHeight(&asWorldObject(*this));
        mDamagePosition.y = mPosition.y;
    }
    if (mpDef->mUnderwaterExplosionType) {
        f32 water = objectQueryGroundHeight(&asWorldObject(*this));
        if (mPosition.y < 2.0f + water || owner->isKindOf(&cWaterVehicle::sClass)) {
            if (objectProbeGroundHeight(&asWorldObject(*this)) < water) {
                mpDef = mpDef->mUnderwaterExplosionType;
            }
        }
    }
    if (mpDef->mObjFlags & 0x8000) {
        psCopyVec4(&mRight, &gAxisX);
        psCopyVec4(&mUp, &gAxisY);
        psCopyVec4(&mForward, &gAxisZ);
    }
    cCamera* camera = cameraFindNearestToPosition(&mPosition, 0);
    if (camera) {
        sVector4 offset = psSub3(camera->mPosition, mPosition);
        if (psLengthSq3(&offset) < 400.0f) {
            addFade(0.08f);
        }
    }
    mNextExplosionTimer = value;
    mExtraExplosionIndex = extraExplosionIndex;
    if (owner) {
        if ((s32)sDamageSource::mSourceId.mValue == gNoObject[0]) {
            sDamageSource::mSourceId.mValue = mId;
        }
        if (mpDef->mObjFlags & 0x10000) {
            mExplosionState = 0;
            if (owner->getMaterial()) {
                owner->getMaterial()->setBlastFlag();
            }
            mOwnerId.mValue = owner->mId;
        } else {
            explosionDetonate(this, owner, flags, reinterpret_cast<const sExplosionScale*>(scale));
            if (!(mpDef->mObjFlags & 0x20000) && owner->getMaterial()) {
                owner->getMaterial()->setBlastFlag();
            }
        }
    } else {
        explosionDetonate(this, 0, flags, reinterpret_cast<const sExplosionScale*>(scale));
    }
    mpModel = static_cast<cAnimatedModel*>(new cModelInstance(this));
    if (mpModel) {
        modelSetShapeFlags(mpModel, 0);
        psCopyVec4(mpModel->pad_40, &gOrigin);              // the model's bounding sphere centre (+0x40)
    } else {
        mFlags = 0x80100;
    }
    mFlags |= flags;
    mLightFramesLeft = mpDef->mEffectLightDuration;
    mLight.mRange = mpDef->mEffectLightRadius;
    if (mLightFramesLeft && mLight.mRange > 0.0f) {
        sVector4 sphere;
        psCopyVec4Pairs(sphere, &mPosition);
        sphere.w = mLight.mRange;
        worldQuerySphere(gWorld, &sphere, -1, (bool (*)(sVector4*, void*))modelAddLightCallback, &mLight, 3);
    }
}

// mNextExplosionType1 at mNextExplosion1Probability percent, else mNextExplosionType2
sExplodeBase* cExplosion::chooseNextExplosionType() {
    s32 probability = mpDef->mNextExplosion1Probability;
    if (randomU32Below(100) <= probability) {
        return mpDef->mNextExplosionType1;
    }
    return mpDef->mNextExplosionType2;
}

// treeWalk callback: adds the mean box edge of each joint below the root (kind 1 left out) to the sum
extern "C" void jointAddBoxSize(sContactNode* node, sContactNode* parent, sJointSizeSum* sum) {
    if (parent) {
        sContactInfo* info = node->mpInfo;
        if (info->mKind != 1) {
            f32 height = info->mBox.mMax.y - info->mBox.mMin.y;
            f32 width = info->mBox.mMax.x - info->mBox.mMin.x;
            sum->mCount++;
            f32 mean = height + (width + height);
            mean /= 3.0f;
            sum->mSum += mean;
        }
    }
}

// shatterJoints' query (the walk's third argument)
struct sShatterQuery {
  cWorldObject* mpOwner;          // its moving component's velocity is added to every piece's
  f32 mSpeed;                     // the pieces' speed before the 0.9 .. 1.1 spread and the joint's size
  u8 mTintAndFlag;                // the pieces take mColour and object flag 0x400000
  u8 mTint;                       // the pieces take mColour
  u8 pad_0A[2];
  u8 mColour[4];
  s32 mTrailCount;                // pieces still to start with a trail (counted down)
  const cIncidentalBase* mpType;  // the debris definition
};

extern cDebrisPoolList gDebrisPoolList;                                      // the debris pool (cPoolListRegistry: 100 of 0xF0)

// The constructors' last argument as explosionDetonate reads it (setUp passes it on as an int)
struct sExplosionScale {
  f32 mRadiusFactor;               // to mRadiusFactor
  f32 mDamageFactor;                      // to mDamageFactor
  f32 mFullDamageFactor;                      // mDamageRatio = mDamageFactor / mFullDamageFactor
};

// jointDetachLeafAsDebris's query: the joint it picks, the debris type, the piece made from it
struct sDebrisQuery {
  sContactNode* mpNode;
  const cIncidentalBase* mpType;
  cIncidental* mpPiece;
};

extern "C" void modelDeleteJointTree(cModelInstance* model);              // (cModelInstance)

// the world object of a piece that is known to exist (no null test)
inline cWorldObject& pieceObject(cIncidental& piece) {
    return piece;
}

// v turned about x by the angle of s / c
static inline void turnYZ(sVector4& v, f32 s, f32 c) {
    f32 y = v.y;
    f32 z = v.z;
    v.y = c * y - s * z;
    v.z = s * y + c * z;
}

// child taken out of parent's list of children
static inline void nodeUnlinkChild(sContactNode* parent, sContactNode* child) {
    sContactNode* node = parent->mpSecond;
    if (node == child) {
        parent->mpSecond = node->mpFirst;
        child->mpFirst = 0;
        return;
    }
    while (node) {
        if (node->mpFirst == child) {
            node->mpFirst = child->mpFirst;
            child->mpFirst = 0;
            return;
        }
        node = node->mpFirst;
    }
}

// the owner's side of an explosion. With mExtraExplosionIndex the explosion is moved by a random offset within its blast;
// the scale and the owner id are set; with the owner's model: the debris of the joints (mObjFlags 1 / 4: shattered and
// deleted, 2: one joint as a piece thrown up from the owner), 0x400: one piece of the whole tree, 0x4000: the owner's
// wreck as a piece, which then owns the blast; 0x80 tints the owner. Then the extra explosions (all at once without a
// delay, else the delay is kept), the next explosion type and the boom sound
extern "C" void explosionDetonate(cExplosion* self, cWorldObject* owner, u32 flags, const sExplosionScale* scale) {
    sVector4 offset;
    sVector4 lifted;
    sDebrisQuery debris;
    sVector4 position;
    self->mExplosionState = 2;
    psCopyVec4(&self->mNextPosition, &self->mPosition);
    if (self->mExtraExplosionIndex) {
        offset = gOrigin;
        offset.z = randomFloatBelow(explosionGetMaxBlastRadius(self) + explosionGetMinBlastRadius(self));
        f32 s;
        f32 c;
        f32 angle = randomFloatBelow(6.2831855f);
        s = sin(angle);
        c = cos(angle);
        turnXZ(offset, s, c);
        psAddVec3To(&self->mPosition, &offset);
    }
    self->mScale = self->mDamageScale;
    self->mBlastRadius = explosionGetMinBlastRadius(self);
    if (owner) {
        if (self->mpDef->mObjFlags & 8) {
            self->mBlastRadius = 1.0f;
            if (self->mBlastRadius < explosionGetMinBlastRadius(self)) {
                self->mScale = self->mDamageScale;
                self->mBlastRadius = explosionGetMinBlastRadius(self);
            } else {
                self->mScale = self->mBlastRadius * self->mDamageScale / explosionGetMinBlastRadius(self);
            }
        }
        if (scale) {
            self->mDamageFactor = scale->mDamageFactor;
            self->mRadiusFactor = scale->mRadiusFactor;
            self->mDamageRatio = scale->mDamageFactor / scale->mFullDamageFactor;
        } else {
            self->mDamageRatio = 1.0f;
        }
        self->mOwnerId.mValue = owner->mId;
        cAnimatedModel* model = owner->getRenderable()->getModel();
        if (model) {
            explosionAttachTaggedEffect(self, self, model->mpNode, defOf(self)->mTaggedEffectBase[0]);
            if (owner->mFlags & 0x20000) {
                model->placeJoints();
                owner->mFlags &= ~0x20000;
            }
            sShatterQuery query;
            query.mpOwner = owner;
            query.mpType = self->mpDef->mFragmentType;
            u32 flagged = (self->mpDef->mObjFlags >> 7) & 1;
            query.mTint = 1;
            query.mTintAndFlag = flagged;
            query.mTrailCount = self->mpDef->mNumFragmentTrails;
            query.mColour[0] = gExplosionDiffuseColour.r;
            query.mColour[1] = gExplosionDiffuseColour.g;
            query.mColour[2] = gExplosionDiffuseColour.b;
            query.mColour[3] = gExplosionDiffuseColour.a;
            const sExplodeBase* def = self->mpDef;
            if (def->mWaveTime) {
                query.mSpeed = (explosionGetMaxBlastRadius(self) - explosionGetMinBlastRadius(self)) / def->mWaveTime;
            } else {
                query.mSpeed = explosionGetMaxBlastRadius(self) + explosionGetMinBlastRadius(self);
            }
            if (self->mpDef->mObjFlags & 5) {
                if (model->mpNode) {
                    gJointSizeSum.mSum = 0.0f;
                    gJointSizeSum.mCount = 0;
                    treeWalk(reinterpret_cast<sTreeNode*>(model->mpNode), (void (*)(sTreeNode*, sTreeNode*, void*))jointAddBoxSize, 0,
                             &gJointSizeSum);
                    if (gJointSizeSum.mCount) {
                        gJointSizeSum.mSum /= (f32)gJointSizeSum.mCount;
                    }
                    if (self->mpDef->mObjFlags & 4) {
                        if (self->mpDetachedJoint) {
                            self->shatterJoints(model, self->mpDetachedJoint, &query);
                        } else {
                            self->shatterJoints(model, reinterpret_cast<sContactNode*>(model->mpNode), &query);
                            self->removeJointsBelow(model, owner->getMaterial()->getNumLeftBehindCollisionNodes());
                        }
                    } else {
                        if (owner->getBody()) {
                            treeWalk(reinterpret_cast<sTreeNode*>(model->mpNode), (void (*)(sTreeNode*, sTreeNode*, void*))jointShatterIntoDebris, 0,
                                     &query);
                        }
                        modelDeleteJointTree(model);
                        if (owner->getMaterial()) {
                            owner->getMaterial()->setDestroyed();
                        }
                    }
                }
            } else if (self->mpDef->mObjFlags & 2) {
                debris.mpNode = 0;
                debris.mpType = 0;
                debris.mpPiece = 0;
                if (self->mpDetachedJoint) {
                    sContactNode* hit = self->mpDetachedJoint;
                    if (hit->mpInfo && !hit->mpSecond) {
                        if (hit->mpInfo->mKind) {
                            self->mpDetachedJoint = 0;
                        }
                    } else {
                        self->mpDetachedJoint = 0;
                    }
                }
                if (self->mpDetachedJoint) {
                    nodeUnlinkChild(self->mpDetachedJointParent, self->mpDetachedJoint);
                    psCopyVec4(&self->mpDetachedJoint->mLocalPosition, &gOrigin);
                    debris.mpPiece = new (gDebrisPoolList.alloc(0xF0))
                        cIncidental(self->mpDef->mFragmentType, reinterpret_cast<const cModelNode*>(self->mpDetachedJoint), 0, 1);
                    delete static_cast<cJoint*>(self->mpDetachedJoint);
                } else {
                    debris.mpType = self->mpDef->mFragmentType;
                    treeWalk(reinterpret_cast<sTreeNode*>(model->mpNode), jointDetachLeafAsDebris, 0,
                             &debris);
                    if (debris.mpNode) {
                        delete static_cast<cJoint*>(debris.mpNode);
                    }
                }
                if (debris.mpPiece) {
                    cWorldObject* body = reinterpret_cast<cWorldObject*>(pieceObject(*debris.mpPiece).getBody());
                    psCopyMtx44(&self->mRight, &body->mRight);
                    sVector4 away = psSub3(self->mPosition, reinterpret_cast<cWorldObject*>(owner->getBody())->mPosition);
                    psCopyVec4Pairs(lifted, &away);
                    lifted.y += 5.0f;
                    psCopyVec4(&debris.mpPiece->mVelocity, &lifted);
                    if (owner->getVelocityInterface()) {
                        psAddVec3To(&debris.mpPiece->mVelocity, static_cast<cMovingComponent*>(owner->getVelocityInterface())->getVelocity());
                    }
                }
            }
            if ((self->mpDef->mObjFlags & 0x400) && model->mpNode) {
                cIncidental* piece = new (gDebrisPoolList.alloc(0xF0))
                    cIncidental(self->mpDef->mFragmentType, reinterpret_cast<const cModelNode*>(model->mpNode), 0, 1);
                if (piece) {
                    psCopyVec4(&piece->mVelocity, &gOrigin);
                    piece->mVelocity.z = explosionGetMinBlastRadius(self);
                    f32 s;
                    f32 c;
                    f32 angle = randomFloatBelow(6.2831855f);
                    s = sin(angle);
                    c = cos(angle);
                    turnXZ(piece->mVelocity, s, c);
                    piece->mVelocity.y = randomFloatBelow(explosionGetMinBlastRadius(self));
                    if (owner->getMaterial()) {
                        modelDeleteJointTree(model);
                        owner->getMaterial()->setDestroyed();
                    }
                }
            }
            if ((self->mpDef->mObjFlags & 0x4000) &&
                (!owner->getMaterial() || !(owner->getMaterial()->getMaterialFlags() & 7))) {
                cModelInstance* wreck = new cModelInstance(model->mpResource, self, 0);
                if (owner->mFlags & 0x20000) {
                    model->placeJoints();
                    owner->mFlags &= ~0x20000;
                }
                cIncidental* piece = new (gDebrisPoolList.alloc(0xF0))
                    cIncidental(self->mpDef->mFragmentType, static_cast<cAnimatedModel*>(wreck),
                                 &reinterpret_cast<cWorldObject*>(owner->getBody())->mRight, 0, 1);
                if (piece) {
                    if (owner->getMaterial()) {
                        piece->mpNewModel = owner->getMaterial()->getDeadModel();
                    }
                    cWorldObject* from = reinterpret_cast<cWorldObject*>(owner->getBody());
                    cWorldObject* to = reinterpret_cast<cWorldObject*>(pieceObject(*piece).getBody());
                    psCopyMtx44(&to->mRight, &from->mRight);
                    sVector4 away = psSub3(reinterpret_cast<cWorldObject*>(owner->getBody())->mPosition, self->mPosition);
                    psCopyVec4(&piece->mVelocity, &away);
                    normalizeXyzNewton(piece->mVelocity);
                    psScaleVec4InPlace(&piece->mVelocity, explosionGetMinBlastRadius(self));
                    piece->mVelocity.y += randomFloatBelow(explosionGetMaxBlastRadius(self));
                    piece->mVelocity.y = 2.0f * explosionGetMaxBlastRadius(self) + piece->mVelocity.y;
                    f32 s;
                    f32 c;
                    f32 angle = randomFloatBelow(6.2831855f);
                    s = sin(angle);
                    c = cos(angle);
                    turnXZ(piece->mVelocity, s, c);
                    angle = randomFloatBelow(0.34906584f);  // the wreck's tilt range: 20 degrees
                    s = sin(angle);
                    c = cos(angle);
                    turnYZ(piece->mVelocity, s, c);
                    if (owner->getVelocityInterface()) {
                        psAddVec3To(&piece->mVelocity, static_cast<cMovingComponent*>(owner->getVelocityInterface())->getVelocity());
                    }
                    if (owner->getMaterial()) {
                        owner->getMaterial()->setDestroyed();
                    }
                    owner = piece;
                    sNoObjectId id = reinterpret_cast<const sNoObjectId&>(piece->mId);
                    explosionSetBlastOwner(self, &id);
                }
            }
        }
    }
    if (self->mpDef->mObjFlags & 0x80) {
        owner->mLightColour[0] = gExplosionDiffuseColour.r;
        owner->mLightColour[1] = gExplosionDiffuseColour.g;
        owner->mLightColour[2] = gExplosionDiffuseColour.b;
        owner->mLightColour[3] = gExplosionDiffuseColour.a;
        owner->mFlags |= 0x400000;
    }
    if (self->mpDef->mNumExtraExplosions > self->mExtraExplosionIndex && self->mpDef->mExtraExplosionDelay == 0.0f) {
        position = self->mPosition;
        for (u8 i = 0; i < self->mpDef->mNumExtraExplosions; i++) {
            const sExplodeBase* def = self->mpDef;   // before the id's store: the loop test's load, not a new one
            cObjectId id;
            id.mValue = self->sDamageSource::mSourceId.mValue;
            explosionSpawnAtPosition(self->mpDef, &self->mNextPosition, owner, flags, &id, def->mNumExtraExplosions, 0, -1.0f);
        }
        self->mExtraExplosionTimer = -1.0f;
    } else if (self->mExtraExplosionIndex < self->mpDef->mNumExtraExplosions) {
        self->mExtraExplosionTimer = self->mpDef->mExtraExplosionDelay;
    } else {
        self->mExtraExplosionTimer = 0.0f;
    }
    sExplodeBase* next = self->chooseNextExplosionType();
    if (next) {
        if (next->mNextExplosionDelay == 0.0f) {
            cObjectId id;
            id.mValue = self->sDamageSource::mSourceId.mValue;
            explosionSpawnAtPosition(next, &self->mNextPosition, owner, flags, &id, 0, 0, 0.0f);
            self->mNextExplosionTimer = -1.0f;
        } else if (self->mNextExplosionTimer == 0.0f) {
            self->mNextExplosionTimer = next->mNextExplosionDelay;
        }
    }
    cSoundBase* boom = self->mpDef->mBoomSoundBase;
    if (boom && !boom->mHasLoop) {
        soundPlay(boom, 0x45585030, 0, &self->mPosition, 0, 0, 0, 0);
    }
}

// a joint's size against the mean of the model's joints (gJointSizeSum), 0.2 .. 5; 1 for a joint without a box
extern "C" f32 contactNodeRelativeJointSize(sContactNode* node) {
    f32 scale = 1.0f;
    sContactInfo* info = node->mpInfo;
    if (info) {
        f32 height = info->mBox.mMax.y - info->mBox.mMin.y;
        f32 width = info->mBox.mMax.x - info->mBox.mMin.x;
        f32 size = height + (width + height);
        if (size) {
            f32 ratio = gJointSizeSum.mSum / (size / 3.0f);
            scale = clampByOd(ratio, 0.2f, 5.0f);
        }
    }
    return scale;
}

// v turned about y by the angle
static inline void turnAboutY(sVector4* v, f32 angle) {
    f32 s = sin(angle);
    f32 c = cos(angle);
    f32 x = v->x;
    f32 z = v->z;
    v->z = c * z - s * x;
    v->x = s * z + c * x;
}
// treeWalk's callback of shatterJoints: a joint whose contact kind breaks off (objtagExplodeFlag) becomes a
// piece of debris (0xF0 from gDebrisPoolList) flying away from the parent joint at the query's speed (0.9 .. 1.1 times,
// times the joint's relative size), plus the owner's velocity; a downward part turned up at a quarter of its size,
// then turned by up to +-15 degrees about x and about y; a piece without a model is deleted again
extern "C" void jointShatterIntoDebris(sContactNode* node, sContactNode* parent, sShatterQuery* query) {
    f32 y;
    if (!parent) {
        return;
    }
    const cModelNode* model = reinterpret_cast<const cModelNode*>(node);
    if (node && node->mpInfo && objtagExplodeFlag(node->mpInfo->mKind)) {
        cIncidental* piece;
        if (query->mTrailCount) {
            piece = new (gDebrisPoolList.alloc(0xF0)) cIncidental(query->mpType, model, 0, 1);
            query->mTrailCount--;
        } else {
            piece = new (gDebrisPoolList.alloc(0xF0)) cIncidental(query->mpType, model, 0, 0);
        }
        if (piece && piece->mpModel) {
            sVector4 away = psSub3(reinterpret_cast<cWorldObject*>(piece->getBody())->mPosition, parent->mTransform.mRow[3]);
            psCopyVec4(&piece->mVelocity, &away);
            if (psLengthSq3(&piece->mVelocity) > 0.0f) {
                normalizeXyzNewton(piece->mVelocity);
            }
            f32 speed = query->mSpeed * (0.9f + randomFloatBelow(0.2f));
            speed *= contactNodeRelativeJointSize(reinterpret_cast<sContactNode*>(piece->mpModel->mpNode));
            psScaleVec4InPlace(&piece->mVelocity, speed);
            if (query->mpOwner->getVelocityInterface()) {
                psAddVec3To(&piece->mVelocity, static_cast<cMovingComponent*>(query->mpOwner->getVelocityInterface())->getVelocity());
            }
            if (piece->mVelocity.y < 0.0f) {
                piece->mVelocity.y = 0.25f * -piece->mVelocity.y;
            }
            f32 s;
            f32 c;
            f32 angle = randomFloatBelow(0.5235988f) - 0.2617994f;
            s = sin(angle);
            c = cos(angle);
            y = piece->mVelocity.y;
            f32 z = piece->mVelocity.z;
            piece->mVelocity.y = c * y - s * z;
            piece->mVelocity.z = s * y + c * z;
            turnAboutY(&piece->mVelocity, randomFloatBelow(0.5235988f) - 0.2617994f);
            if (query->mTint) {
                piece->mLightColour[0] = query->mColour[0];
                piece->mLightColour[1] = query->mColour[1];
                piece->mLightColour[2] = query->mColour[2];
                piece->mLightColour[3] = query->mColour[3];
            }
            if (query->mTintAndFlag) {
                piece->mLightColour[0] = query->mColour[0];
                piece->mLightColour[1] = query->mColour[1];
                piece->mLightColour[2] = query->mColour[2];
                piece->mLightColour[3] = query->mColour[3];
                piece->mFlags |= 0x400000;
            }
        } else if (piece) {
            delete piece;
        }
    }
}

// the effect object at +0xB4 is released when it still points back here; one explosion fewer (gExplosionCount)
cExplosion::~cExplosion() {
    if (mpGroundGlowDecal) {
        if (mpGroundGlowDecal->mpOwner == this) {
            mpGroundGlowDecal->release();
        }
        mpGroundGlowDecal = 0;
    }
    gExplosionCount--;
}

// What worldQuerySphere reports to the blast's callback: the reported sphere first, the object hit at +0x20
struct sBlastQueryHit {
  u8 pad_00[0x20];
  cWorldObject* mpObject;
};

extern "C" void* unitFindCoverAgainst(cUnit* unit, const sVector4* position);              // cUnit
extern f32 gFrameRate;                                                // the frame rate

// the push along a copy of the direction
static inline void pushAlong(cUnit* unit, cExplosion* self, f32 force, sVector4 direction) {
    unit->applyBlast(reinterpret_cast<cReflect*>(self), force, &direction);
}

// the blast's sphere query callback: an object that is not the explosion itself and has a collision
// shape; unless it is the owner, it takes the damage once (when the definition does damage, flag 0x800000)
// if the blast sphere touches it: full inside the least radius, falling to 0 at the greatest; a unit spared by its
// projectile owner, a remote unit in a network game (but for a weapon with flag 0x2000), a unit unitFindCoverAgainst shields,
// a submerged water vehicle (scaled unless the blast is underwater) and anything but a submerged one for DAMAGEONLYSUBMERGED;
// the unit at mProbeMask counts the hit for its owner. Then the push (troops by the troop force factor) along the
// direction from the explosion, and with LIGHTOBJECTS the object's light. Always true (go on with the query)
extern "C" bool explosionBlastQueryCallback(sBlastQueryHit* hit, void* user, f32 distanceSq) {
    cExplosion* self = static_cast<cExplosion*>(user);
    int apply;
    if (hit) {
        cWorldObject* object = hit->mpObject;
        if (object != static_cast<cWorldObject*>(self) && object->getHitTestInterface()) {
            if ((s32)object->mId != (s32)self->mOwnerId.mValue) {
                const sExplodeBase* def = self->mpDef;
                u32 shapeFlags = object->getRenderable()->getModel()->mShapeFlags;
                if (shapeFlags & def->mCollideWith) {
                    u8 i;
                    u32 fresh = (self->mpDef->mObjFlags >> 23) & 1;
                    if (fresh) {
                        for (i = 0; i < self->mHitObjectCount; i++) {
                            s32 hitId = (s32)self->mHitObjects[i].mValue;
                            if (hitId == (s32)object->mId) {
                                fresh = 0;
                                break;
                            }
                        }
                    }
                    if (fresh) {
                        if (self->mHitObjectCount < 16) {
                            self->mHitObjects[self->mHitObjectCount].mValue = object->mId;
                            self->mHitObjectCount++;
                        }
                        sVector4 sphere;
                        psCopyVec4Pairs(sphere, &self->mPosition);
                        sphere.w = explosionGetMaxBlastRadius(self);
                        if (reinterpret_cast<sSphereTest*>(object->getHitTestInterface())->touchesSphere(&sphere, reinterpret_cast<const sVector4*>(hit))) {
                            f32 distance = psSqrtNewton(distanceSq) - object->getRenderable()->getModel()->mBoundingRadius;
                            f32 damage;
                            if (distance < explosionGetMinBlastRadius(self)) {
                                damage = 1.0f;
                            } else {
                                const sExplodeBase* blast = self->mpDef;
                                damage = 1.0f - (distance - blast->mMinBlastRadius) / (blast->mMaxBlastRadius - blast->mMinBlastRadius);
                            }
                            damage *= self->mDamageScale;
                            if (damage > 0.0f) {
                                if (object->getMaterial()) {
                                    apply = 1;
                                    if (object->isKindOf(&cUnit::sClass)) {
                                        cObjectId owner = *reinterpret_cast<const cObjectId*>(&self->mOwnerId);
                                        cObjectHeader* found = cReflectionManager::get().findObject(owner);
                                        cObject* sender = found ? static_cast<cObject*>(found) : 0;
                                        if (sender->isKindOf(&cProjectile::sClass)) {
                                            if (static_cast<cUnit*>(object)->isFriendlyProjectile(static_cast<cProjectile*>(sender))) {
                                                apply = 0;
                                            }
                                            cWeapon* weapon = reinterpret_cast<cWeapon*>(self->mpWeapon);
                                            u32 flag = weapon ? (weapon->mpType->Flags & 0x2000) : 0;
                                            bool anyway = flag != 0;
                                            if (gGame.mIsNetworkGame && static_cast<cUnit*>(object)->mRemote && !anyway) {
                                                apply = 0;
                                            }
                                        }
                                        if (unitFindCoverAgainst(static_cast<cUnit*>(object), &self->mPosition)) {
                                            apply = 0;
                                            damage = 0.0f;
                                        }
                                    }
                                    int submerged = 0;
                                    if (object->isKindOf(&cWaterVehicle::sClass) && static_cast<cWaterVehicle*>(object)->mSubmerged > 0.9f) {
                                        submerged = 1;
                                        if (!(self->mpDef->mObjFlags & EXPLODEFLAG_UNDERWATER)) {
                                            damage *= self->mpDef->mUnderwaterDamageFactor;
                                        }
                                    }
                                    if ((self->mpDef->mObjFlags & EXPLODEFLAG_DAMAGEONLYSUBMERGED) && !submerged) {
                                        apply = 0;
                                        damage = 0.0f;
                                    }
                                    if (apply) {
                                        cObject* attacker = static_cast<cWorldObject*>(self);
                                        object->getMaterial()->takeDamage(damage * explosionGetDamageFactor(self), attacker, 0, 0, 0);
                                        if (object == reinterpret_cast<cWorldObject*>(self->mpTarget)) {
                                            cObjectHeader* found = cReflectionManager::get().findObject(self->mSourceId);
                                            cObject* sender = found ? static_cast<cObject*>(found) : 0;
                                            if (sender && sender->isKindOf(&cUnit::sClass)) {
                                                static_cast<cUnit*>(sender)->incrementWeaponCounter(self->mpTarget, reinterpret_cast<cAttachedWeapon*>(self->mpWeapon));
                                            }
                                        }
                                    }
                                }
                                if (damage > 0.0f) {
                                    sProbeBody* from = static_cast<cWorldObject&>(*self).getBody();
                                    sProbeBody* to = object->getBody();
                                    sVector4 direction = psSub3(*reinterpret_cast<const sVector4*>(to->mTransform[3]),
                                                                    *reinterpret_cast<const sVector4*>(from->mTransform[3]));
                                    f32 length = psSqrtNewton(psLengthSq3(&direction));
                                    if (length > 1e-6f) {
                                        f32 inverse = 1.0f / length;
                                        direction.x *= inverse;
                                        direction.y *= inverse;
                                        direction.z *= inverse;
                                    } else {
                                        direction.z = 0.0f;
                                        direction.y = 0.0f;
                                        direction.x = 0.0f;
                                    }
                                    if (object->isKindOf(&cCharacter::sClass)) {
                                        damage *= self->mpDef->mTroopForceFactor;
                                    }
                                    if (object->isKindOf(&cUnit::sClass)) {
                                        cObjectId owner = *reinterpret_cast<const cObjectId*>(&self->mOwnerId);
                                        cObjectHeader* found = cReflectionManager::get().findObject(owner);
                                        cObject* sender = found ? static_cast<cObject*>(found) : 0;
                                        int push = 1;
                                        if (sender->isKindOf(&cProjectile::sClass) &&
                                            static_cast<cUnit*>(object)->isFriendlyProjectile(static_cast<cProjectile*>(sender))) {
                                            push = 0;
                                        }
                                        if (push) {
                                            pushAlong(static_cast<cUnit*>(object), self,
                                                      1.25f * (damage * explosionGetMaxBlastRadius(self)), direction);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if ((self->mpDef->mObjFlags & EXPLODEFLAG_LIGHTOBJECTS) && object->getBody()) {
                const sExplodeBase* light = self->mpDef;
                f32 flashTime = light->mFlashTime;
                f32 frameRate = gFrameRate;
                u8 frames = flashTime * frameRate;
                object->getBody()->applyExplosionLight(&light->mLightColour, &self->mPosition, frames, explosionGetMinBlastRadius(self), distanceSq);
            }
        }
    }
    return true;
}

// ---- the explosion's accessors and spawners ----

extern cExplosionPoolList gExplosionPoolList;                                      // the explosions' pool (cPoolListRegistry: 200 of 0x1D0)

extern "C" int explodeGetObjFlags(sExplodeBase* explode) {
    return explode->mObjFlags;
}

extern cDebrisPoolList gDebrisPoolList;                                      // the debris pieces' pool (cPoolListRegistry: 100 of 0xF0)
f32 randomFloatBelow(f32 limit);

// a joint walk callback: the first childless joint of kind 0 (a quarter of the time) comes off its parent and
// becomes a debris piece of the query's type, at the model's origin
extern "C" void jointDetachLeafAsDebris(sTreeNode* treeNode, sTreeNode* treeParent, void* data) {
    sContactNode* node = reinterpret_cast<sContactNode*>(treeNode);
    sContactNode* parent = reinterpret_cast<sContactNode*>(treeParent);
    sDebrisQuery* query = static_cast<sDebrisQuery*>(data);
    if (parent && !query->mpPiece && !node->mpInfo->mKind && !node->mpSecond && randomFloatBelow(1.0f) < 0.25f) {
        sContactNode* child = parent->mpSecond;
        if (child == node) {
            parent->mpSecond = child->mpFirst;
            node->mpFirst = 0;
        } else {
            while (child) {
                if (child->mpFirst == node) {
                    child->mpFirst = node->mpFirst;
                    node->mpFirst = 0;
                    break;
                }
                child = child->mpFirst;
            }
        }
        psCopyVec4(&node->mLocalPosition, &gOrigin);
        cFixedPoolListBase* pool = &gDebrisPoolList;
        query->mpPiece = new (pool->alloc(0xF0)) cIncidental(query->mpType, reinterpret_cast<cModelNode*>(node), 0, 1);
        query->mpNode = node;
    }
}

extern "C" {
const sExplodeBase* explosionGetDef(cExplosion* self);
cWorld* getWorld();
void* fixedPoolListAlloc(u32 size, cFixedPoolListBase* pool);
cEffectManager* getEffectManager();
void vec2Init(sVector2* vector, f32 x, f32 y);
void probeHitInit(cProbeHit* hit);
sVector4* probeHitGetNormal(cProbeHit* hit);

cObjectId* __ct__12cObjectIdRefFPCl(cObjectId* out, const s32* id);
void vec4Copy(sVector4* dst, const sVector4* src);
sVector4 vec3Add(const sVector4& a, const sVector4& b);
void vec3AddInPlace(sVector4* a, const sVector4* b);

void matrixCopyByFloats(cMatrix4x4* copy, const cMatrix4x4* source);

void matrixLayOnSurface(sVector4* matrix, const sVector4* normal);
int decalCreateOnGround(void* owner, cWorld* world, u16 sprite, const sQuad& quad, const void* colour, u8 flags);   // (cShoreGrids)
int decalStartTimedColour(cKeptDecal* decal, void* owner, const f32* range);
void sphereConstruct(sSphere*);                                             // the sphere's empty constructor (cCutsceneSkip)
bool explosionBlastQueryCallback(sBlastQueryHit* hit, void* user, f32 distanceSq);

}
bool isSphereInFrustum(int always, const sVector4* sphere, int checkSize, f32 radius);
extern const f32 kDecalTexCorners[4];                                      // the decal's texture corners (0, 0, 1, 1)
extern cMatrix4x4 gIdentityMatrix;                                         // the identity matrix

// a cProbeHit's room for its out-of-line constructor (probeHitInit; as cWaterVehiclePhysics's)
struct sProbeHitRoom {
    u32 mWords[sizeof(cProbeHit) / 4];
};

// the terrain height under the explosion (+0x98), the wave's alpha step a frame (+0xB0) and the place the extra and next explosions start from (+0xD8)
static inline f32& groundHeightOf(cExplosion* self) {
    return self->mGroundHeight;
}
static inline f32& alphaStepOf(cExplosion* self) {
    return *reinterpret_cast<f32*>(self->pad_B0);
}
static inline sVector4* nextPositionOf(cExplosion* self) {
    return &self->mNextPosition;
}

// cExplosion's update. A dead explosion (flag 0x80000) lets its light go
// and is deleted (0), unless it is only asleep (flag 0x200000, cleared). The effect light runs down. Then by the state (mExplosionState):
// 0 hurts the owner's model (explosionDetonate), or 0 when the owner or its material is gone; 2 is the blast: camera shake, the ground
// height, the model laid on the ground, the screen flash, the sphere query (explosionBlastQueryCallback), the wave, the ground glow and the
// scorch decal, the Tequila effect and the rubble; 3 runs the wave and the glow down; 4 lets the glow go and, once the extra and
// next explosions are done, ends (the last one tells the owner's material). The extra explosions (mExtraExplosionTimer) and the next one
// (mNextExplosionTimer) start from the owner's position when their timers run out. 1 while alive
int cExplosion::onUpdate() {
    sU8Color colour;
    cExplosion* self = this;
    if (self->mFlags & 0x80000) {
        reinterpret_cast<cPointLight*>(&self->mLight)->disarm();
        if (self->mFlags & 0x200000) {
            self->mFlags &= ~0x200000;
        } else {
            delete self;
            return 0;
        }
        return 1;
    }
    if (reinterpret_cast<cPointLight*>(&self->mLight)->isPending()) {
        if (self->mLightFramesLeft) {
            const sExplodeBase* def = explosionGetDef(self);
            f32 range = def->mEffectLightRadius * self->mLightFramesLeft / def->mEffectLightDuration;
            reinterpret_cast<cPointLight*>(&self->mLight)->setTime(range);
            self->mLightFramesLeft--;
        } else {
            reinterpret_cast<cPointLight*>(&self->mLight)->disarm();
        }
    }
    switch (self->mExplosionState) {
    case 0: {
        cWorldObject* owner = static_cast<cWorldObject*>(objectFindById(reinterpret_cast<const cObjectId*>(&self->mOwnerId)));
        if (owner && owner->getMaterial()) {
            if (owner->getMaterial()->isDying() || owner->getMaterial()->takeDamagedFlag()) {
                explosionDetonate(self, owner, self->mFlags, 0);
            }
        } else {
            return 0;
        }
        break;
    }
    case 2: {
        if (explosionGetDef(self)->mObjFlags & EXPLODEFLAG_MAKECAMERASHAKE) {
            explosionShakeCameras(self);
        }
        sProbeHitRoom hit;
        probeHitInit(reinterpret_cast<cProbeHit*>(&hit));
        groundHeightOf(self) = objectProbeTerrainHeight(&static_cast<cWorldObject&>(*self), reinterpret_cast<cProbeHit*>(&hit));
        if (0.001f + self->mPosition.y < groundHeightOf(self)) {
            self->mPosition.y = groundHeightOf(self);
        }
        if (!(explosionGetDef(self)->mObjFlags & EXPLODEFLAG_USEREALVERTICAL)) {
            matrixLayOnSurface(&self->mRight, probeHitGetNormal(reinterpret_cast<cProbeHit*>(&hit)));
        }
        if (explosionGetDef(self)->mObjFlags & EXPLODEFLAG_SCREENFLASH) {
            union {
                u32 word;
                sU8Color colour;
            } flash;
            flash.word = *reinterpret_cast<const u32*>(&explosionGetDef(self)->mFlashColour);
            f32 out = explosionGetDef(self)->mFlashTimeOut;
            f32 in = explosionGetDef(self)->mFlashTimeIn;
            gCameraFade.flash(&flash.colour, in, out, 1);
        }
        sSphere sphere;
        sphereConstruct(&sphere);
        vec4Copy(reinterpret_cast<sVector4*>(&sphere), &self->mPosition);
        reinterpret_cast<sVector4*>(&sphere)->w = explosionGetMaxBlastRadius(self);
        if (explosionGetDef(self)->mObjFlags & EXPLODEFLAG_LIGHTOBJECTS) {
            worldQuerySphere(getWorld(), reinterpret_cast<sVector4*>(&sphere), -1, reinterpret_cast<bool (*)(sVector4*, void*)>(explosionBlastQueryCallback),
                             self, 3);
        } else if (explosionGetDef(self)->mCollideWith && explosionGetDef(self)->mDamageType[0]) {
            const sExplodeBase* def = explosionGetDef(self);
            worldQuerySphere(getWorld(), reinterpret_cast<sVector4*>(&sphere), def->mCollideWith,
                             reinterpret_cast<bool (*)(sVector4*, void*)>(explosionBlastQueryCallback), self, 3);
        }
        if (explosionGetDef(self)->mWaveTime) {
            if (explosionGetDef(self)->mObjFlags & EXPLODEFLAG_MODELS_HALF_ALPHA) {
                self->mWaveAlpha = 0.5f;
            } else {
                self->mWaveAlpha = 1.0f;
            }
            alphaStepOf(self) = self->mWaveAlpha / explosionGetDef(self)->mWaveTime * gameGetFrameTime();
        }
        if ((explosionGetDef(self)->mObjFlags & (EXPLODEFLAG_SCORCHMARK | EXPLODEFLAG_LIGHTLANDSCAPE)) &&
            groundHeightOf(self) > self->mPosition.y - explosionGetMinBlastRadius(self)) {
            f32 glow = explosionGetDef(self)->mGlowSize;
            if (glow > 0.0f) {
                if (explosionGetDef(self)->mObjFlags & EXPLODEFLAG_LIGHTLANDSCAPE) {
                    explosionCreateGroundGlow(self, &explosionGetDef(self)->mLightColour, glow);
                }
                if (explosionGetDef(self)->mObjFlags & EXPLODEFLAG_SCORCHMARK) {
                    glow += randomFloatBelow(0.25f * explosionGetDef(self)->mGlowSize);
                    cKeptDecal* decal = reinterpret_cast<cKeptDecal*>(decalCreateOnGround(self, getWorld(),
                        spriteToIndex(explosionGetDef(self)->mpScorchSprite), sQuad(glow, randomFloatBelow(6.2831855f), &self->mPosition),
                        kDecalTexCorners, 0));
                    if (!(explosionGetDef(self)->mObjFlags & EXPLODEFLAG_SCORCHLASTFOREVER) && decal) {
                        sVector2 range;
                        vec2Init(&range, 10.0f, 15.0f);
                        decalStartTimedColour(decal, self, &range.x);
                    }
                }
            }
        }
        if (explosionGetDef(self)->mTequilaEffect &&
            isSphereInFrustum(0, &self->mPosition, 0, explosionGetDef(self)->mTequilaEffectRadius)) {
            const sExplodeBase* def = explosionGetDef(self);
            getEffectManager()->start(reinterpret_cast<const cEffectDef*>(def->mTequilaEffect),
                                      reinterpret_cast<cEffectHandle*>(&self->mHandle), 0, 0, 0);
            self->mHandle.setAttachPoint(reinterpret_cast<const cAttachPoint*>(&self->mRight));
        }
        if (explosionGetDef(self)->mNumRubbleBits && explosionGetDef(self)->mRubbleType) {
            cWorldObject* owner = static_cast<cWorldObject*>(objectFindById(reinterpret_cast<const cObjectId*>(&self->mOwnerId)));
            for (u8 count = explosionGetDef(self)->mNumRubbleBits; count; count--) {
                sMatrix turn;
                matrixCopyByFloats(reinterpret_cast<cMatrix4x4*>(&turn), &gIdentityMatrix);
                matrixRotateX(&turn, randomFloatBelow(-1.5707964f));
                matrixRotateY(&turn, randomFloatBelow(6.265732f));
                sVector4 at = vec3Add(self->mPosition, vec4ScaleInto(turn.mRow[2], self->mBlastRadius));
                vec4Copy(&turn.mRow[3], &at);
                turn.mRow[3].w = 1.0f;
                cIncidental* piece = new (fixedPoolListAlloc(0xF0, &gDebrisPoolList))
                    cIncidental(explosionGetDef(self)->mRubbleType, &turn.mRow[0], 0, 1);
                if (!piece) {
                    break;
                }
                if (explosionGetDef(self)->mWaveTime) {
                    vec4Copy(&piece->mVelocity, &vec4ScaleInto(turn.mRow[2], (explosionGetMaxBlastRadius(self) - explosionGetMinBlastRadius(self)) / explosionGetDef(self)->mWaveTime));
                } else {
                    vec4Copy(&piece->mVelocity, &vec4ScaleInto(turn.mRow[2], explosionGetMaxBlastRadius(self) - explosionGetMinBlastRadius(self)));
                }
                if (owner && owner->getVelocityInterface()) {
                    vec3AddInPlace(&piece->mVelocity, static_cast<cVelocityInterface*>(owner->getVelocityInterface())->getVelocity());
                }
            }
        }
        if (self->mWaveAlpha || self->mFlashAlpha) {
            self->mExplosionState = 3;
        } else {
            self->mExplosionState = 4;
        }
        break;
    }
    case 3: {
        if (self->mFlashAlpha > 0.0f) {
            self->mFlashAlpha -= self->mFlashAlphaStep;
        }
        if (self->mWaveAlpha > 0.0f) {
            self->mWaveAlpha -= alphaStepOf(self);
        }
        if (explosionGetDef(self)->mWaveTime) {
            f32 step = gameGetFrameTime() * ((explosionGetMaxBlastRadius(self) - explosionGetMinBlastRadius(self)) / explosionGetDef(self)->mWaveTime);
            self->mBlastRadius += step * self->mScale;
        }
        if (explosionGetDef(self)->mObjFlags & EXPLODEFLAG_LIGHTLANDSCAPE) {
            if (self->mpGroundGlowDecal) {
                reinterpret_cast<cOwnedDecal*>(self->mpGroundGlowDecal)->releaseFor(self);
                self->mpGroundGlowDecal = 0;
            }
            f32 glow = explosionGetDef(self)->mGlowSize;
            if (groundHeightOf(self) > self->mPosition.y - explosionGetMinBlastRadius(self) && glow > 0.0f) {
                explodeColourCopyU8(&colour, &explosionGetDef(self)->mLightColour);
                if (self->mWaveAlpha < 0.0f) {
                    self->mWaveAlpha = 0.0f;
                }
                colour.r = mathFloatToU8((f32)colour.r * self->mWaveAlpha);
                colour.g = mathFloatToU8((f32)colour.g * self->mWaveAlpha);
                colour.b = mathFloatToU8((f32)colour.b * self->mWaveAlpha);
                explosionCreateGroundGlow(self, &colour, glow);
            }
        }
        if (self->mFlashAlpha <= 0.0f && self->mBlastRadius >= self->mScale * explosionGetMaxBlastRadius(self)) {
            self->mExplosionState = 4;
        }
        break;
    }
    case 4:
        if (self->mpGroundGlowDecal) {
            reinterpret_cast<cOwnedDecal*>(self->mpGroundGlowDecal)->releaseFor(self);
            self->mpGroundGlowDecal = 0;
        }
        if (self->mExtraExplosionTimer <= 0.0f && self->mNextExplosionTimer <= 0.0f) {
            if (self->mExtraExplosionIndex >= explosionGetDef(self)->mNumExtraExplosions && !explosionGetDef(self)->mNextExplosionType1) {
                cWorldObject* owner = static_cast<cWorldObject*>(objectFindById(reinterpret_cast<const cObjectId*>(&self->mOwnerId)));
                if (owner && owner->getMaterial()) {
                    owner->getMaterial()->setBurnt();
                }
            }
            self->mFlags |= 0x280000;
        }
        break;
    }
    if (self->mExtraExplosionTimer > 0.0f) {
        self->mExtraExplosionTimer -= gameGetFrameTime();
        if (self->mExtraExplosionTimer <= 0.0f) {
            self->mExtraExplosionIndex++;
            cWorldObject* owner = static_cast<cWorldObject*>(objectFindById(reinterpret_cast<const cObjectId*>(&self->mOwnerId)));
            if (self->mExtraExplosionIndex < explosionGetDef(self)->mNumExtraExplosions) {
                if (owner) {
                    vec4Copy(nextPositionOf(self), &objectGetMatrix(owner->getBody())->mRow[3]);
                }
                cObjectId id;
                explosionSpawnAtPosition(explosionGetDef(self), nextPositionOf(self), owner, 0, __ct__12cObjectIdRefFPCl(&id, reinterpret_cast<const s32*>(&self->mSourceId)), self->mExtraExplosionIndex, 0, self->mNextExplosionTimer - gameGetFrameTime());
                self->mNextExplosionTimer = -1.0f;
            }
        }
    }
    if (self->mNextExplosionTimer > 0.0f) {
        self->mNextExplosionTimer -= gameGetFrameTime();
        if (self->mNextExplosionTimer <= 0.0f) {
            cWorldObject* owner = static_cast<cWorldObject*>(objectFindById(reinterpret_cast<const cObjectId*>(&self->mOwnerId)));
            if (owner) {
                vec4Copy(nextPositionOf(self), &objectGetMatrix(owner->getBody())->mRow[3]);
            }
            sExplodeBase* next = self->chooseNextExplosionType();
            if (next) {
                cObjectId id;
                explosionSpawnAtPosition(next, nextPositionOf(self), owner, 0, __ct__12cObjectIdRefFPCl(&id, reinterpret_cast<const s32*>(&self->mSourceId)), 0, 0, 0.0f);
            }
        }
    }
    return 1;
}

extern u32 gNumLocalViews;                                                // number of local views (at most 2)
extern "C" int decalSetColourOfOwner(cKeptDecal* decal, void* owner, const u8* colour);

static inline f32 maxByOd(f32 a, f32 b) { f32 d = a - b; return d >= 0.0f ? a : b; }

// sQuad's constructor: the corners of a square around the centre, turned
// by the angle
static inline void quadAround(sQuad* quad, f32 size, f32 angle, const sVector4* centre) {
    f32 half = size;
    half *= 0.707f;
    sVector2 v;
    sVector2 c;
    c.x = centre->x;
    c.y = centre->z;
    f32 x = c.x;
    f32 z = c.y;
    v.x = half;
    v.y = half;
    quad->mCorner[0] = -v;
    quad->mCorner[3] = v;
    v.x = -half;
    quad->mCorner[2] = v;
    quad->mCorner[1] = -v;
    for (u8 i = 0; i < 4; i++) {
        if (angle != 0.0f) {
            f32 py, px, c, s;
            s = sin(angle);
            c = cos(angle);
            px = quad->mCorner[i].x;
            py = quad->mCorner[i].y;
            quad->mCorner[i].x = c * px - s * py;
            quad->mCorner[i].y = s * px + c * py;
        }
        quad->mCorner[i].x += x;
        quad->mCorner[i].y += z;
    }
}

// the ground glow under the explosion: the last one let go (when it is still the explosion's), then, within 300
// of the nearest camera, a decal of the definition's glow sprite on a square of the given size, its alpha fading out
// 200 on (0.01 a unit)
extern "C" void explosionCreateGroundGlow(cExplosion* self, const sU8Color* colour, f32 size) {
    cKeptDecal* decal = static_cast<cKeptDecal*>(self->mpGroundGlowDecal);
    if (decal) {
        if (decal->mpOwner == self) {
            decal->release();
        }
        self->mpGroundGlowDecal = 0;
    }
    sVector2 at;   // unused
    at.x = self->mPosition.x;
    at.y = self->mPosition.z;
    f32 distance = cameraNearestDistance(&self->mPosition, 0, 0);
    if (distance < 300.0f) {
        cWorld* world = gWorld;
        sQuad quad;
        quadAround(&quad, size, 0.0f, &self->mPosition);
        u16 sprite = spriteToIndex(self->mpDef->mpGroundGlowSprite);
        self->mpGroundGlowDecal = reinterpret_cast<cKeptDecal*>(decalCreateOnGround(self, world, sprite, quad, kDecalTexCorners, 0));
        if (self->mpGroundGlowDecal) {
            sU8Color glow;
            glow.r = colour->r;
            glow.g = colour->g;
            glow.b = colour->b;
            glow.a = colour->a;
            if (distance > 200.0f) {
                f32 fade = 1.0f - 0.01f * (distance - 200.0f);
                f32 alpha = (f32)glow.a * fade;
                glow.a = maxByOd(alpha, 0.0f);
            }
            decalSetColourOfOwner(static_cast<cKeptDecal*>(self->mpGroundGlowDecal), self, &glow.r);
        }
    }
}

// shakes each local camera that shakes (eCAMFLAG_DOESSHAKE) for the explosion: its position, its first damage
// amount, the blast radii and the definition's shake factor
extern "C" void explosionShakeCameras(cExplosion* self) {
    cCamera* camera;
    for (u32 i = 0; i < gNumLocalViews; i++) {
        camera = cameraOfLocalPlayer(i);
        if (camera && (camera->mBase->mCamFlags & eCAMFLAG_DOESSHAKE)) {
            sCameraShakeSource source;
            psCopyVec4Pairs(source.mPosition, &self->mPosition);
            source.mDamage = (f32)self->mpDef->mDamageAmount[0];
            source.mInnerRadius = explosionGetMinBlastRadius(self);
            source.mOuterRadius = explosionGetMaxBlastRadius(self);
            source.mStrength = self->mpDef->mShakeFactor;
            cameraShakeFromSource(camera, &source);
        }
    }
}

// every explosion of the same blast (the same id at +0x90) takes the owner id, this one too
extern "C" void explosionSetBlastOwner(cExplosion* self, const sNoObjectId* owner) {
    cFixedPoolListBase* pool = &gExplosionPoolList;
    cExplosion* other;
    cExplosion* end = (cExplosion*)pool->mRing.mpEnd;
    for (other = (cExplosion*)pool->mRing.mpBegin; other != end;
         other = (cExplosion*)(sPoolRing::nodeOf(other)->mpNext + 1)) {
        if ((s32)other->mSourceId.mValue == (s32)self->mSourceId.mValue) {
            other->mOwnerId = *owner;
        }
    }
    self->mOwnerId = *owner;
}

// the point the damage is measured
extern "C" void explosionSetDamagePosition(cExplosion* self, const sVector4* position) {
    psCopyVec4(&self->mDamagePosition, position);
}

// cExplosion's getPosition
void cExplosion::getPosition(sVector4* out) {
    psCopyVec4(out, &mDamagePosition);
}

// its definition's damage against the target's types
f32 cExplosion::getDamageFactor(int armed, const u32* types, const f32* factors, int count, f32 defaultFactor) {
    return mpDef->damageAgainst(armed, types, factors, count, defaultFactor);
}

// the damage of the definition's four types, each amount times the factor of the target's matching type, else
// the default factor; types 8 and 9 count (negated) only with / without `armed`; clamped to -65536.0f .. 65535.0f
f32 sExplodeBase::damageAgainst(int armed, const u32* types, const f32* factors, int count, f32 defaultFactor) const {
    f32 damage = 0.0f;
    int type;
    for (u32 i = 0; i < 4; i++) {
        type = mDamageType[i];
        if (type) {
            bool found = false;
            s16 amount = mDamageAmount[i];
            if (type == 8) {
                amount = armed ? -amount : 0;
            }
            if (type == 9) {
                amount = armed ? 0 : -amount;
            }
            if (count && types && factors) {
                for (u32 j = 0; j < count; j++) {
                    int typeAsInt = (int)types[j];
                    if (typeAsInt == type) {
                        damage += amount * factors[j];
                        found = true;
                    }
                }
            }
            if (!found) {
                damage += amount * defaultFactor;
            }
        }
    }
    return clampByOd(damage, -65536.0f, 65535.0f);
}

// cExplosion's hasDamageType: its definition's
u32 cExplosion::hasDamageType(int what) {
    return mpDef->hasDamageType(what);
}

// 1 when `what` is one of the definition's damage types with a nonzero amount
u32 sExplodeBase::hasDamageType(int what) const {
    for (int i = 0; i < 4; i++) {
        if ((int)mDamageType[i] == what && mDamageAmount[i] != 0) {
            return 1;
        }
    }
    return 0;
}

// the delay before the chain of follow-up explosions reaches one that does damage (bits 0 / 2 of the flags);
// 0 when none does
extern "C" int explosionChainDamageDelay(cWorldObject* object, f32* delay) {
    *delay = 0.0f;
    const sExplodeBase* def = reinterpret_cast<cExplosion*>(object)->mpDef;    // explode_calls.h types the explosion as cWorldObject
    while (def) {
        if (def->mObjFlags & 5) {
            return 1;
        }
        if (!def->mNextExplosionType1) {
            break;
        }
        *delay += def->mNextExplosionDelay;
        def = def->mNextExplosionType1;
    }
    return 0;
}

extern "C" f32 explosionGetMaxBlastRadius(cExplosion* self) {
    return self->mRadiusFactor * (self->mScale * self->mpDef->mMaxBlastRadius);
}

extern "C" f32 explosionGetMinBlastRadius(cExplosion* self) {
    return self->mRadiusFactor * (self->mScale * self->mpDef->mMinBlastRadius);
}

extern "C" f32 explosionGetDamageFactor(cExplosion* self) {
    return self->mDamageFactor;
}

extern "C" void explosionAttachTaggedEffect(cExplosion*, cWorldObject*, cModelNode*, cTaggedEffectBase*) {
}

extern "C" void explosionSetTarget(cExplosion* self, u32 value) {
    self->mpTarget = value;
}

// a new explosion placed by a matrix (null when the pool is full)
extern "C" cWorldObject* explosionSpawn(const sExplodeBase* def, const sMatrix* matrix, cWorldObject* owner, int flags,
                                        const cObjectId* id, int extraExplosionIndex, int scale, f32 value) {
    cFixedPoolListBase* pool = &gExplosionPoolList;
    cObjectId copy;
    // explode_calls.h returns it as cWorldObject: the explosion's own address, not its cWorldObject base
    return reinterpret_cast<cWorldObject*>(new (pool->alloc(0x1D0)) cExplosion(def, matrix, owner, flags, &(copy = *id), extraExplosionIndex, scale, value));
}

// the same at a position
extern "C" cExplosion* explosionSpawnAtPosition(const sExplodeBase* def, const sVector4* position, cWorldObject* owner, u32 flags,
                                   const cObjectId* id, int extraExplosionIndex, int scale, f32 value) {
    cFixedPoolListBase* pool = &gExplosionPoolList;
    cObjectId copy;
    return new (pool->alloc(0x1D0)) cExplosion(def, position, owner, flags, &(copy = *id), extraExplosionIndex, scale, value);
}

sExplodeBase::~sExplodeBase() {}

// ----: the unit's static initialiser ----
#define EXPLODE_FLAG(flag) cFlagValue(#flag, flag)

extern "C" cReflect* explosionFactoryReturnNull(const cObjectCreateArgs* args);
extern cTypeList gExplosionBaseTypes;                                          // cExplosion's base types

// The resource members' definitions
inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cTextureResource::cTextureResource(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                                          int offset, int count, int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}
sU8ColorInit gExplosionDiffuseColour(0xB5, 0x76, 0x35, 0xFF);                      // the explosions' diffuse colour

// The flags of sExplodeBase::mObjFlags
static cFlagsDescriptor sExplodeFlags("eExplodeFlags",
    EXPLODE_FLAG(EXPLODEFLAG_FRAGMENTMODEL) | EXPLODE_FLAG(EXPLODEFLAG_SINGLEFRAGMENT)
    | EXPLODE_FLAG(EXPLODEFLAG_FRAGMENTALLBUTROOT) | EXPLODE_FLAG(EXPLODEFLAG_SIZEFROMEXPLODER)
    | EXPLODE_FLAG(EXPLODEFLAG_LIGHTOBJECTS) | EXPLODE_FLAG(EXPLODEFLAG_LIGHTLANDSCAPE)
    | EXPLODE_FLAG(EXPLODEFLAG_SCREENFLASH) | EXPLODE_FLAG(EXPLODEFLAG_DARKENOBJECT)
    | EXPLODE_FLAG(EXPLODEFLAG_SCORCHMARK) | EXPLODE_FLAG(EXPLODEFLAG_ROOTNODEFLYOFF)
    | EXPLODE_FLAG(EXPLODEFLAG_MODELS_HALF_ALPHA) | EXPLODE_FLAG(EXPLODEFLAG_PARTICLES_USEVECTOR)
    | EXPLODE_FLAG(EXPLODEFLAG_WAVEMODEL_ROTATE) | EXPLODE_FLAG(EXPLODEFLAG_THROWLIVEMODEL)
    | EXPLODE_FLAG(EXPLODEFLAG_USEREALVERTICAL) | EXPLODE_FLAG(EXPLODEFLAG_CATASTROPHIC)
    | EXPLODE_FLAG(EXPLODEFLAG_SEQUENCED) | EXPLODE_FLAG(EXPLODEFLAG_STICKEMITTERTOMODEL)
    | EXPLODE_FLAG(EXPLODEFLAG_UNDERWATER) | EXPLODE_FLAG(EXPLODEFLAG_SCORCHLASTFOREVER)
    | EXPLODE_FLAG(EXPLODEFLAG_MAKECAMERASHAKE) | EXPLODE_FLAG(EXPLODEFLAG_DAMAGEONLYSUBMERGED));

REFLECT_STATICS(sExplodeBase, cBase, sExplodeBase::create, cTypeLink(0))

REFLECT_REGISTRAR(sExplodeBaseRegistrar, sExplodeBaseProperties)

inline sExplodeBaseRegistrar::sExplodeBaseRegistrar() {
    static cPropertyGroup sDamage(cFxString("damage_amount_array"), cFxStringBuf("Damage Types"), &sExplodeBase::sClass);
    REFLECT_PROPERTY(cEnumPropertyDef, sExplodeBase, "eDamageType", mDamageType, 4, 4);
    REFLECT_PROPERTY(cSInt16PropertyDef, sExplodeBase, "sInt16", mDamageAmount, 4, 2);
    REFLECT_PROPERTY(cSFloatPropertyDef, sExplodeBase, "sFloat", mUnderwaterDamageFactor, 1, 4);
    static cPropertyGroupEnd sDamageEnd;

    static cPropertyGroup sFx(cFxString("fx"), cFxStringBuf("Effects"), &sExplodeBase::sClass);
    REFLECT_PROPERTY(cTequilaEffectResource, sExplodeBase, "cTequilaEffect", mTequilaEffect, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sExplodeBase, "sFloat", mTequilaEffectRadius, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sExplodeBase, "cTaggedEffectBase", mTaggedEffectBase, 2, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sExplodeBase, "sFloat", mFlashTime, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sExplodeBase, "sFloat", mWaveTime, 1, 4);
    REFLECT_PROPERTY(cSInt32PropertyDef, sExplodeBase, "sInt32", mNumFragmentTrails, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sExplodeBase, "cIncidentalBase", mFragmentType, 1, 4);
    REFLECT_PROPERTY(cTextureResource, sExplodeBase, "cTexture", mScorchTexturePtr, 1, 4);
    REFLECT_PROPERTY(cTextureResource, sExplodeBase, "cTexture", mGroundGlowTexturePtr, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sExplodeBase, "sFloat", mGlowSize, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sExplodeBase, "sFloat", mShakeFactor, 1, 4);
    static cPropertyGroupEnd sFxEnd;

    REFLECT_PROPERTY(cSFloatPropertyDef, sExplodeBase, "sFloat", mMaxBlastRadius, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sExplodeBase, "sFloat", mMinBlastRadius, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sExplodeBase, "sFloat", mTroopForceFactor, 1, 4);

    static cPropertyGroup sFlags(cFxString("Flags"), cFxStringBuf("Flags"), &sExplodeBase::sClass);
    REFLECT_PROPERTY(cSUInt32PropertyDef, sExplodeBase, "sUInt32", mCollideType, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, sExplodeBase, "sUInt32", mCollideWith, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, sExplodeBase, "sUInt32", mObjFlags, 1, 4);
    static cPropertyGroupEnd sFlagsEnd;

    static cPropertyGroup sFlash(cFxString("Flash"), cFxStringBuf("need to set EXPLODEFLAG_SCREENFLASH to use"),
                                 &sExplodeBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, sExplodeBase, "sFloat", mFlashTimeIn, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sExplodeBase, "sFloat", mFlashTimeOut, 1, 4);
    REFLECT_PROPERTY(cSU8ColorPropertyDef, sExplodeBase, "sU8Color", mFlashColour, 1, 4);
    static cPropertyGroupEnd sFlashEnd;

    REFLECT_PROPERTY(cSU8ColorPropertyDef, sExplodeBase, "sU8Color", mLightColour, 1, 4);

    static cPropertyGroup sEffectLight(cFxString("effectLight"), cFxStringBuf("Effect light"), &sExplodeBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, sExplodeBase, "sFloat", mEffectLightRadius, 1, 4);
    REFLECT_PROPERTY(cSU8ColorPropertyDef, sExplodeBase, "sU8Color", mEffectLightColour, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, sExplodeBase, "sUInt32", mEffectLightDuration, 1, 4);
    static cPropertyGroupEnd sEffectLightEnd;

    static cPropertyGroup sRubble(cFxString("rubble"), cFxStringBuf("Rubble data"), &sExplodeBase::sClass);
    REFLECT_PROPERTY(cSUInt8PropertyDef, sExplodeBase, "sUInt8", mNumRubbleBits, 1, 1);
    REFLECT_PROPERTY(cObjectPropertyDef, sExplodeBase, "cIncidentalBase", mRubbleType, 1, 4);
    static cPropertyGroupEnd sRubbleEnd;

    static cPropertyGroup sNext(cFxString("Next"), cFxStringBuf("next explosion data"), &sExplodeBase::sClass);
    REFLECT_PROPERTY(cSUInt8PropertyDef, sExplodeBase, "sUInt8", mNumExtraExplosions, 1, 1);
    REFLECT_PROPERTY(cSFloatPropertyDef, sExplodeBase, "sFloat", mExtraExplosionDelay, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sExplodeBase, "sExplodeBase", mNextExplosionType1, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sExplodeBase, "sExplodeBase", mNextExplosionType2, 1, 4);
    REFLECT_PROPERTY(cSInt8PropertyDef, sExplodeBase, "sInt8", mNextExplosion1Probability, 1, 1);
    REFLECT_PROPERTY(cSFloatPropertyDef, sExplodeBase, "sFloat", mNextExplosionDelay, 1, 4);
    static cPropertyGroupEnd sNextEnd;

    REFLECT_PROPERTY(cObjectPropertyDef, sExplodeBase, "cSoundBase", mBoomSoundBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sExplodeBase, "sExplodeBase", mUnderwaterExplosionType, 1, 4);
}

// cExplosion's descriptor: not created from data (explosionFactoryReturnNull), its base types built after it
cClassDescriptor sClass__10cExplosion(cFxString("cExplosion"), cFxString("cWorldObject"), explosionFactoryReturnNull,
                              &gExplosionBaseTypes, 1);
cTypeList gExplosionBaseTypes(cTypeLink(0));

#pragma sym on
#include "game/cExplosionInl.h"
#include "game/cExplosionImpl.h"

s32 gExplosionCount;                                                       // explosions set up so far
sJointSizeSum gJointSizeSum;
sExplosionGlobals* gExplosionGlobals;                                             // the sExplosionGlobals instance
