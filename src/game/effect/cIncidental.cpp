// Debris: the reflected definition cIncidentalBase and the live piece cIncidental.
#include "game/cIncidentalBase.h"

#include "game/cCamera.h"
#include "game/cIncidental.h"
#include "game/cPointLight.h"
#include "game/cOwnedDecal.h"
#include "game/cProbeHit.h"
#include "game/sQuad.h"
#include "game/sVector2.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cWorld.h"
#include "game/cEffectManager.h"
#include "game/net/libc.h"
#include "game/cAnimatedModel.h"
#include "game/cGroundProbe.h"
#include "game/cTequilaEffect.h"
#include "game/cObjectId.h"
#include "game/cAttachPoint.h"
#include "game/cNodeHierarchy.h"
#include "game/cSoundBase.h"
#include "game/sExplodeBase.h"
#include "game/sDamageSource.h"
#include "game/net/cEffectEmitter.h"
#include "game/cSceneRenderer.h"
#include "game/cNodeHierarchyResource.h"
#include "game/cTequilaEffectResource.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#pragma sym on
#include "game/cFlagsDescriptor.h"
#pragma sym off
#include "game/kuju_ps.h"
#include "game/msl_math_calls.h"
#include "game/cWaterVehicleSounds.h"
#include "game/collision_box_calls.h"
#include "game/physics_calls.h"
#include "game/cCompoundFileLoader.h"
#include "game/cCubicCurve.h"
#include "game/cCutsceneSkip.h"
#include "game/cModelInstance.h"
#include "game/soundEngine.h"
#include "game/cExplosion.h"

extern "C" {

int modelGetFlags(cAnimatedModel* model);
f32 gameGetFrameTime();                                                  // the time of one frame
struct sMatrix;
sVector4 vec4ScaleInto(const sVector4& v, f32 s);
void vec4ScaleInPlace(sVector4* v, f32 s);
void vec3AddInPlace(sVector4* a, const sVector4* b);
sVector4 vec3Sub(const sVector4& a, const sVector4& b);
void vec4CopyByFloats(sVector4* out, const sVector4* in);                // copy of all four floats
void matrixBuildRightUpForward(sVector4* matrix, const sVector4* direction);
void matrixLayOnSurface(sVector4* matrix, const sVector4* normal);
struct sTreeNode;
void modelDrawJoints(cAnimatedModel* model, bool (*filter)(sTreeNode*), void* data);
cObjectId* __ct__12cObjectIdRefFPCl(cObjectId* out, const s32* id);   // cObjectIdRef(const s32*)
cEffectManager* getEffectManager();
}

extern u8 gAlphaLevel;                                          // the global alpha
extern u8 gDrawPass;
extern u8 gMaterialColour[4];                              // the colour the draw uses
extern const sVector3 kVec3Zero;                           // the spin a piece without IFLAG_RANDOMTUMBLE gets

// What a model node points at: its bounding box corners follow.
struct sNodeBounds {
  u8 pad_00[0x20];
  sVector4 mBox;
};

// ---- cIncidentalBase ----

REFLECT_REGISTER_PROPERTY(cIncidentalBase)

REFLECT_SAVE(cIncidentalBase)

REFLECT_CREATE(cIncidentalBase)

REFLECT_ISKINDOF(cIncidentalBase, cBase)

REFLECT_RESOLVE(cIncidentalBase, cBase)

REFLECT_GET_CLASS(cIncidentalBase)

REFLECT_PROPERTIES(cIncidentalBase, cBase)

cIncidentalBase::cIncidentalBase() {
    Model = 0;
    memset(randModel, 0, sizeof(randModel));
    ObjFlags = 0;
    BurstExplodeType = 0;
    mTequilaTrailEffect = 0;
    mTequilaShatterEffect = 0;
    mFallToGroundSoundBase = 0;
}

int cIncidentalBase::getPool() {
    return 0;
}

void cIncidentalBase::endCreate() {
}

// both floor-hit flags together mean neither
void cIncidentalBase::onLevelLoaded() {
    if ((ObjFlags & IFLAG_HITFLOOR_LOWEST) && (ObjFlags & IFLAG_HITFLOOR_HIGHEST)) {
        ObjFlags &= ~(IFLAG_HITFLOOR_LOWEST | IFLAG_HITFLOOR_HIGHEST);
    }
}

// ---- cIncidental ----

cIncidental::cIncidental(const cIncidentalBase* def, const sVector4* matrix, u32 flags, u8 trail)
    : mTrail(trail), mLife(0.0f) {
    mSoundHandle = 0;
    mState = 0;
    psCopyMtx44(&mRight, matrix);
    mpDef = def;
    if (def->ObjFlags & IFLAG_PICK_RANDOM_MODEL) {
        pickRandomModel();
    } else if (mpDef->Model) {
        mpModel = static_cast<cAnimatedModel*>(new cModelInstance(mpDef->Model, this, 0));
    } else {
        mpModel = static_cast<cAnimatedModel*>(new cModelInstance(this));
    }
    if (mpModel) {
        init(def, flags);
        modelPlaceAtMatrix(mpModel, reinterpret_cast<const sMatrix*>(&mRight));
        mFlags |= 0x20000;
    } else {
        mFlags |= 0x80000;
    }
}

cIncidental::cIncidental(const cIncidentalBase* def, const cModelNode* __restrict node, u32 flags, u8 trail)
    : mTrail(trail), mLife(0.0f) {
    mSoundHandle = 0;
    mAlpha = 0xFF;
    mpModel = static_cast<cAnimatedModel*>(new cModelInstance(reinterpret_cast<const cJoint*>(node), this));
    if (mpModel && mpModel->mpNode) {
        psCopyMtx44(&mRight, &node->mRight);
        psCopyVec4(&mpModel->mpNode->mLocalPosition, &gOrigin);
        init(def, flags);
        modelPlaceAtMatrix(mpModel, reinterpret_cast<const sMatrix*>(&mRight));
        mFlags |= 0x20000;
    } else {
        if (mpModel) {
            delete mpModel;
        }
        mpModel = 0;
        mFlags |= 0x80000;
    }
}

cIncidental::cIncidental(const cIncidentalBase* def, cAnimatedModel* model, const sVector4* matrix, u32 flags, u8 trail)
    : mTrail(trail), mLife(0.0f) {
    mSoundHandle = 0;
    mpModel = model;
    if (model) {
        init(def, flags);
        psCopyMtx44(&mRight, matrix);
        modelPlaceAtMatrix(mpModel, reinterpret_cast<const sMatrix*>(&mRight));
        mFlags |= 0x20000;
    } else {
        mFlags |= 0x80000;
    }
}

// a model picked at random from the definition's list (IFLAG_PICK_RANDOM_MODEL); empty entries are skipped
void cIncidental::pickRandomModel() {
    u8 index = randomByteBelow(9);
    do {
        if (mpDef->randModel[index]) {
            mpModel = static_cast<cAnimatedModel*>(new cModelInstance(mpDef->randModel[index], this, 0));
        } else {
            index++;
            index %= 10;
        }
    } while (!mpModel);
}

// a vector's xy pair
static inline f32 xyPairOf(const sVector4& v) {
    return psLoadPair(&v.x);
}

// the definition's start values: tumble, the trail effect, 15 seconds to live
void cIncidental::init(const cIncidentalBase* __restrict def, u32 flags) {
    mpDef = def;
    mFlags = flags;
    if (mpDef->ObjFlags & IFLAG_RANDOMTUMBLE) {
        mSpin.x = randomFloatBelow(0.1f);
        mSpin.y = randomFloatBelow(0.1f);
        mSpin.z = randomFloatBelow(0.1f);
    } else {
        f32 lo = xyPairOf(gOrigin);
        f32 hi = psLoadPair(&gOrigin.z);
        psStoreVec4Pairs(&mVelocity, lo, hi);
        mSpin = kVec3Zero;
    }
    modelSetShapeFlags(mpModel, 0);
    f32 ground = getGroundHeight();
    if (ground > 0.0f && mPosition.y < ground) {
        mPosition.y = ground;
    }
    if (mpDef->mTequilaTrailEffect) {
        // built but not passed on
        sVector4 offset;
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = 0.0f;
        offset.w = 0.0f;
        if (mpModel) {
            offset.z -= mpModel->mLocalRadius;
        }
        if (mTrail) {
            mTrailEmitter.init(reinterpret_cast<const cEffectDef*>(mpDef->mTequilaTrailEffect), 0, 1, 0);
        }
        mTrailEmitter.setAttach(reinterpret_cast<const cAttachPoint*>(&mRight));
    }
    mLife = 15.0f;
    mState = 2;
    mAlpha = 0xFF;
}

cIncidental::~cIncidental() {
    mTrailEmitter.clear();
    soundHandleLetPlayOut(&mSoundHandle);
}

// the bounding box of the model's node
static inline const sVector4* modelBox(cAnimatedModel* model) {
    return &static_cast<sNodeBounds*>(model->mpNode->mpPolynode)->mBox;
}

// the per-frame update
// Room for a cEffectHandle built and ended by its out-of-line constructor and destructor, used for the shatter effect
struct sEffectHandleSpace {
    u32 mWords[sizeof(cEffectHandle) / 4];
};
extern "C" sEffectHandleSpace* __ct__13cEffectHandleFv(sEffectHandleSpace* handle);
extern "C" sEffectHandleSpace* __dt__13cEffectHandleFv(sEffectHandleSpace* handle, int flag);

// the probe built through groundProbeConstruct and used through probeSpace.probe() at each use
int cIncidental::onUpdate() {
    // outside the 2048 x 2048 world
    if (mPosition.x > 2048.0f || mPosition.x < -2048.0f || mPosition.z > 2048.0f || mPosition.z < -2048.0f) {
        mTrailEmitter.clear();
        mFlags |= 0x80000;
    }
    if ((mFlags & 0x80000) || isFlagsB8Bit2() || mPosition.y <= 0.0f) {
        delete this;
        return 0;
    }

    sGroundProbeSpace probeSpace;
    probeSpace.construct();
    if ((getFlagsB8() & 3) == 1) {
        if (mpNewModel) {
            setModelFromResource(mpNewModel);
        }
        addFlagsB8(2);
    }

    switch (mState) {
    case 1: {
        // landed: stays for mLife seconds, fading out during the last five
        if (getBase()->ObjFlags & IFLAG_VANISHOFFSCREEN) {
            if (!(modelGetFlags(mpModel) & 0x3C)) {
                mFlags |= 0x80000;
                return 0;
            }
        }
        mLife -= gameGetFrameTime();
        if (mLife > 0.0f) {
            if (mLife < 5.0f) {
                mAlpha = (u8)(51.198f * mLife);
            }
        } else {
            mState = 3;
        }
        modelPlaceAtMatrix(mpModel, reinterpret_cast<const sMatrix*>(&mRight));
        break;
    }
    case 2: {
        // in the air
        sVector4 offset;
        sVector4 direction;
        f32 groundY;
        matrixRotateX((sMatrix*)&mRight, mSpin.x);
        matrixRotateZ((sMatrix*)&mRight, mSpin.z);
        matrixRotateY((sMatrix*)&mRight, mSpin.y);
        f32 previousY = mPosition.y;
        mVelocity.y += physicsGetGravityStep();
        vec3AddInPlace(&mPosition, &vec4ScaleInto(mVelocity, gameGetFrameTime()));
        mFlags |= 0x20000;

        if (mVelocity.y <= 0.0f && mPosition.x > -2048.0f && mPosition.x < 2048.0f && mPosition.z > -2048.0f
            && mPosition.z < 2048.0f) {
            groundY = traceGround(&probeSpace.probe());
        } else {
            groundY = -1.0f;
        }
        if (getBase()->ObjFlags & IFLAG_FACEALONGMOVEMENT) {
            matrixBuildRightUpForward(&mRight, &mVelocity);
        }

        // how far the model reaches below the position
        vec4CopyByFloats(&offset, &gOrigin);
        if (mpModel && mpModel->mpNode->mpPolynode) {
            if (getBase()->ObjFlags & IFLAG_HITFLOOR_HIGHEST) {
                boundsGetHighestCornerThroughMatrix(modelBox(mpModel), &mRight, &offset);
                vec4ScaleInPlace(&offset, 1.1f);
            } else if (getBase()->ObjFlags & IFLAG_HITFLOOR_LOWEST) {
                boundsGetLowestCornerThroughMatrix(modelBox(mpModel), &mRight, &offset);
                vec4ScaleInPlace(&offset, 0.9f);
                offset.y += mVelocity.y * gameGetFrameTime();
            }
        }

        if (previousY > groundY && offset.y + mPosition.y <= groundY) {
            mPosition.y = groundY - offset.y;
            if (getBase()->ObjFlags & IFLAG_BOUNCEONGROUND) {
                // reflect the velocity at the surface, keeping 0.4 of it
                f32 along = vec3Dot(&mVelocity, &probeSpace.probe().mAim);
                vec4Copy(&mVelocity, &vec3Sub(mVelocity, vec4Scale(vec4Scale(probeSpace.probe().mAim, along), 2.0f)));
                vec4Copy(&mVelocity, &vec4ScaleInto(mVelocity, 0.4f));
                vec4CopyByFloats(&direction, &mVelocity);
                vec3Normalize(&direction);
                mSpin.x += 0.05f * direction.x;
                mSpin.y += randomFloatBelow(0.03f) - 0.015f;
                mSpin.z += 0.05f * direction.z;
                if (mVelocity.y < 0.5f) {
                    mState = 1;
                    mTrailEmitter.clear();
                }
                if (mSoundHandle == 0 && getBase()->mFallToGroundSoundBase) {
                    mSoundHandle = soundPlay(getBase()->mFallToGroundSoundBase, 'INC0', &mSoundHandle, &mPosition,
                                               soundClearOwnerHandle, 0, 0, 0);
                }
            } else if (getBase()->BurstExplodeType) {
                cWorldObject* owner = this;
                cObjectId id;
                explosionSpawn(getBase()->BurstExplodeType, reinterpret_cast<const sMatrix*>(&mRight), owner, 0, __ct__12cObjectIdRefFPCl(&id, &mId), 0, 0, 0.0f);
                mFlags |= 0x81000;
                return 0;
            } else if (getBase()->ObjFlags & IFLAG_SHATTERONGROUND) {
                if (getBase()->mTequilaShatterEffect) {
                    if (isSphereInFrustum(0, &mPosition, 1, getBase()->mTequilaShatterEffect->mRadius)) {
                        sEffectHandleSpace handle;
                        __ct__13cEffectHandleFv(&handle);
                        const cIncidentalBase* base = getBase();
                        getEffectManager()->start((const cEffectDef*)base->mTequilaShatterEffect,
                                                  reinterpret_cast<cEffectHandle*>(&handle), 0, 0, 0);
                        matrixLayOnSurface(&mRight, &probeSpace.probe().mAim);
                        reinterpret_cast<cEffectHandle*>(&handle)->setAttachPoint((const cAttachPoint*)&mRight);
                        __dt__13cEffectHandleFv(&handle, -1);
                    }
                }
                if (mSoundHandle == 0 && getBase()->mFallToGroundSoundBase) {
                    mSoundHandle = soundPlay(getBase()->mFallToGroundSoundBase, 'INC1', &mSoundHandle, &mPosition,
                                               soundClearOwnerHandle, 0, 0, 0);
                }
                mFlags |= 0x81000;
                return 0;
            } else {
                mState = 1;
                mTrailEmitter.clear();
                if (mSoundHandle == 0 && getBase()->mFallToGroundSoundBase) {
                    mSoundHandle = soundPlay(getBase()->mFallToGroundSoundBase, 'INC2', &mSoundHandle, &mPosition,
                                               soundClearOwnerHandle, 0, 0, 0);
                }
            }
        }
        modelPlaceAtMatrix(mpModel, reinterpret_cast<const sMatrix*>(&mRight));
        break;
    }
    case 3:
        mFlags |= 0x80000;
        return 0;
    }

    if (getBase()->mTequilaTrailEffect) {
        mTrailEmitter.setActiveInRange(static_cast<cWorldObject*>(this), &mPosition, 0.5f);
        mTrailEmitter.setAttach((const cAttachPoint*)&mRight);
    }
    return 1;
}

// The global alpha, written only when it changes; the alpha by reference, so the member is read again after the global
inline void setDrawAlpha(const u8& alpha) {
    if (gAlphaLevel != alpha) {
        gAlphaLevel = alpha;
    }
}

// draws the model; a fading piece draws with its alpha in the global (as cDestroyableObject)
void cIncidental::draw() {
    cAnimatedModel* model = mpModel;
    if (model) {
        u8 oldAlpha = 0xFF;
        u8 oldBlend = 0;
        if (mAlpha < 0xFF) {
            oldAlpha = gAlphaLevel;
            oldBlend = gDrawPass;
            setDrawAlpha(mAlpha);
            gDrawPass = 0;
        }
        if (!(mFlags & 0x1000)) {
            gMaterialColour[0] = mLightColour[0];
            gMaterialColour[1] = mLightColour[1];
            gMaterialColour[2] = mLightColour[2];
            gMaterialColour[3] = mLightColour[3];
            if (mFlags & 0x20000) {
                model->placeJoints();
                mFlags &= ~0x20000;
            }
            modelDrawJoints(model, 0, 0);
        }
        if (mAlpha < 0xFF) {
            setDrawAlpha(oldAlpha);
            gDrawPass = oldBlend;
        }
    }
}

const sVector4* cIncidental::getVelocity() {
    return &mVelocity;
}

cIncidentalBase::~cIncidentalBase() {
}

#pragma sym on

// ---- static initialiser: the flags type, then the class's name, type list, descriptor, "Default" group and
// property definitions ----

// The resource members' definitions.
inline cNodeHierarchyResource::cNodeHierarchyResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

#define FLAG(name, value) cFlagValue(name, value)

static cFlagsDescriptor sIncidentalFlags("eIncidentalFlag",
    FLAG("IFLAG_BOUNCEONGROUND", IFLAG_BOUNCEONGROUND) | FLAG("IFLAG_SHATTERONGROUND", IFLAG_SHATTERONGROUND)
    | FLAG("IFLAG_VANISHOFFSCREEN", IFLAG_VANISHOFFSCREEN) | FLAG("IFLAG_FACEALONGMOVEMENT", IFLAG_FACEALONGMOVEMENT)
    | FLAG("IFLAG_RANDOMTUMBLE", IFLAG_RANDOMTUMBLE) | FLAG("IFLAG_PICK_RANDOM_MODEL", IFLAG_PICK_RANDOM_MODEL)
    | FLAG("IFLAG_HITFLOOR_LOWEST", IFLAG_HITFLOOR_LOWEST) | FLAG("IFLAG_HITFLOOR_HIGHEST", IFLAG_HITFLOOR_HIGHEST));

REFLECT_STATICS(cIncidentalBase, cBase, cIncidentalBase::create, cTypeLink(0))

REFLECT_REGISTRAR(cIncidentalBaseRegistrar, sIncidentalBaseRegistrar)

inline cIncidentalBaseRegistrar::cIncidentalBaseRegistrar() {
    REFLECT_PROPERTY(cNodeHierarchyResource, cIncidentalBase, "cNodeHierarchy", Model, 1, 4);
    REFLECT_PROPERTY(cNodeHierarchyResource, cIncidentalBase, "cNodeHierarchy", randModel, 10, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cIncidentalBase, "sUInt32", ObjFlags, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, cIncidentalBase, "cTequilaEffect", mTequilaTrailEffect, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, cIncidentalBase, "cTequilaEffect", mTequilaShatterEffect, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cIncidentalBase, "sExplodeBase", BurstExplodeType, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cIncidentalBase, "cSoundBase", mFallToGroundSoundBase, 1, 4);
}

// ---- cIncidental's out-of-line accessors and the this-adjusting thunks of its vtable
// (secondary bases cWorldObject, its inner bases, and cVelocityInterface) ----

extern f32 gGravityStep;                // the gravity step

// the full object of one of its secondary bases (what the compiler's thunks compute)
template <class T>
static inline T* outer(void* base, int offset) {
    return (T*)((char*)base - offset);
}

// ---- this-adjusting thunks of the vtable ----

#include "game/cIncidentalImpl.h"
