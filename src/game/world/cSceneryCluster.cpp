// cSceneryCluster (a placed cluster of scenery pieces) and its type data sSceneryClusterBase: reflection, the cluster's
// piece layout, collision and drawing, and the static initialiser.
#include "game/cSceneryCluster.h"
#include "game/sSceneryClusterBase.h"
#include "game/sSceneryPiece.h"
#include "game/sGroundColour.h"
#include "game/sSphere.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cWriter.h"
#include "game/cFxStringBuf.h"
#include "game/cMemTag.h"
#include "game/cObjectCreateArgs.h"
#include "game/cReflectionManager.h"
#include "game/cClassDescriptor.h"
#include "game/ReflectClass.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSUInt16PropertyDef.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cNodeHierarchyResource.h"
#include "game/cTextureResource.h"
#pragma sym on
#include "game/cFlagsDescriptor.h"
#pragma sym off
#include "game/cEnumDescriptor.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cPropertyGroup.h"
#include "game/cGrowPoolLists.h"
#include "game/cSceneryClusterPoolEntry.h"
#include "game/cGroundProbe.h"
#include "game/cMatrix4x4.h"
#include "game/cAnimatedModel.h"
#include "game/cNodeHierarchy.h"
#include "game/cJoint.h"
#include "game/cWorld.h"
#include "game/cKeptDecal.h"
#include "game/sprite_unit_calls.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "game/physics_calls.h"
#include "game/collision_tests.h"
#include "game/cSceneRenderer.h"
#include "game/sVector2.h"
#include "game/sVectorXZ.h"
#include "game/msl_math_calls.h"
#include "game/sWaterHit.h"
#include "game/fastSqrt.h"
#include "game/sU8Color.h"
#include "game/cCamera.h"
#include "game/cLevelSettings.h"
#include "game/cRenderParams.h"
#include "game/sLockedCache.h"
#include "game/scene_renderer_calls.h"
#include "game/cViewer.h"
#include "game/net/libc.h"
#include "game/sVector4.h"
#include "game/sSegment.h"
#include "game/cPhysicsObject.h"
#include "game/sphere_calls.h"
#include "game/cCubicCurve.h"
#include "game/cCutsceneSkip.h"
#include "game/cRenderTarget.h"

struct sMatrixXZ;
struct sQuadtreeObject;

// a rotation as a quaternion (x, y, z, w)
struct sQuat {
    f32 x, y, z, w;
};

extern "C" {

void objectSetLightColourFromColour(cWorldObject* object, f32 factor, f32 saturation, const u8* colour);   // cWorldObject
int modelUpdateBelowHeightFlag(cAnimatedModel* model, int zero, f32 value);

int modelSetResourceOnce(cModelInstance* model, cNodeHierarchy* resource);
void modelPlaceAtMatrix(cModelInstance* model, const sMatrix* matrix);
cNodeHierarchy* modelGetResource(cAnimatedModel* model);

void matrixCopyByFloats(cMatrix4x4* m, const cMatrix4x4* src);
void matrixMultiply(sMatrix* out, const sMatrix* a, const sMatrix* b);    // out = a * b
void quaternionToRotationMatrix(sMatrix* out, const void* quaternion);
int worldIsCellLoadedAt(cWorld* world, const sVector2* xz);    // nonzero once the ground at (x, z) is there
void flatQuadFromPlacement(sMatrixXZ* out, f32 a, f32 b, const sMatrix* placement);    // the corners of a shadow square turned with the placement

cKeptDecal* decalCreateOnPoints(void* owner, cWorld* world, u16 sprite, const sMatrix* corners, const f32* uv, int, const sVector4* normals,
                    int lifted, int flat, int, int);
int decalSetColourOfOwner(cKeptDecal* decal, void* owner, const u8* colour);
void randomSetIndexA(int seed);
void randomSetIndexC(int seed);
f32 randomFloatBelow(f32 limit);
f32 randomFloatBelowSkipOne(f32 limit);
u8 randomByteBelow(u8 limit);

void worldInsertEntry(cWorld* world, sQuadtreeObject* entry, int flag);

}
extern cSceneryClusterPoolList gSceneryClusterPoolList;           // the list of the scenery clusters whose collide type has the top bit (cPoolListRegistry)
extern cMemTag gLevelTag;                // the memory tag of the scenery
extern const sQuat kQuaternionIdentity;            // the identity rotation
extern sVector4 gAxisW;               // the translation row of a turn matrix (set at boot)
extern cWorld* gWorldInstance;                // the world (set by its constructor, cGame)
extern cRenderParams* gRenderParams;         // the render parameters in force
extern u8 kColourByteGrey[4];                  // the default light colour
extern u8 gAlphaLevel;                     // the draw state's alpha level (drawState)
extern u8 gDrawPass;                     // the draw pass
extern u8 gDrawLevel;
extern u8 gMaterialColour[4];                 // the draw colour
extern sVector4 gCameraFadeEye;              // the camera position (w: its fade reach)
extern sVector4 gCameraFadeLookPoint;              // the point the camera looks
struct sContactNode;
class cSceneryCluster;

extern "C" void modelDrawJoints(cAnimatedModel* model, void (*visitor)(sContactNode*, cSceneryCluster*), cSceneryCluster* data);
extern "C" int fadeComputeAlpha(void* fade, const f32* position, u8* alpha);
extern "C" void fadeSetDistances(void* fade, const f32* params, f32 a, f32 b, f32 c);

// back to the default draw state (no alpha level, pass 0)
inline void restoreDrawState() {
    if (gAlphaLevel != 0xFF) {
        gAlphaLevel = 0xFF;
    }
    gDrawPass = 0;
    gDrawLevel = 0;
}

// ---- cSceneryCluster: reflection ----

void cSceneryCluster::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cSceneryCluster::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cSceneryCluster::create(const cObjectCreateArgs* args) {
    cSceneryCluster* object = new (gReflectedTag, getPool()) cSceneryCluster;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cSceneryCluster::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cWorldObject::isKindOf(descriptor);
}

REFLECT_RESOLVE(cSceneryCluster, cWorldObject)

const cClassDescriptor* cSceneryCluster::getClass() const {
    return &sClass;
}

const cFxString* cSceneryCluster::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cSceneryCluster, cWorldObject)

// ---- sSceneryClusterBase: reflection ----

void sSceneryClusterBase::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void sSceneryClusterBase::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* sSceneryClusterBase::create(const cObjectCreateArgs* args) {
    sSceneryClusterBase* object = new (gReflectedTag, getPool()) sSceneryClusterBase;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool sSceneryClusterBase::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(sSceneryClusterBase, cBase)

const cClassDescriptor* sSceneryClusterBase::getClass() const {
    return &sClass;
}

const cFxString* sSceneryClusterBase::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(sSceneryClusterBase, cBase)

// ---- sSceneryClusterBase ----

sSceneryClusterBase::sSceneryClusterBase()
    : MaxSize(1.0f), MaxLength(1.0f), MinSep(1.0f), MaxSep(2.0f), MinScnComponentSize(0.1f), MaxScnComponentSize(0.5f),
      CollideType(0), ObjFlags(0), MaxHealth(1), MaxUsedTypes(1), mbElementsLoaded(0), mbDeadElementsLoaded(0), mbHonourSpacingOverNumber(0),
      ScnComponentAngle(0.0f), mSurfaceType(1), mfGroundLightFactor(1.0f), mfGroundLightColourSaturation(0.0f),
      mbUseMatrix(0), mfAlphaFadeDistBias(0.0f), mfAlphaFadeDistMax(120.0f), meAlphaFadeCameraType(0),
      meAlphaFadeDistanceType(0), mShadowTexture(0), mpShadowSprite(0), mShadowScaleFactor(1.0f), mShadowPerNode(0) {
    memset(Element, 0, sizeof(Element));
    memset(DeadElement, 0, sizeof(DeadElement));
    memset(NumOfElement, 0, sizeof(NumOfElement));
}

int sSceneryClusterBase::getPool() {
    return 0;
}

void sSceneryClusterBase::endCreate() {
}

// the component size range becomes (min, max - min); the shadow sprite is made from the texture
void sSceneryClusterBase::onLevelLoaded() {
    MaxScnComponentSize -= MinScnComponentSize;
    updateFadeFlags();
    if (mShadowTexture) {
        void* memory = spriteFreelistTake(0x4C);
        if (memory) {
            memory = spriteConstructFromTexture(memory, mShadowTexture);
        }
        mpShadowSprite = memory;
        if (mpShadowSprite) {
            spriteSetKind((sSprite*)mpShadowSprite, 0, 3);
            spriteSetLayerWrap((sSprite*)mpShadowSprite, 0, 5);
        }
    }
}

inline cSceneryClusterPoolEntry::cSceneryClusterPoolEntry(void* owner) : mpOwner(owner) {
}

// builds the pieces; a cluster whose collide type has the top bit joins the list
void cSceneryCluster::onLevelLoaded() {
    buildPieces();
    if (mBase->hasCollideTopBit()) {
        cSceneryClusterPoolList* list = &gSceneryClusterPoolList;
        new (list->alloc(8)) cSceneryClusterPoolEntry(this);
    }
}

u32 sSceneryClusterBase::hasCollideTopBit() {
    return CollideType >> 31;
}

u32 sSceneryClusterBase::fadesNearCamera() {
    if (hasCollideTopBit()) {
        return 1;
    }
    return (ObjFlags >> 17) & 1;
}

// ObjFlags 0x20000 (camera fade) and 0x40000 (distance fade) from the two fade types; auto (0) follows the
// collide type's top bit
void sSceneryClusterBase::updateFadeFlags() {
    ObjFlags &= ~0x20000;
    if (meAlphaFadeCameraType == SCNCLUSTER_ALPHA_FADE_AUTO) {
        if (hasCollideTopBit()) {
            ObjFlags |= 0x20000;
        }
    } else if (meAlphaFadeCameraType == SCNCLUSTER_ALPHA_FADE_ON) {
        ObjFlags |= 0x20000;
    }
    ObjFlags &= ~0x40000;
    if (meAlphaFadeDistanceType == SCNCLUSTER_ALPHA_FADE_AUTO) {
        if (!hasCollideTopBit()) {
            ObjFlags |= 0x40000;
        }
    } else if (meAlphaFadeDistanceType == SCNCLUSTER_ALPHA_FADE_ON) {
        ObjFlags |= 0x40000;
    }
}

void sSceneryClusterBase::onPropertyChanged(const cFxString&, int) {
    updateFadeFlags();
}

// ---- cSceneryCluster ----

void cSceneryCluster::beginBuild() {
}

// rebuilds the pieces
void cSceneryCluster::rebuildPieces() {
    destroyPieces();
    worldObjectSetPoolItem(this, 1);
    setHandle(1);
    buildPieces();
}

void cSceneryCluster::onPropertyChanged(const cFxString&, int) {
}

inline sGroundColour::sGroundColour() {
    for (int i = 0; i < 4; i++) {
        c[i] = kColourByteGrey[i];
    }
}

cSceneryCluster::cSceneryCluster()
    : mBrokenCount(0), mBuiltPieceCount(0), mPlacedCount(0), Seed(1), mIntactFraction(1.0f), mHeightMax(1.0f), mHeightMin(0.5f), mLevel(100), mPieceCount(0),
      mpPieces(0), mMaxLod(100), mBuildState(1), mMaxJointRadius(1.0f), mbShadowsShown(1), mbCrushed(0), mBase(0), mpShadows(0) {
    mFadeAlpha[0] = 0xFF;
    psCopyVec4(&mBoundingSphere, &gOrigin);
    worldObjectSetPoolItem(this, 1);
    setHandle(1);
    mFadeAlpha[1] = 0xFF;
    mFadeAlpha[2] = 0xFF;
}

int cSceneryCluster::getPool() {
    return 0;
}

void cSceneryCluster::endCreate() {
}

// the identity through psCopyMtx44 with the position kept (its dead row 3 dropped): 96.81 -> 100
// lays the pieces out and lights them from the ground under the cluster
void cSceneryCluster::buildPieces() {
    beginBuild();
    if (!mBase->mbUseMatrix) {
        sVector4 position = mPosition;
        psCopyMtx44(&mRight, &gIdentityMatrix);
        psCopyVec4HiFirst(&mPosition, &position);
    }
    mLevel = 100;
    mBuildState = 1;
    mColour.c[0] = 120;
    mColour.c[1] = 120;
    mColour.c[2] = 120;
    u32 flags = mBase->ObjFlags;
    if (flags & SCNCLUSTER_FLAG_STRAIGHTLINE) {
        mPieceCount = layoutAlongLine();
    } else {
        mPieceCount = layoutScattered((flags >> 12) & 1);    // SCNCLUSTER_FLAG_RECTANGLE
    }
    if (mPieceCount == 0) {
        mMaxLod = 100;
        mPlacedCount = 0;
        mIntactFraction = 0.0f;
        mFlags = 0x80000;
        mpModel = 0;
        psCopyVec4(&mBoundingSphere, &gOrigin);
        mBoundingSphere.w = mBase->MaxSize / 2.0f;
        return;
    }
    mBuiltPieceCount = mPieceCount;
    mIntactFraction = 1.0f;
    mPlacedCount = 0;
    psCopyVec4(&mBoundingSphere, &gOrigin);
    mBoundingSphere.w = mBase->MaxSize / 2.0f;
    createModel();
    if (mpModel && mpModel->mpResource) {
        if (mBase->ObjFlags & 0x10000) {
            mMaxLod = 100;
        } else if (mpModel->mpResource->mMaxLod) {
            mMaxLod = mpModel->mpResource->mMaxLod;
        } else {
            mMaxLod = 100;
        }
        mLevel = 100;
        objectSetDefaultLightColour(this);
    } else {
        mFlags = 0x80000;
    }
    cGroundProbe probe;
    mPosition.y = traceGround(&probe);
    mHeightMin = mHeightMax = mPosition.y;
    if (mHeightMax >= 0.0f && !(probe.mHit.mFlags & 0x10)) {
        mBuildState = 2;
        mColour.c[0] = probe.mHit.mColour[0];
        mColour.c[1] = probe.mHit.mColour[1];
        mColour.c[2] = probe.mHit.mColour[2];
        mColour.c[3] = probe.mHit.mColour[3];
        objectSetLightColourFromColour(this, mBase->mfGroundLightFactor, mBase->mfGroundLightColourSaturation, mColour.c);
        modelUpdateBelowHeightFlag(mpModel, 0, 0.0f);
        if (placePieces()) {
            if (mBase->hasCollideTopBit()) {
                buildMergedModel();
            } else {
                freeModels();
                createModel();
            }
            mBuildState = 0;
        }
    }
}

cSceneryCluster::~cSceneryCluster() {
    destroyPieces();
}

void cSceneryCluster::destroyPieces() {
    if (mBase) {
        worldObjectSetPoolItem(this, 0);
        setHandle(0);
        for (int i = 0; i < mPieceCount; i++) {
            sSceneryPiece* piece = &mpPieces[i];
            if ((piece->mFlags & 8) && !(piece->mFlags & 2) && piece->mpNode) {
                removePieceNode(piece);
            }
        }
        freeModels();
        freeShadows();
        delete[] mpPieces;
        delete[] mpShadows;
        mpShadows = 0;
    }
}

// (slot 97): does the sphere touch one of the standing pieces?
bool cSceneryCluster::touchesSphere(const sSphere* sphere, const sVector4*) {
    if (sphere->y - sphere->w < mHeightMax && sphere->y + sphere->w > mHeightMin) {
        for (u8 i = 0; i < mPieceCount; i++) {
            if (mpPieces[i].mpNode && (mpPieces[i].mFlags & 8) && !(mpPieces[i].mFlags & 2)) {
                sSphere ball;
                sVector4 centre = psAdd3(mpPieces[i].mSphere, mPosition);
                psCopyVec4(&ball, &centre);
                ball.w = mpPieces[i].mSphere.w;
                f32 reach = ball.w + sphere->w;
                reach *= reach;
                bool hit = distanceSq(&ball, sphere) < reach;
                if (hit) {
                    return true;
                }
            }
        }
    }
    return false;
}

// a + b through the out-of-line vector add
inline sVector4 sumOf(const sVector4& a, const sVector4& b) {
    sVector4 sum = vec3Add(a, b);
    return sum;
}

// a - b through the out-of-line vector subtract
inline sVector4 differenceOf(const sVector4& a, const sVector4& b) {
    sVector4 difference = vec3Sub(a, b);
    return difference;
}

inline f32 squaredLengthOf(const sVector4& v) {
    return vec3SquaredLength(&v);
}

// (slot 98): does the segment hit the solid of the shape the sphere belongs to? The segment is tested in the
// solid record's frame (its rotation and offset placed at the solid's matrix) by the record's kind: capsule (0x97),
// sphere (0x96) or box; the world hit point goes to `point`
bool cSceneryCluster::hitsSegment(const sSegment* segment, const void* sphere, bool, sVector4* point) {
    sCollisionShape* shape = collisionShapeFromSphere((sVector4*)sphere);
    if (!shape) {
        return false;
    }
    if (!shape->mSolid) {
        return false;
    }
    if (!shape->mSolid->mpInfo) {
        return false;
    }
    sVector4 boxHit;
    __ct__8sVector4Fv(&boxHit);
    if (!boundsIntersectSegmentThroughInverse(reinterpret_cast<sBounds*>(&modelGetResource(mpModel)->mMin), segment, &shape->mSolid->mTransform, &boxHit)) {
        return false;
    }
    u16 kind;
    sContactInfo* info = contactInfoGetLinkedInfo(shape->mSolid->mpInfo, &kind);
    if (info) {
        cMatrix4x4 solid;
        matrixCopyByFloats(&solid, reinterpret_cast<cMatrix4x4*>(&shape->mSolid->mTransform));
        sMatrix world;
        __ct__10cMatrix4x4Fv(&world);
        sMatrix rotation;
        __ct__10cMatrix4x4Fv(&rotation);
        quaternionToRotationMatrix(&rotation, info->mBlockA);
        vec4Copy(&rotation.mRow[3], &gOrigin);
        matrixMultiply(&world, &rotation, reinterpret_cast<sMatrix*>(&solid));
        sVector4 offset;
        __ct__8sVector4Fv(&offset);
        matrixTransformDirection(&info->mOffset, &world, &offset);
        assignVector(&world.mRow[3], sumOf(shape->mSolid->mTransform.mRow[3], offset));
        sMatrix inverse;
        __ct__10cMatrix4x4Fv(&inverse);
        matrixInverse(&inverse, &world);
        sSegment local;
        sSegmentConstruct(&local);
        matrixTransformPoint(&segment->mStart, &inverse, &local.mStart);
        matrixTransformPoint(&segment->mEnd, &inverse, &local.mEnd);
        sVector4 hit;
        __ct__8sVector4Fv(&hit);
        if (kind == 0x97) {
            sCapsule capsule;
            capsuleConstruct(&capsule);
            collisionBoxCapsule(&info->mBox, &capsule);
            if (capsuleIntersectSegment(&capsule, &local, &hit)) {
                matrixTransformDirection(&hit, &world, &hit);
                vec3AddInPlace(&hit, &world.mRow[3]);
                sVector4 best;
                vec4CopyByFloats(&best, &gOrigin);
                f32 bestDistance = squaredLengthOf(differenceOf(segment->mStart, best));
                if (squaredLengthOf(differenceOf(segment->mStart, hit)) < bestDistance) {
                    vec4Copy(&best, &hit);
                    if (point) {
                        vec4Copy(point, &hit);
                    }
                    return true;
                }
            }
        } else if (kind == 0x96) {
            sSphere ball;
            sphereConstruct(&ball);
            ball.x = 0.0f;
            ball.y = 0.0f;
            ball.z = 0.0f;
            ball.w = info->mSphereRadius;
            f32 distance;
            if (sphereIntersectSegment(&ball, &local, &distance, &hit)) {
                matrixTransformDirection(&hit, &world, &hit);
                vec3AddInPlace(&hit, &world.mRow[3]);
                sVector4 best;
                vec4CopyByFloats(&best, &gOrigin);
                f32 bestDistance = squaredLengthOf(differenceOf(segment->mStart, best));
                if (squaredLengthOf(differenceOf(segment->mStart, hit)) < bestDistance) {
                    vec4Copy(&best, &hit);
                    if (point) {
                        vec4Copy(point, &hit);
                    }
                    return true;
                }
            }
        } else {
            if (boundsFindSegmentHit(&info->mBox, &local, &hit)) {
                matrixTransformDirection(&hit, &world, &hit);
                vec3AddInPlace(&hit, &world.mRow[3]);
                sVector4 best;
                vec4CopyByFloats(&best, &gOrigin);
                f32 bestDistance = squaredLengthOf(differenceOf(segment->mStart, best));
                if (squaredLengthOf(differenceOf(segment->mStart, hit)) < bestDistance) {
                    vec4Copy(&best, &hit);
                    if (point) {
                        vec4Copy(point, &hit);
                    }
                    return true;
                }
            }
        }
    }
    return false;
}

// takes a joint out of its parent's child list
inline void unlinkChild(sContactNode* parent, sContactNode* joint) {
    sContactNode* child = parent->mpSecond;
    if (child == joint) {
        parent->mpSecond = child->mpFirst;
        joint->mpFirst = 0;
        return;
    }
    for (; child; child = child->mpFirst) {
        if (child->mpFirst == joint) {
            child->mpFirst = joint->mpFirst;
            joint->mpFirst = 0;
            return;
        }
    }
}

// a piece is destroyed: with a dead model its joint takes the dead model's tree (in the cluster's merged model it
// is placed again at the cluster's position, scaled by the piece's size); without one the joint leaves the model and is
// deleted
void cSceneryCluster::removePieceNode(sSceneryPiece* piece) {
    if (mBase) {
        cNodeHierarchy* dead = mBase->DeadElement[piece->mType];
        if (dead) {
            sContactInfo* tree = reinterpret_cast<sContactInfo*>(dead->mpTree);
            if (piece->mpModel) {
                piece->mpNode->mpInfo = tree;
            } else if (mpModel) {
                jointReplaceByDefinition(static_cast<cJoint*>(piece->mpNode),
                                         reinterpret_cast<cJoint*>(mpModel->mpNode), tree);
                f32 size = piece->mSphere.w;
                cMatrix4x4 matrix = gIdentityMatrix;
                psCopyVec4(matrix.m[3], &mPosition);
                static_cast<cJoint*>(piece->mpNode)->placeAgainstParent(&matrix);
                sContactNode* node = piece->mpNode;
                psScaleVec4InPlace(&node->mTransform.mRow[0], size);
                psScaleVec4InPlace(&node->mTransform.mRow[1], size);
                psScaleVec4InPlace(&node->mTransform.mRow[2], size);
            }
            piece->mFlags |= 2;
        } else {
            sContactNode* node = piece->mpNode;
            if (node) {
                if (piece->mpModel) {
                    piece->mpModel->mpNode = 0;
                } else if (mpModel) {
                    unlinkChild(reinterpret_cast<sContactNode*>(mpModel->mpNode), node);
                }
                delete static_cast<cJoint*>(piece->mpNode);
            }
            piece->mpNode = 0;
            piece->mFlags = (piece->mFlags | 0x10) & 0xF7;
        }
    }
}

// (slot 67): the cluster's update. Its level is 0 while its model is in view, else 100. mBuildState is the build
// state: 1 waits for the ground under the cluster (lit by its colour), 2 places the pieces, 0 follows the level
int cSceneryCluster::onUpdate() {
    mFadeAlpha[2] = mFadeAlpha[1];
    if (!mBase) {
        return 0;
    }
    if (mFlags & 0x80000) {
        return 0;
    }
    u32 level;
    if (mpModel) {
        const sVector4* sphere = reinterpret_cast<sVector4*>(mpModel->mWorldEntry);
        if (isSphereVisible(sphere, 0, sphere->w)) {
            level = 0;
        } else {
            level = 100;
        }
    } else {
        level = 100;
    }
    switch (mBuildState) {
    case 1: {
        sVector2 ground(mPosition.x, mPosition.z);
        if (gWorldInstance && worldIsCellLoadedAt(gWorldInstance, &ground)) {
            cGroundProbe probe;
            mPosition.y = traceGround(&probe);
            mHeightMin = mHeightMax = mPosition.y;
            if (mHeightMax >= 0.0f && !(probe.mHit.mFlags & 0x10)) {
                mBuildState = 2;
                mColour.c[0] = probe.mHit.mColour[0];
                mColour.c[1] = probe.mHit.mColour[1];
                mColour.c[2] = probe.mHit.mColour[2];
                mColour.c[3] = probe.mHit.mColour[3];
                objectSetLightColourFromColour(this, mBase->mfGroundLightFactor, mBase->mfGroundLightColourSaturation, mColour.c);
                modelUpdateBelowHeightFlag(mpModel, 0, 0.0f);
            }
        }
        break;
    }
    case 2:
        if (placePieces()) {
            if (mBase->hasCollideTopBit()) {
                buildMergedModel();
            } else {
                freeModels();
                createModel();
            }
            mBuildState = 0;
        }
        break;
    case 0:
        if (level != mLevel) {
            changeLevel(level, mLevel);
        } else if (mbShadowsShown && level == 0) {
            updateShadows();
        }
        mLevel = level;
        break;
    }
    return 1;
}

// the cluster's level changes from `previous` to `level` (slot 67: 0 in view, 100 out of it). Coming into
// view the pieces are merged into one model with collision again, going out of it the merged model goes back to an
// empty one; leaving level 0 hides the shadows, reaching it brings them back
bool cSceneryCluster::changeLevel(u32 level, u32 previous) {
    if (!mBase) {
        return false;
    }
    if (level != 100 && previous == 100 && !mBase->hasCollideTopBit()) {
        freeModels();
        mpModel = buildMergedModel();
    }
    if (level == 100 && previous != 100 && !mBase->hasCollideTopBit()) {
        freeModels();
        for (u8 i = 0; i < mPieceCount; i++) {
            mpPieces[i].mpNode = 0;
        }
        createModel();
    }
    if (previous == 0) {
        mbShadowsShown = 0;
        hideShadows();
    }
    if (level == 0) {
        mbShadowsShown = 1;
        updateShadows();
    }
    return true;
}

void cSceneryCluster::hideShadows() {
    freeShadows();
}

// the four corners of a shadow square (x and z)
struct sMatrixXZ {
  sVectorXZ mRow[4];
};

// the world the shadows go into
static inline cWorld* currentWorld() { return gWorld; }

// the corners of a turned shadow square (flatQuadFromPlacement) as the rows of a matrix: x and z, y and w 0
static inline void setRowsXZ(sMatrix& m, const sMatrixXZ& turn) {
    for (int i = 0; i < 4; i++) {
        m.mRow[i].x = turn.mRow[i].x;
        m.mRow[i].z = turn.mRow[i].z;
        m.mRow[i].y = 0.0f;
        m.mRow[i].w = 0.0f;
    }
}

// the shadow decals under the cluster: faded by the distance from the nearest
// camera and the height above the ground, made again (one, or one per piece) when there is none
void cSceneryCluster::updateShadows() {
    f32 fov;
    f32 alpha;
    f32 distance;
    f32 fadeStart;
    sSceneryClusterBase* base = mBase;
    sSprite* sprite = static_cast<sSprite*>(base->mpShadowSprite);
    f32 scale = base->mShadowScaleFactor;
    if (!sprite) {
        freeShadows();
        return;
    }
    if (!mpModel || !mpModel->mpResource) {
        return;
    }
    int rebuild = mpShadows[0] == 0;
    cCamera* camera = cameraFindNearestToPosition(&mPosition, 1);
    if (!camera) {
        freeShadows();
        return;
    }
    fov = camera->mpView->mFov;
    distance = cameraNearestDistance(&mPosition, 0, 0);
    distance *= fov;
    cNodeHierarchy* resource = mpModel->mpResource;
    cLevelSettings* settings = gLevelSettings;
    f32 size = resource->mMax.z - resource->mMin.z;
    size *= 0.5f * scale;
    f32 grow = clampInPlace(size, 1.0f, 3.0f);
    cRenderParams* params = settings->mpCurrentRenderParams;
    f32 viewDistance = params->mfSceneryClusterShadowDecalViewDistance;
    f32 fadeEnd = viewDistance * grow;
    f32 alphaDistance = params->mfSceneryClusterShadowDecalAlphaDistance;
    fadeStart = alphaDistance * grow;
    if (distance > fadeEnd) {
        freeShadows();
        return;
    }
    cGroundProbe probe;
    psCopyVec4Pairs(probe.mStart, &mPosition);
    probe.trace(this);
    f32 height = mPosition.y - probe.mStart.y;
    f32 fadeScale;
    f32 lift = height / 45.0f;
    if (height > 45.0f) {
        freeShadows();
        return;
    }
    fadeScale = 1.0f / (fadeEnd - fadeStart);
    alpha = 0.003921569f * mFadeAlpha[0];
    if (distance > fadeStart) {
        alpha = 1.0f - fadeScale * (distance - fadeStart);
        clampMinInPlace(alpha, 0.0f);
    }
    if (alpha < 0.005f) {
        fadeScale = 0.0f;
    } else {
        f32 none = 0.0f;
        if (lift > none) {
            alpha *= 1.0f - lift;
            alpha = alpha < none ? none : alpha;
        }
        alpha *= 4.0f;
    }
    if (alpha < 0.005f && rebuild) {
        freeShadows();
        return;
    }
    if (!probe.mHit.isHit() || (probe.mHit.mFlags & 0x10)) {
        freeShadows();
        return;
    }
    if (rebuild) {
        freeShadows();
        if (!base->mShadowPerNode) {
            sMatrixXZ turn;
            flatQuadFromPlacement(&turn, height, size, reinterpret_cast<const sMatrix*>(&mRight));
            sMatrix corners;
            setRowsXZ(corners, turn);
            f32 uv[4];
            uv[0] = 0.0f;
            uv[1] = 0.0f;
            uv[2] = 1.0f;
            uv[3] = 1.0f;
            sVector4 normals[5];                    // the four corners' and the centre's
            psCopyVec4(&normals[4], &probe.mAim);
            for (int i = 0; i < 4; i++) {
                psCopyVec4(&probe.mStart, &mPosition);
                probe.mStart.x = corners.mRow[i].x;
                probe.mStart.z = corners.mRow[i].z;
                probe.trace(this);
                psCopyVec4(&normals[i], &probe.mAim);
                corners.mRow[i].y = probe.mStart.y;
            }
            mpShadows[0] = decalCreateOnPoints(this, currentWorld(), spriteToIndex(sprite), &corners, uv, 0, normals, 0, 0, 0, 0);
        } else {
            for (u32 n = 0; n < mPieceCount; n++) {
                sMatrix placement = *reinterpret_cast<const sMatrix*>(&mRight);
                psAddVec3To(&placement.mRow[3], &mpPieces[n].mSphere);
                sMatrixXZ turn;
                flatQuadFromPlacement(&turn, height, size, &placement);
                sMatrix corners;
                setRowsXZ(corners, turn);
                f32 uv[4];
                uv[0] = 0.0f;
                uv[1] = 0.0f;
                uv[2] = 1.0f;
                uv[3] = 1.0f;
                sVector4 normals[5];                    // the four corners' and the centre's
                psCopyVec4(&normals[4], &probe.mAim);
                for (int i = 0; i < 4; i++) {
                    psCopyVec4(&probe.mStart, &placement.mRow[3]);
                    probe.mStart.x = corners.mRow[i].x;
                    probe.mStart.z = corners.mRow[i].z;
                    probe.trace(this);
                    psCopyVec4(&normals[i], &probe.mAim);
                    corners.mRow[i].y = probe.mStart.y;
                }
                mpShadows[n] = decalCreateOnPoints(this, currentWorld(), spriteToIndex(sprite), &corners, uv, 0, normals, 0, 0, 0, 0);
            }
        }
    }
    if (mpShadows[0]) {
        sU8Color colour = gRenderParams->mShadowColor;
        f32 strength = alpha * gRenderParams->mShadowStrength;
        psScaleColourRgb(&colour.r, strength);
        colour.a = 0xFF;
        u32 count;
        if (base->mShadowPerNode) {
            count = mPieceCount;
        } else {
            count = 1;
        }
        for (u32 i = 0; i < count; i++) {
            if (mpShadows[i]) {
                decalSetColourOfOwner(mpShadows[i], this, &colour.r);
            }
        }
        spriteSetColour(sprite, reinterpret_cast<const sU8Color*>(gProbeColour));
        mbShadowsShown = 1;
    }
}

// releases the shadow decals the cluster still owns
void cSceneryCluster::freeShadows() {
    if (mpShadows && mpShadows[0]) {
        u32 count;
        if (mBase->mShadowPerNode) {
            count = mPieceCount;
        } else {
            count = 1;
        }
        for (u32 i = 0; i < count; i++) {
            if (mpShadows[i] && mpShadows[i]->mpOwner == this) {
                mpShadows[i]->release();
            }
            mpShadows[i] = 0;
        }
    }
}

// the size of a piece's model (its radius scaled by the piece's size, doubled); 1 without a model
f32 cSceneryCluster::pieceRadius(int index) {
    sSceneryClusterBase* base = mBase;
    if (!base) {
        return 0.0f;
    }
    sSceneryPiece* piece = &mpPieces[index];
    u8 type = piece->mType;
    cNodeHierarchy* model;
    if (piece->mFlags & 2) {
        model = base->DeadElement[type];
    } else {
        model = base->Element[type];
    }
    if (model) {
        return 2.0f * (model->mSize * mpPieces[index].mSphere.w);
    }
    return 1.0f;
}

// MSL's float form of atan2 (inline over the double one)
inline f32 atan2f(f32 y, f32 x) {
    return atan2(y, x);
}

// a random value in [-range / 2, range / 2)
inline f32 randomCentred(const f32& range) {
    return randomFloatBelowSkipOne(range) - range / 2;
}

// low plus a random value below span
inline f32 randomRange(const f32& low, const f32& span) {
    return low + randomFloatBelowSkipOne(span);
}

// the tries a piece gets to keep its distance
template <class B> inline u32 spacingTries(const B* base) {
    u32 tries = 5;
    if (base->mbHonourSpacingOverNumber) {
        tries = 15;
    }
    return tries;
}

// lays the pieces out at random (seeded by Seed) over the cluster's area, a MaxSize x MaxLength rectangle or a
// disc of diameter MaxSize, turned with the cluster; a piece closer than MinSep to an earlier one is tried again (5 times,
// 15 with mbHonourSpacingOverNumber, which then ends the layout early instead of keeping it). Each piece takes an element
// type that still has some of its NumOfElement left. Returns the number of pieces
u16 cSceneryCluster::layoutScattered(u32 rectangle) {
    u32 maxTries;
    f32 z;
    s16 j;  // the spacing loop's index
    if (!mBase) {
        return 0;
    }
    mPieceCount = 0;
    u16 used[8];
    for (s16 type = mBase->MaxUsedTypes - 1; type >= 0; type--) {
        used[type] = 0;
        mPieceCount += mBase->NumOfElement[type];
    }
    if (mPieceCount == 0) {
        return mPieceCount;
    }
    mpPieces = new (gLevelTag, 0) sSceneryPiece[mPieceCount];
    if (mBase->mShadowTexture) {
        if (mBase->mShadowPerNode) {
            mpShadows = new (gLevelTag, 0) cKeptDecal*[mPieceCount];
            for (u32 i = 0; i < mPieceCount; i++) {
                mpShadows[i] = 0;
            }
        } else {
            mpShadows = new (gLevelTag, 0) cKeptDecal*[1];
            mpShadows[0] = 0;
        }
    }
    if (mpPieces) {
        randomSetIndexC(Seed);
        randomSetIndexA(Seed);
        f32 minSeparation = mBase->MinSep * mBase->MinSep;
        // unused
        f32 count = 0.0f;
        if (rectangle) {
            count = 1.0f;
        }
        count += mPieceCount;
        for (s16 i = 0; i < mPieceCount; i++) {
            u8 tries = 0;
            mpPieces[i].mpModel = 0;
            mpPieces[i].mpNode = 0;
            maxTries = spacingTries(mBase);
            bool spaced;
            do {
                if (rectangle) {
                    mpPieces[i].mSphere.x = randomCentred(mBase->MaxSize);
                    mpPieces[i].mSphere.y = 0.0f;
                    mpPieces[i].mSphere.z = randomCentred(mBase->MaxLength);
                    mpPieces[i].mSphere.w = 1.0f;
                    psXformDirInPlace(&mpPieces[i].mSphere, &mpPieces[i].mSphere, &mRight);
                } else {
                    mpPieces[i].mSphere.x = randomFloatBelowSkipOne(mBase->MaxSize / 2);
                    mpPieces[i].mSphere.y = 0.0f;
                    mpPieces[i].mSphere.z = 0.0f;
                    mpPieces[i].mSphere.w = 1.0f;
                    f32 angle = randomFloatBelowSkipOne(6.2831855f);
                    sVector4* centre = &mpPieces[i].mSphere;
                    f32 sine = sin(angle);
                    f32 cosine = cos(angle);
                    z = centre->z;
                    f32 x = centre->x;
                    centre->z = cosine * z - sine * x;
                    centre->x = sine * z + cosine * x;
                    psXformDir3(&mpPieces[i].mSphere, &mpPieces[i].mSphere, &mRight);
                }
                mpPieces[i].mSphere.y = 0.0f;
                mpPieces[i].mSphere.w = 1.0f;
                spaced = true;
                if (psDot3(&mpPieces[i].mSphere, &mpPieces[i].mSphere) < mBase->MaxSize * mBase->MaxSize && i > 0) {
                    for (j = 0; j < i; j++) {
                        sVector2 offset;
                        offset.x = mpPieces[i].mSphere.x - mpPieces[j].mSphere.x;
                        offset.y = mpPieces[i].mSphere.z - mpPieces[j].mSphere.z;
                        if (offset.x * offset.x + offset.y * offset.y < minSeparation) {
                            spaced = false;
                            break;
                        }
                    }
                }
            } while (!spaced && tries++ < maxTries);
            if (spaced == true || !mBase->mbHonourSpacingOverNumber) {
                u8 type;
                do {
                    type = randomFloatBelowSkipOne(mBase->MaxUsedTypes);
                } while (used[type] >= mBase->NumOfElement[type]);
                used[type]++;
                mpPieces[i].mType = type;
                mpPieces[i].mFlags = 0;
                psCopyVec4(&mpPieces[i].mAngles, &gOrigin);
                psCopyVec4(&mpPieces[i].mUp, &gOrigin);
                mpPieces[i].mUp.y = 1.0f;
                if (mBase->ObjFlags & SCNCLUSTER_FLAG_RANDOMANGLES) {
                    mpPieces[i].mAngles.y = randomFloatBelow(6.2831855f);
                } else if (mBase->ObjFlags & SCNCLUSTER_FLAG_90DEGREEANGLES) {
                    u8 quarter = randomByteBelow(4);
                    mpPieces[i].mAngles.y = 3.1415927f * quarter / 2;
                } else {
                    mpPieces[i].mAngles.y = atan2f(mForward.x, mForward.z);
                    mpPieces[i].mAngles.y += mBase->ScnComponentAngle;
                }
                if (mBase->ObjFlags & SCNCLUSTER_FLAG_RANDOMSIZE) {
                    mpPieces[i].mSphere.w = randomRange(mBase->MinScnComponentSize, mBase->MaxScnComponentSize);
                } else {
                    mpPieces[i].mSphere.w = 1.0f;
                }
            } else {
                mPieceCount = i;
            }
        }
    } else {
        mFlags |= 0x80000;
    }
    return mPieceCount;
}

// lays the pieces out along the cluster's forward line, MaxLength long (SCNCLUSTER_FLAG_STRAIGHTLINE): MinSep
// plus up to MaxSep apart, each up to MaxSize / 2 to either side. A first pass with the same random draws counts them.
// Returns the number of pieces
u16 cSceneryCluster::layoutAlongLine() {
    if (!mBase) {
        return 0;
    }
    mPieceCount = 0;
    randomSetIndexC(Seed);
    randomSetIndexA(Seed);
    for (f32 along = 0.0f; along < mBase->MaxLength; along += randomRange(mBase->MinSep, mBase->MaxSep)) {
        randomCentred(mBase->MaxSize);
        randomFloatBelowSkipOne(mBase->MaxScnComponentSize);
        randomFloatBelowSkipOne(mBase->MaxUsedTypes);
        mPieceCount++;
    }
    if (mPieceCount == 0) {
        return mPieceCount;
    }
    mpPieces = new (gLevelTag, 0) sSceneryPiece[mPieceCount];
    if (mBase->mShadowTexture) {
        if (mBase->mShadowPerNode) {
            mpShadows = new (gLevelTag, 0) cKeptDecal*[mPieceCount];
            for (u32 i = 0; i < mPieceCount; i++) {
                mpShadows[i] = 0;
            }
        } else {
            mpShadows = new (gLevelTag, 0) cKeptDecal*[1];
            mpShadows[0] = 0;
        }
    }
    randomSetIndexC(Seed);
    randomSetIndexA(Seed);
    if (mpPieces) {
        int i = 0;
        for (f32 along = 0.0f; along < mBase->MaxLength; along += randomRange(mBase->MinSep, mBase->MaxSep)) {
            f32 side = randomCentred(mBase->MaxSize);
            const f32& low = mBase->MinScnComponentSize;
            f32 size = low + randomFloatBelowSkipOne(mBase->MaxScnComponentSize);
            u8 type = randomFloatBelowSkipOne(mBase->MaxUsedTypes);
            sSceneryPiece* piece = &mpPieces[i];
            piece->mSphere.x = side;
            piece->mSphere.y = 0.0f;
            piece->mSphere.z = -along;
            psXformDir3(&piece->mSphere, &piece->mSphere, &mRight);
            piece->mType = type;
            piece->mFlags = 0;
            piece->mpModel = 0;
            piece->mpNode = 0;
            if (mBase->ObjFlags & SCNCLUSTER_FLAG_RANDOMANGLES) {
                piece->mAngles.y = randomFloatBelow(6.2831855f);
            } else if (mBase->ObjFlags & SCNCLUSTER_FLAG_90DEGREEANGLES) {
                u8 quarter = randomByteBelow(4);
                piece->mAngles.y = 3.1415927f * quarter / 2;
            } else {
                piece->mAngles.y = atan2f(mForward.x, mForward.z);
                piece->mAngles.y += mBase->ScnComponentAngle;
            }
            if (mBase->ObjFlags & SCNCLUSTER_FLAG_RANDOMSIZE) {
                piece->mSphere.w = size;
            } else {
                piece->mSphere.w = 1.0f;
            }
            i++;
        }
    } else {
        mFlags |= 0x80000;
    }
    return mPieceCount;
}

// sets the pieces on the ground, from the first one not placed yet (mPlacedCount counts the placed ones): each takes
// the ground's height, normal and shaded colour (or the water's height and the up axis when it stands in water) and
// widens the cluster's height range (mHeightMin / mHeightMax); a piece over no ground keeps the default colour
bool cSceneryCluster::placePieces() {
    if (!mBase) {
        return false;
    }
    for (u16 i = mPlacedCount; i < mPieceCount; i++) {
        cGroundProbe probe;
        sVector4 start = psAdd3(mpPieces[i].mSphere, mPosition);
        psCopyVec4(&probe.mStart, &start);
        mpPieces[i].mSphere.y = probe.trace(0);
        if (mpPieces[i].mSphere.y >= 0.0f && !(probe.mHit.mFlags & 0x10)) {
            colourMakeShadeAndTint(mpPieces[i].mColour, probe.mHit.mColour, mBase->mfGroundLightFactor,
                                   mBase->mfGroundLightColourSaturation);
            psCopyVec4(&mpPieces[i].mUp, &probe.mHit.mNormal);
            mpPieces[i].mSphere.y -= mPosition.y;
            sWaterHit water;
            sVector4 point = psAdd3(mpPieces[i].mSphere, mPosition);
            psCopyVec4Pairs(water.mPosition, &point);
            f32 x = water.mPosition.x;
            f32 z = water.mPosition.z;
            sVectorXZ xz;
            xz.x = x;
            xz.z = z;
            waterFillHitAtPoint(gWorld, &xz, &water);
            if (water.mPosition.y > probe.mHit.mPosition.y) {
                mpPieces[i].mSphere.y = water.mPosition.y - mPosition.y;
                mpPieces[i].mFlags |= 0x20;
                psCopyVec4(&mpPieces[i].mUp, &gAxisY);
            }
            if (i == 0) {
                mHeightMax = mPosition.y + mpPieces[i].mSphere.y + pieceRadius(i);
                mHeightMin = mPosition.y + mpPieces[i].mSphere.y;
            } else {
                f32 height = mPosition.y + mpPieces[i].mSphere.y;
                if (height + pieceRadius(i) > mHeightMax) {
                    mHeightMax = height + pieceRadius(i);
                }
                if (height < mHeightMin) {
                    mHeightMin = height;
                }
            }
            mpPieces[i].mFlags |= 8;
            mPlacedCount++;
        } else {
            sSceneryPiece* piece = &mpPieces[i];
            piece->mColour[0] = kColourByteGrey[0];
            piece->mColour[1] = kColourByteGrey[1];
            piece->mColour[2] = kColourByteGrey[2];
            piece->mColour[3] = kColourByteGrey[3];
        }
    }
    mFlags &= ~0x10000;
    recentre();
    return true;
}

// the centre of the cluster's pieces (relative to its position): their average, then ten rounds of a search
// that moves a probe from the centre halfway towards the farthest piece and keeps whichever point has the nearest
// farthest piece (the probe's steps halve each time)
void cSceneryCluster::findCentre(sVector4* centre) {
    psCopyVec4(centre, &gOrigin);
    u32 i = 0;
    if (mPieceCount != 0) {
        for (; i < mPieceCount; i++) {
            psAddVec3ToStoreZHi(centre, &mpPieces[i].mSphere);
        }
    }
    f32 count = mPieceCount;
    if (count > 1e-6f) {
        f32 scale = 1.0f / count;
        centre->x *= scale;
        centre->y *= scale;
        centre->z *= scale;
    } else {
        centre->x = centre->y = centre->z = 0.0f;
    }
    int pass = 10;
    while (pass-- != 0) {
        int farIndex = -1;
        f32 farthest = 0.0f;
        for (u32 j = 0; j < mPieceCount; j++) {
            sVector4 offset = psSub3Pairs(*centre, mpPieces[j].mSphere);
            f32 distance = vecLength(&offset);
            if (distance > farthest) {
                farthest = distance;
                farIndex = j;
            }
        }
        if (farIndex != -1) {
            sVector4 step = psSub3(mpPieces[farIndex].mSphere, *centre);
            psScaleVec4InPlace(&step, 0.5f);
            sVector4 probe = psAdd3(*centre, step);
            int k = 10;
            while (k-- != 0) {
                f32 worst = 0.0f;
                for (u32 j = 0; j < mPieceCount; j++) {
                    sVector4 offset = psSub3Pairs(probe, mpPieces[j].mSphere);
                    f32 distance = vecLength(&offset);
                    worst = distance > worst ? distance : worst;
                }
                psScaleVec4InPlace(&step, 0.5f);
                if (worst < farthest) {
                    farthest = worst;
                    psCopyVec4(centre, &probe);
                    psAddVec3To(&probe, &step);
                } else {
                    psSubVec3From(&probe, &step);
                }
            }
        }
    }
}

// moves the cluster's position to the centre of its placed pieces, the pieces with it, and makes
// mBoundingSphere the bounding sphere around them (radius 1.25 times the farthest piece's reach)
void cSceneryCluster::recentre() {
    if (mBase) {
        sVector4 centre;
        findCentre(&centre);
        psAddVec3To(&mPosition, &centre);
        psCopyVec4(&mBoundingSphere, &gOrigin);
        mBoundingSphere.w = 0.0f;
        for (u16 i = 0; i < mPieceCount; i++) {
            sSceneryPiece* piece = &mpPieces[i];
            if (piece->mFlags & 8) {
                f32 size = piece->mSphere.w;
                psSubVec3From(&piece->mSphere, &centre);
                f32 radius = pieceRadius(i);
                f32 reach = radius / 2.0f + vecLength(&mpPieces[i].mSphere);
                reach *= reach;
                if (reach > mBoundingSphere.w) {
                    mBoundingSphere.w = reach;
                }
                mpPieces[i].mSphere.w = size;
            }
        }
        mBoundingSphere.w = 1.25f * psSqrtNewton(mBoundingSphere.w);
    }
}

// deletes the cluster's model and each piece's own one (taken out of the world first)
void cSceneryCluster::freeModels() {
    if (mpModel) {
        delete mpModel;
        mpModel = 0;
    }
    if (mpPieces) {
        for (u32 i = 0; i < mPieceCount; i++) {
            sSceneryPiece* piece = &mpPieces[i];
            cAnimatedModel* model = piece->mpModel;
            if (model) {
                if (model->mpQuadtreeCell) {
                    worldRemoveEntry(gWorld, model->mWorldEntry);
                    model->mShapeFlags = 0;
                }
                delete model;
                piece->mpModel = 0;
            }
        }
    }
    mLevel = 100;
}

// v.xyz scaled to length 1 (0 when it is about 0), w untouched
inline sVector4* normalise3(sVector4* v) {
    f32 length = vecLength(v);
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v->x *= scale;
        v->y *= scale;
        v->z *= scale;
    } else {
        v->x = v->y = v->z = 0.0f;
    }
    return v;
}

// the merged model of the cluster: a joint per placed piece (its element's, or dead element's, tree) under an
// empty root at the cluster's matrix, turned by the piece's angle (and onto the ground's normal with
// SCNCLUSTER_FLAG_ALIGNTOTERRAINNORMAL) and scaled by its size. A cluster that fades near the camera gives each piece a
// model of its own in the world (with collision) instead of putting the joint under the root. mMaxJointRadius becomes the largest
// piece radius
cAnimatedModel* cSceneryCluster::buildMergedModel() {
    // the tilt's objects first
    sVector4 axis;
    sQuat tilt;
    sVector4 position;
    if (!mBase) {
        return 0;
    }
    mFlags &= ~0x1000;
    u32 ownModels = mBase->fadesNearCamera();
    freeModels();
    mpModel = static_cast<cAnimatedModel*>(new cModelInstance(this));
    psCopyVec4HiFirst(mpModel->pad_40, &mBoundingSphere);
    modelSetResourceOnce(mpModel, mBase->Element[0]);
    cJoint* root = new cJoint(0);
    mpModel->mpNode = reinterpret_cast<cModelNode*>(root);
    cMatrix4x4 matrix = gIdentityMatrix;
    psCopyVec4(matrix.m[3], &mPosition);
    root->placeAgainstParent(&matrix);
    mMaxJointRadius = 0.0f;
    for (u16 i = 0; i < mPieceCount; i++) {
        sSceneryPiece* piece = &mpPieces[i];
        piece->mpNode = 0;
        if ((piece->mFlags & 0x18) == 8) {
            if (piece->mFlags & 2) {
                if (mBase->DeadElement[piece->mType]) {
                    piece->mpNode = new cJoint(reinterpret_cast<sContactInfo*>(mBase->DeadElement[piece->mType]->mpTree));
                } else {
                    piece->mFlags &= 0xF7;
                }
            } else {
                if (mBase->Element[piece->mType]) {
                    piece->mpNode = new cJoint(reinterpret_cast<sContactInfo*>(mBase->Element[piece->mType]->mpTree));
                } else {
                    piece->mFlags &= 0xF7;
                }
            }
            cJoint* joint = static_cast<cJoint*>(piece->mpNode);
            if (joint) {
                psCopyVec4(&joint->mLocalPosition, &piece->mSphere);
                joint->mLocalPosition.w = 1.0f;
                joint->mUserIndex = i;
                if (joint->mpInfo) {
                    sQuat* rotation = reinterpret_cast<sQuat*>(&joint->mRotationX);
                    *rotation = kQuaternionIdentity;
                    if (!ownModels) {
                        if (!root->mpSecond) {
                            root->mpSecond = joint;
                        } else {
                            sContactNode* last = root->mpSecond;
                            while (last->mpFirst) {
                                last = last->mpFirst;
                            }
                            last->mpFirst = joint;
                        }
                        joint->mpFirst = 0;
                    }
                    f32 yaw = piece->mAngles.y;
                    sQuat turned = *rotation;
                    f32 cosine = cos(yaw / 2.0f);
                    f32 sine = sin(yaw / 2.0f);
                    rotation->x = turned.x * cosine - turned.z * sine;
                    rotation->y = turned.w * sine + turned.y * cosine;
                    rotation->z = turned.z * cosine + turned.x * sine;
                    rotation->w = turned.w * cosine - turned.y * sine;
                    f32 size = piece->mSphere.w;
                    jointPlaceAgainstParent(joint, &root->mTransform);
                    if (mBase->ObjFlags & SCNCLUSTER_FLAG_ALIGNTOTERRAINNORMAL) {
                        f32 angle = acos(psDot3(&piece->mUp, &gAxisY));
                        if (angle > 0.0f) {
                            f32 x;
                            f32 y;
                            f32 z;
                            f32 half;
                            f32 tiltSine;
                            axis.x = gAxisY.y * piece->mUp.z - gAxisY.z * piece->mUp.y;
                            axis.y = gAxisY.z * piece->mUp.x - gAxisY.x * piece->mUp.z;
                            axis.z = gAxisY.x * piece->mUp.y - gAxisY.y * piece->mUp.x;
                            axis.w = gAxisY.w;
                            normalise3(&axis);
                            half = angle / 2.0f;
                            z = axis.z;
                            y = axis.y;
                            x = axis.x;
                            tiltSine = sin(half);
                            f32 tiltCosine = cos(half);
                            tilt.w = tiltCosine;
                            tilt.x = tiltSine * x;
                            tilt.y = tiltSine * y;
                            tilt.z = tiltSine * z;
                            sMatrix tiltMatrix;
                            quaternionToRotationMatrix(&tiltMatrix, &tilt);
                            psCopyVec4(&tiltMatrix.mRow[3], &gAxisW);
                            sMatrix placement = joint->mTransform;
                            position = placement.mRow[3];
                            psCopyVec4(&placement.mRow[3], &gAxisW);
                            matrixMultiply(&joint->mTransform, &placement, &tiltMatrix);
                            psCopyVec4(&joint->mTransform.mRow[3], &position);
                        }
                    }
                    psScaleVec4InPlace(&joint->mTransform.mRow[0], size);
                    psScaleVec4InPlace(&joint->mTransform.mRow[1], size);
                    psScaleVec4InPlace(&joint->mTransform.mRow[2], size);
                    jointUpdateWorldSphere(joint);
                    joint->mSphere.w *= size;
                    if (joint->mSphere.w > mMaxJointRadius) {
                        mMaxJointRadius = joint->mSphere.w;
                    }
                    if (ownModels) {
                        cAnimatedModel* model = static_cast<cAnimatedModel*>(new cModelInstance(this));
                        piece->mpModel = model;
                        if (model) {
                            psCopyVec4HiFirst(model->pad_40, &joint->mSphere);
                            modelSetResourceOnce(model, mBase->Element[0]);
                            model->mpNode = reinterpret_cast<cModelNode*>(joint);
                            psCopyVec4HiFirst(model->mWorldEntry, &joint->mSphere);
                            worldInsertEntry(gWorld, reinterpret_cast<sQuadtreeObject*>(model->mWorldEntry), 0);
                            if (mBase->hasCollideTopBit()) {
                                modelSetShapeFlags(model, mBase->CollideType | 0x20000000);
                            } else {
                                modelSetShapeFlags(model, 0x10000);
                            }
                            // the second argument is the matrix to test (0: the model's own)
                            modelUpdateBelowHeightFlag(model, reinterpret_cast<int>(&reinterpret_cast<sContactNode*>(model->mpNode)->mTransform), 0.0f);
                        } else {
                            delete static_cast<cJoint*>(piece->mpNode);
                            piece->mpNode = 0;
                        }
                    }
                }
            }
        }
        setPieceFade(piece, mBase->mfAlphaFadeDistBias, mBase->mfAlphaFadeDistMax);
    }
    modelPlaceAtMatrix(mpModel, reinterpret_cast<const sMatrix*>(&mRight));
    modelUpdateBelowHeightFlag(mpModel, 0, 0.0f);
    return mpModel;
}

// an empty model for the cluster: its sphere, the first element's resource and an empty joint tree, placed
// the cluster's matrix
cAnimatedModel* cSceneryCluster::createModel() {
    if (!mBase) {
        return 0;
    }
    mpModel = static_cast<cAnimatedModel*>(new cModelInstance(this));
    if (mpModel) {
        psCopyVec4HiFirst(mpModel->pad_40, &mBoundingSphere);  // the model's bounding sphere (radius mLocalRadius)
        modelSetResourceOnce(mpModel, mBase->Element[0]);
        mpModel->mpNode = reinterpret_cast<cModelNode*>(new cJoint(0));
        mFlags |= 0x21000;
        modelPlaceAtMatrix(mpModel, reinterpret_cast<const sMatrix*>(&mRight));
        mpModel->placeJoints();
        mFlags &= ~0x20000;
    }
    return mpModel;
}

// the fade distances of a piece's model (15 / 60 / 0.4 / 40) with the given bias and maximum
void setPieceFade(sSceneryPiece* piece, f32 bias, f32 maximum) {
    if (piece->mpNode) {
        f32 params[4];
        params[0] = 15.0f;
        params[1] = 60.0f;
        params[2] = 0.4f;
        params[3] = 40.0f;
        fadeSetDistances(&piece->mDistanceFade, params, piece->mpNode->mSphere.w, bias, maximum);
    }
}

// the joint visitor of the draw: draws the piece the joint stands for
void drawPieceJoint(sContactNode* joint, cSceneryCluster* cluster) {
    cluster->drawPiece(&cluster->mpPieces[joint->mUserIndex], &joint->mTransform.mRow[3], &joint->mSphere);
}

// the alpha of a piece near the camera (ObjFlags 0x20000): 0 inside the sphere's fade band around the camera,
// 1 beyond it, scaled by how much the piece stands along the camera's view on the ground plane; 0..240 (255.99 above)
// how far into the fade band (not below 0)
static inline f32 bandShare(f32 distance, f32 start, f32 band) {
    f32 share = distance - start;
    share /= band;
    if (share < 0.0f) {
        share = 0.0f;
    }
    return share;
}
u8 cSceneryCluster::cameraFadeAlpha(const sVector4* sphere) {
    f32 distance = psSqrtNewton(distanceSq(&gCameraFadeEye, sphere));
    f32 reach;
    f32 band = sphere->w;
    reach = gCameraFadeEye.w;
    if (mBase->hasCollideTopBit() && band > 10.0f) {
        band = sphere->y - gCameraFadeLookPoint.y;
    } else if (band > 12.0f) {
        band *= 0.7f;
    } else if (band > 8.0f) {
        band *= 0.075f * (band - 10.0f) + 0.7f;
    }
    if (band > reach) {
        f32 swap = band;
        band = reach;
        reach = swap;
    }
    f32 alpha = 1.0f;
    if (distance < 0.5f * band + reach) {
        f32 start = reach - 0.5f * band;
        if (distance > start) {
            alpha = bandShare(distance, start, band);
        } else {
            alpha = 0.0f;
        }
    }
    sVector4 eye;
    eye = gCurrentView->mAttach.mPosition;
    sVector4 forward;
    forward = gCurrentView->mAttach.mForward;
    psCopyVec4(&forward, normalise3(&forward));
    sVector4 targetAhead = psScale4XyFirst(forward, psSqrtNewton(psLengthSq3(&psSub3(gCameraFadeLookPoint, eye))));
    psCopyVec4(&forward, &targetAhead);
    sVector2 ahead;
    ahead.x = forward.x;
    ahead.y = forward.z;
    sVector2 toSphere;
    toSphere.x = sphere->x - eye.x;
    toSphere.y = sphere->z - eye.z;
    f32 aheadLengthSq = ahead.x * ahead.x + ahead.y * ahead.y;
    f32 along = (ahead.x * toSphere.x + ahead.y * toSphere.y) / psSqrtNewton(aheadLengthSq);
    f32 lengthSq = ahead.x * ahead.x + ahead.y * ahead.y;
    along *= along;
    f32 share = along / lengthSq;
    share = clampInPlace(share, 0.0f, 1.0f);
    alpha *= psSqrtNewton(share);
    if (mBase->hasCollideTopBit()) {
        alpha = 191.99f * alpha + 64.0f;
    } else {
        alpha *= 255.9f;
    }
    if (alpha - 16.0f < 0.0f) {
        alpha = 0.0f;
    }
    if (240.0f - alpha < 0.0f) {
        alpha = 255.99f;
    }
    return alpha;
}

// the draw alpha level, written only when it changes
static inline void setAlphaLevel(const u8& level) {
    u8 value = level;
    if (gAlphaLevel != value) {
        gAlphaLevel = value;
    }
}

// the draw state of one piece: the distance fade (ObjFlags 0x40000) and the camera fade
// give its alpha level; its colour goes to the draw colour gMaterialColour; false when it has faded out
bool cSceneryCluster::drawPiece(sSceneryPiece* piece, const sVector4* position, const sVector4* sphere) {
    u32 flags = mBase->ObjFlags;
    u8 alpha = 0xFF;
    if (flags & 0x40000) {
        if (!fadeComputeAlpha(&piece->mDistanceFade, &position->x, &alpha)) {
            return false;
        }
    }
    u8 cameraAlpha = 0xFF;
    if (mFadeAlpha[2] < 0xFF && (flags & 0x20000)) {
        cameraAlpha = cameraFadeAlpha(sphere);
        if (cameraAlpha < 0xFF) {
            alpha = (u32)(alpha * cameraAlpha) / 255;
        }
    }
    if (alpha < 0xFF) {
        setAlphaLevel(alpha);
        gDrawPass = cameraAlpha < 0xFF;
        gDrawLevel = 1;
    } else {
        restoreDrawState();
    }
    gMaterialColour[0] = piece->mColour[0];
    gMaterialColour[1] = piece->mColour[1];
    gMaterialColour[2] = piece->mColour[2];
    gMaterialColour[3] = piece->mColour[3];
    return true;
}

// the end of the draw
void cSceneryCluster::resetDrawState() {
    restoreDrawState();
}

// a model's frustum test in the view being drawn: a model shown per view and hidden in this one is not seen
static inline int seenInView(cAnimatedModel* model, sLockedCache* cache) {
    u32 flags = model->mFlags;
    int view = cache->getView();
    if ((flags & MODEL_PER_VIEW) && (flags & (MODEL_VIEW_FIRST >> view))) {
        int seen = flags >> (view * 2);
        seen &= 3;
        if (!seen) {
            return seen;
        }
        return frustumClassifySphere(cache->getFrustum(), (const sVector4*)model->mWorldEntry);
    }
    return frustumClassifySphere(cache->getFrustum(), (const sVector4*)model->mWorldEntry);
}

// (slot 65): the draw. A merged model in view takes the cluster's light colour; the pieces' own models (a
// cluster that fades near the camera) are drawn one by one, else the merged model's joints through drawPieceJoint
void cSceneryCluster::draw() {
    if (mBase && mPlacedCount && mpModel && mpModel->mpResource) {
        int seen = seenInView(mpModel, (sLockedCache*)OS_CACHE_BASE);
        if (!seen) {
            return;
        }
        mpModel->mVisibleFlags |= 0x10;
        mpModel->mVisibleCode = seen;
        gMaterialColour[0] = mLightColour[0];
        gMaterialColour[1] = mLightColour[1];
        gMaterialColour[2] = mLightColour[2];
        gMaterialColour[3] = mLightColour[3];
        if (mFlags & 0x1000) {
            return;
        }
        if (mFlags & 0x20000) {
            mpModel->placeJoints();
            mFlags &= ~0x20000;
        }
        if (mBase->fadesNearCamera()) {
            u16 count = mPieceCount;
            int view = gCurrentView->mId;
            sSceneryPiece* pieces = mpPieces;
            for (u32 i = 0; i < count; i++) {
                sSceneryPiece* piece = &pieces[i];
                cAnimatedModel* model = piece->mpModel;
                if (model) {
                    u32 flags = model->mFlags;
                    bool shown;
                    if ((flags & MODEL_PER_VIEW) && (flags & (MODEL_VIEW_FIRST >> view)) && !((flags >> (view * 2)) & 3)) {
                        shown = false;
                    } else {
                        shown = true;
                    }
                    if (shown && drawPiece(piece, &reinterpret_cast<sContactNode*>(model->mpNode)->mTransform.mRow[3],
                                           reinterpret_cast<const sVector4*>(model->mWorldEntry))) {
                        modelDrawJoints(model, 0, 0);
                    }
                }
            }
        } else {
            modelDrawJoints(mpModel, drawPieceJoint, this);
        }
        resetDrawState();
        mFadeAlpha[1] = 0xFF;
    }
}

// (slot 109)
u16 cSceneryCluster::getMaxHealth() {
    sSceneryClusterBase* base = mBase;
    if (base == 0) {
        return 0;
    }
    return base->MaxHealth;
}

// (slot 108)
s8 cSceneryCluster::getSurfaceType() {
    return mBase->mSurfaceType;
}

sSceneryClusterBase::~sSceneryClusterBase() {
}

// ---- static initialiser: the two enum types, then each class's name, type list, descriptor, "Default" group
// and properties ----

#define CLUSTER_FLAG(flag) cFlagValue(#flag, flag)
#define ALPHA_FADE(value) cEnumValue(#value, value)

static cFlagsDescriptor sSceneryClusterFlags("eSceneryClusterFlags",
    CLUSTER_FLAG(SCNCLUSTER_FLAG_EXPENSIVELIGHTING) | CLUSTER_FLAG(SCNCLUSTER_FLAG_RANDOMANGLES)
    | CLUSTER_FLAG(SCNCLUSTER_FLAG_90DEGREEANGLES) | CLUSTER_FLAG(SCNCLUSTER_FLAG_RANDOMSIZE)
    | CLUSTER_FLAG(SCNCLUSTER_FLAG_STRAIGHTLINE) | CLUSTER_FLAG(SCNCLUSTER_FLAG_RECTANGLE)
    | CLUSTER_FLAG(SCNCLUSTER_FLAG_ALIGNTOTERRAINNORMAL));

static cEnumDescriptor sSceneryClusterAlphaFade("eSceneryClusterAlphaFade",
    ALPHA_FADE(SCNCLUSTER_ALPHA_FADE_AUTO) | ALPHA_FADE(SCNCLUSTER_ALPHA_FADE_ON) | ALPHA_FADE(SCNCLUSTER_ALPHA_FADE_OFF));

REFLECT_STATICS(cSceneryCluster, cWorldObject, cSceneryCluster::create, cTypeLink("sSceneryClusterBase"))

REFLECT_REGISTRAR(cSceneryClusterRegistrar, sSceneryClusterRegistrar)

inline cSceneryClusterRegistrar::cSceneryClusterRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cSceneryCluster, "sSceneryClusterBase", mBase, 1, 4);
    REFLECT_PROPERTY(cSUInt16PropertyDef, cSceneryCluster, "sUInt16", Seed, 1, 2);
}

REFLECT_STATICS(sSceneryClusterBase, cBase, sSceneryClusterBase::create, cTypeLink(0))

// The resource members' definitions
inline cNodeHierarchyResource::cNodeHierarchyResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cTextureResource::cTextureResource(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                                          int offset, int count, int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

REFLECT_REGISTRAR(sSceneryClusterBaseRegistrar, sSceneryClusterBaseRegistrar)

inline sSceneryClusterBaseRegistrar::sSceneryClusterBaseRegistrar() {
    static cPropertyGroup sModels(cFxString("models"), cFxStringBuf("Models"), &sSceneryClusterBase::sClass);
    REFLECT_PROPERTY(cNodeHierarchyResource, sSceneryClusterBase, "cNodeHierarchy", Element, 8, 4);
    REFLECT_PROPERTY(cNodeHierarchyResource, sSceneryClusterBase, "cNodeHierarchy", DeadElement, 8, 4);
    static cPropertyGroupEnd sModelsEnd;
    static cPropertyGroup sClusterData(cFxString("cluster_data"), cFxStringBuf("physical cluster data"), &sSceneryClusterBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, sSceneryClusterBase, "sFloat", MaxSize, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sSceneryClusterBase, "sFloat", MaxLength, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sSceneryClusterBase, "sFloat", MinSep, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sSceneryClusterBase, "sFloat", MaxSep, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sSceneryClusterBase, "sFloat", MinScnComponentSize, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sSceneryClusterBase, "sFloat", MaxScnComponentSize, 1, 4);
    static cPropertyGroupEnd sClusterDataEnd;
    REFLECT_PROPERTY(cSUInt32PropertyDef, sSceneryClusterBase, "sUInt32", CollideType, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, sSceneryClusterBase, "sUInt32", ObjFlags, 1, 4);
    REFLECT_PROPERTY(cSUInt16PropertyDef, sSceneryClusterBase, "sUInt16", MaxHealth, 1, 2);
    static cPropertyGroup sNumArray(cFxString("num_array"), cFxStringBuf("Element array"), &sSceneryClusterBase::sClass);
    REFLECT_PROPERTY(cSUInt8PropertyDef, sSceneryClusterBase, "sUInt8", NumOfElement, 8, 1);
    static cPropertyGroupEnd sNumArrayEnd;
    REFLECT_PROPERTY(cSUInt8PropertyDef, sSceneryClusterBase, "sUInt8", MaxUsedTypes, 1, 1);
    REFLECT_PROPERTY(cSFloatPropertyDef, sSceneryClusterBase, "sFloat", ScnComponentAngle, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sSceneryClusterBase, "eSurfaceType", mSurfaceType, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sSceneryClusterBase, "sFloat", mfGroundLightFactor, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sSceneryClusterBase, "sFloat", mfGroundLightColourSaturation, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sSceneryClusterBase, "sFloat", mfAlphaFadeDistBias, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sSceneryClusterBase, "sFloat", mfAlphaFadeDistMax, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sSceneryClusterBase, "eSceneryClusterAlphaFade", meAlphaFadeCameraType, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sSceneryClusterBase, "eSceneryClusterAlphaFade", meAlphaFadeDistanceType, 1, 4);
    REFLECT_PROPERTY(cSUInt8PropertyDef, sSceneryClusterBase, "sUInt8", mbHonourSpacingOverNumber, 1, 1);
    REFLECT_PROPERTY(cSUInt32PropertyDef, sSceneryClusterBase, "sUInt32", mbUseMatrix, 1, 4);
    static cPropertyGroup sShadow(cFxString("Shadow"), cFxStringBuf("Shadow Information"), &sSceneryClusterBase::sClass);
    REFLECT_PROPERTY(cTextureResource, sSceneryClusterBase, "cTexture", mShadowTexture, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sSceneryClusterBase, "sFloat", mShadowScaleFactor, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sSceneryClusterBase, "eBoolean", mShadowPerNode, 1, 4);
    static cPropertyGroupEnd sShadowEnd;
}

// the camera fade's eye and look point
sVector4 gCameraFadeEye;
sVector4 gCameraFadeLookPoint;

#pragma sym on
#include "game/cSceneryClusterInl.h"

// ---- this-adjusting thunks of the inner base tables (see cSceneryCluster.h) ----

extern "C" {
}

// the full object of one of its secondary bases (what the compiler's thunks compute)
template <class T>
static inline T* outer(void* base, int offset) {
    return (T*)((char*)base - offset);
}
