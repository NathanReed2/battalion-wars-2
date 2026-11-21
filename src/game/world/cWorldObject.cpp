// cWorldObject: the reflection functions, the virtuals the class adds (distances, ground, collision tests), its
// constructor and destructor, and the static initialiser of its reflection data.
#include "game/cCheckpointVisitor.h"
#include "game/cWorldObject.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cAnimatedModel.h"
#include "game/cGroundProbe.h"
#include "game/cMatrix4x4.h"
#include "game/cObjectId.h"
#include "game/cPoolVisitor.h"
#include "game/cReflectionManager.h"
#include "game/cInstallationPoolEntry.h"
#include "game/cWorldObjectPoolEntry.h"
#include "game/cDestroyableObjectPoolEntry.h"
#include "game/cMatrix4x4PropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#pragma sym on
#include "game/cFlagValue.h"
#include "game/cFlagsDescriptor.h"
#pragma sym off
#include "game/cWorld.h"
#include "game/cGrowPoolLists.h"
#include "game/collision_tests.h"
#include "game/fastSqrt.h"
#include "game/findObject.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/net/cObjectPoolList.h"
#include "game/net/sProbe.h"
#include "game/net/sTreeNode.h"
#include "game/net/sRenderSettings.h"
#include "game/sAreaCylinder.h"
#include "game/sProbeQuery.h"
#include "game/sSegmentQuery.h"
#include "game/cTileGrid.h"
#include "game/sVector2.h"
#include "game/sVector3.h"
#include "game/sVectorXZ.h"
#include "game/tree_walks.h"
#include "game/cViewer.h"
#include "game/net/placement_new.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/vector_matrix_calls.h"     // matrixTransformDirection
#include "game/ground_height_calls.h"
#include "game/cJoint.h"
#include "game/cCompoundFileLoader.h"
#include "game/sWorldEntry.h"
#include "game/sSegment.h"
#include "game/sSphere.h"
#include "game/scalar_ops.h"

// ---- other units' functions and data (types from the callers' and the callees' code) ----

extern "C" {
void polynodeSetDisplayListCommand(void* node);                                           // the lines flag (cNodeHierarchy) comes in from our caller
void gxSetAmbientColour(const sU8Color* colour);

void* animatedModelConstruct(void* memory, cNodeHierarchy* resource, cWorldObject* owner, int flag);

int worldIntersectSegment(cWorld* world, const sSegment* segment, cProbeHit* hit);

void modelDrawJoints(cAnimatedModel* model, bool (*filter)(sTreeNode*, void*), void* data);
int segmentFindSphereHit(const sSphere* sphere, const sSegment* segment, f32* t, sVector4* hit);

void vec4CopyByFloats(sVector4* out, const sVector4* in);
bool boundsIntersectSphereThroughMatrix(const void* bounds, const sVector4* point, const sMatrix* matrix, sVector4* localPoint);   // the point is inside the bounds placed by the matrix
}

extern u8 gMaterialColour[4];                                              // the colour the draw uses
extern u8 kColourByteGrey[4];                                              // the colour of an object without one
extern sVector4 gLuminanceWeightsByte;                                           // luminance weights for byte channels
extern cTileGrid* gTileGrid;
extern cViewer* gCurrentView;                                      // the current view (its mId is the view's number)
#include "game/cWorldQuadtree.h"
#include "game/cCutsceneSkip.h"
#include "game/cModelInstance.h"
#include "game/eObjtag.h"
extern cInstallationPoolList gInstallationPoolList;                                       // the grow pool list of cPoolListRegistry's elements

REFLECT_SUPER_RESOLVE(cWorldObject)
REFLECT_REGISTER_PROPERTY(cWorldObject)
REFLECT_SUPER_PROPERTIES(cWorldObject)

REFLECT_SAVE(cWorldObject)

REFLECT_ISKINDOF(cWorldObject, cObject)

REFLECT_RESOLVE(cWorldObject, cObject)

REFLECT_GET_CLASS(cWorldObject)

REFLECT_PROPERTIES(cWorldObject, cObject)

// ---- the checkpoint visitors: each object answers slot 100 (save) or slot 101 (restore); the answers are and-ed ----

void cCheckpointSaveVisitor::visit(void* part) {
    int ok = static_cast<cWorldObject*>(part)->saveCheckpoint(mCheckpoint);
    mResult = ok & mResult;
}

void cCheckpointRestoreVisitor::visit(void* part) {
    int ok = static_cast<cWorldObject*>(part)->restoreCheckpoint(mCheckpoint);
    mResult = ok & mResult;
}

// ---- what the world queries hand the callbacks ----

// The query block of slot 90: the nearest object the segment crosses so far.
struct sObstructionQuery {
    sObstructionQuery()
        : mpHit(0), mpIgnoreA(0), mpIgnoreB(0), mpIgnoreC(0), mBestDistance(1000000.0f), mpSegment(0), mpContact(0),
          mHitPoint(gOrigin), mFlag(0) {}

  cWorldObject* mpHit;
  cWorldObject* mpIgnoreA;
  cWorldObject* mpIgnoreB;
  u32 mpIgnoreC;
  f32 mBestDistance;
  const sSegment* mpSegment;
  void* mpContact;
  u32 mHitEntry;
  sVector4 mHitPoint;
  bool mFlag;
};

// the callback of slot 90's query
extern "C" int worldQueryKeepNearestHitPoint(sWorldEntry* entry, sObstructionQuery* query, f32 distance) {
    cWorldObject* owner = entry->mpOwner;
    if (owner && owner->getHitTestInterface() && owner != query->mpIgnoreA && owner != query->mpIgnoreB) {
        f32 near = psSqrtNewton(distance);
        f32 best = psSqrtNewton(query->mBestDistance);
        if (near - entry->mRadius < best || !query->mpHit) {
            sVector4 hit;
            if (owner->getHitTestInterface()->hitsSegment(query->mpSegment, entry, query->mFlag, &hit)) {
                sVector4 d = psSub3(query->mpSegment->mStart, hit);
                f32 squared = psLengthSq3(&d);
                if (squared < query->mBestDistance) {
                    query->mpHit = owner;
                    query->mBestDistance = squared;
                    psCopyVec4(&query->mHitPoint, &hit);
                }
            }
            sVector4 length = psSub3(query->mpSegment->mStart, query->mpSegment->mEnd);
            if (psLengthSq3(&length) < 0.01f) {
                return 0;
            }
        }
    }
    return 1;
}

// the same for the query that only wants the nearest object (no ignored object but the three it holds)
extern "C" int worldQueryKeepNearestByEntryDistance(sWorldEntry* entry, sObstructionQuery* query, f32 distance) {
    cWorldObject* owner = entry->mpOwner;
    if (owner != query->mpIgnoreA && owner != query->mpIgnoreB && owner != query->mpHit &&
        !(entry->mShapeFlags & 0x20004000) && owner->getHitTestInterface() && distance < query->mBestDistance) {
        if (owner->getHitTestInterface()->hitsSegment(query->mpSegment, entry, query->mFlag, 0)) {
            query->mpHit = owner;
            query->mBestDistance = distance;
            return 0;
        }
    }
    return 1;
}

// ---- construction ----

cWorldObject::cWorldObject() {
    mRight.x = gIdentityMatrix.m[0][0];
    mRight.y = gIdentityMatrix.m[0][1];
    mRight.z = gIdentityMatrix.m[0][2];
    mRight.w = gIdentityMatrix.m[0][3];
    mUp.x = gIdentityMatrix.m[1][0];
    mUp.y = gIdentityMatrix.m[1][1];
    mUp.z = gIdentityMatrix.m[1][2];
    mUp.w = gIdentityMatrix.m[1][3];
    mForward.x = gIdentityMatrix.m[2][0];
    mForward.y = gIdentityMatrix.m[2][1];
    mForward.z = gIdentityMatrix.m[2][2];
    mForward.w = gIdentityMatrix.m[2][3];
    mPosition.x = gIdentityMatrix.m[3][0];
    mPosition.y = gIdentityMatrix.m[3][1];
    mPosition.z = gIdentityMatrix.m[3][2];
    mPosition.w = gIdentityMatrix.m[3][3];
    mLightColour[0] = sLightColour.r;
    mLightColour[1] = sLightColour.g;
    mLightColour[2] = sLightColour.b;
    mLightColour[3] = sLightColour.a;
    mCheckpointId = -1;
    mbTileGridStale = 0;
    miWorldObjFlags = 0;
    mpModel = 0;
    mpPoolItem = 0;
    objectSetDefaultLightColour(this);
}

cWorldObject::~cWorldObject() {
    if (mpModel) {
        delete mpModel;
        mpModel = 0;
    }
    if (mpPoolItem) {
        delete mpPoolItem;
    }
}

int cWorldObject::getId() {
    return mId;
}

void cWorldObject::clearChangedFlags() {
    mFlags &= ~0x280;
}

bool cWorldObject::hasChanged() {
    return (mFlags & 0x80) != 0;
}

// slot 99
void cWorldObject::vanish() {
    worldRemoveEntry(gWorld, mpModel->mWorldEntry);
    mFlags |= 0x81080;
}

// the current view sees the model unless its per-view mask excludes it
static inline bool isSeenInView(u32 flags, int view) {
    if ((flags & MODEL_PER_VIEW) && (flags & (MODEL_VIEW_FIRST >> view)) && !((flags >> (view * 2)) & 3)) {
        return false;
    }
    return true;
}

// slot 65 draws the model (unless the current view does not see it)
void cWorldObject::draw() {
    cAnimatedModel* model = mpModel;
    if (!model) {
        return;
    }
    if (!isSeenInView(model->mFlags, gCurrentView->mId)) {
        return;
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
        modelDrawJoints(model, isPlayerOwned, 0);
    }
}

void cWorldObject::setPolynodeDisplayListCommand(int) {
    cAnimatedModel* model = mpModel;
    if (!model) {
        return;
    }
    cModelNode* node = model->mpNode;
    if (!node) {
        return;
    }
    if (!node->mpPolynode) {
        return;
    }
    polynodeSetDisplayListCommand(node->mpPolynode);
}

// slot 96: the area's cylinder reaches the model's box; the squared distance of its
// centre to the box (on the ground plane) goes to the out value.
bool cWorldObject::reachesCylinder(const sAreaCylinder* cylinder, const void*, f32* distanceSquared) {
    bool reaches = false;
    if (getMaterial() && !getMaterial()->isDestroyed()) {
        sContactNode* root = (sContactNode*)getRenderable()->getModel()->mpNode;
        sContactNode* found = jointFindByKind(static_cast<cJoint*>(root), 1, 0);
        u8 flag = 0;
        jointTreeFindByKind(static_cast<cJoint*>(root), 1, 2, &flag);
        const sBounds* box;
        const sMatrix* matrix;
        if (found && found->mpInfo && flag == 1) {
            box = &found->mpInfo->mBox;
            matrix = &found->mTransform;
        } else {
            box = (const sBounds*)&getRenderable()->getModel()->mpResource->mMin;
            matrix = (const sMatrix*)&mRight;
        }
        f32 y = matrix->mRow[3].y;
        if (!(box->mMax.y + y < cylinder->mBottom) && !(box->mMin.y + y > cylinder->mHeight)) {
            // the centre from the box's origin, turned into the box's frame in place
            f32 local[2];
            local[0] = cylinder->mCentre.x - matrix->mRow[3].x;
            local[1] = cylinder->mCentre.z - matrix->mRow[3].z;
            f32 x = local[0] * matrix->mRow[2].z - local[1] * matrix->mRow[2].x;
            f32 z = local[0] * matrix->mRow[2].x + local[1] * matrix->mRow[2].z;
            local[0] = x;
            local[1] = z;
            f32 distance = 0.0f;
            if (local[0] < box->mMin.x) {
                f32 d = local[0] - box->mMin.x;
                distance += d * d;
            } else if (local[0] > box->mMax.x) {
                f32 d = local[0] - box->mMax.x;
                distance += d * d;
            }
            if (local[1] < box->mMin.z) {
                f32 d = local[1] - box->mMin.z;
                distance += d * d;
            } else if (local[1] > box->mMax.z) {
                f32 d = local[1] - box->mMax.z;
                distance += d * d;
            }
            if (distance <= cylinder->mRadius) {
                reaches = true;
            }
            *distanceSquared = distance;
        }
    }
    return reaches;
}

// What the callbacks of slots 97 and 98 fill in: the nearest node the walk found and where.
struct sSphereQuery {
    sSphereQuery(const sSphere* sphere) {
        mpParent = 0;
        mpNode = 0;
        mHitCount = 0;
        mpSphere = sphere;
    }

  u32 mHitCount;
  const sSphere* mpSphere;
  sContactNode* mpNode;
  sContactNode* mpParent;
  sVector4 mPoint;
};

struct sModelSegmentQuery : sSegmentQuery {
    sModelSegmentQuery(const sSegment* segment, bool flag) {
        mpSegment = segment;
        mpParent = 0;
        mpNode = 0;
        mHitCount = 0;
        mFlag = flag;
    }

  u8 mFlag;
};

extern "C" void contactNodeKeepFirstSphereHit(sContactNode* node, sContactNode* parent, sSphereQuery* query);
extern "C" void contactNodeKeepNearestSegmentHit(sContactNode* node, sContactNode* parent, sModelSegmentQuery* query);

// slot 97: the sphere touches the model
bool cWorldObject::touchesSphere(const sSphere* sphere, const sVector4*) {
    cAnimatedModel* model = mpModel;
    if (model && model->mpNode) {
        u16 kind;
        sContactNode* node = collisionShapeGetTree((sCollisionShape*)model, &kind);
        if (node) {
            sSphereQuery query(sphere);
            treeWalk((sTreeNode*)node, (void (*)(sTreeNode*, sTreeNode*, void*))contactNodeKeepFirstSphereHit, 0, &query);
            if (query.mpNode) {
                return true;
            }
        } else {
            sVector4 local;
            if (boundsIntersectSphereThroughMatrix(&mpModel->mpResource->mMin, sphere, (const sMatrix*)&mRight, &local)) {
                return true;
            }
        }
    }
    return false;
}

// slot 98: the segment hits the model; where, to the out vector
bool cWorldObject::hitsSegment(const sSegment* segment, const void*, bool flag, sVector4* hitPoint) {
    cAnimatedModel* model = mpModel;
    if (model && model->mpNode && !(mFlags & 0x1000)) {
        sVector4 local;
        if (boundsIntersectSegment((const sBounds*)&model->mpResource->mMin, segment, (const sMatrix*)model, &local)) {
            sModelSegmentQuery query(segment, flag);
            u16 kind;
            sContactNode* node = collisionShapeGetTree((sCollisionShape*)mpModel, &kind);
            if (!node) {
                node = (sContactNode*)mpModel->mpNode;
            }
            treeWalk((sTreeNode*)node, (void (*)(sTreeNode*, sTreeNode*, void*))contactNodeKeepNearestSegmentHit, 0, &query);
            if (query.mpNode) {
                if (hitPoint) {
                    psCopyVec4(hitPoint, &query.mPoint);
                }
                return true;
            }
        }
    }
    return false;
}

static inline f32 distanceFromStart(const sSegment* segment, const sVector4& point) {
    sVector4 toPoint = vec3Sub(segment->mStart, point);
    return vec3SquaredLength(&toPoint);
}

// the squared distances of the kept crossing and of hit from the segment's start
static inline void distancesFromStart(const sModelSegmentQuery* query, const sVector4& hit, f32& old, f32& fresh) {
    old = distanceFromStart(query->mpSegment, query->mPoint);
    fresh = distanceFromStart(query->mpSegment, hit);
}

// Keeps the crossing nearest to the segment's start in the query
static inline void keepNearest(sModelSegmentQuery* query, sContactNode* node, sContactNode* parent, const sVector4* hit) {
    if (query->mpNode) {
        f32 old;
        f32 fresh;
        distancesFromStart(query, *hit, old, fresh);
        if (fresh < old) {
            query->mpNode = (sContactNode*)node;
            query->mpParent = parent;
            vec4Copy(&query->mPoint, hit);
        }
    } else {
        query->mpNode = (sContactNode*)node;
        query->mpParent = parent;
        vec4Copy(&query->mPoint, hit);
    }
}

// the callback of slot 98's walk (sphere, capsule or box nodes)
extern "C" void contactNodeKeepNearestSegmentHit(sContactNode* node, sContactNode* parent, sModelSegmentQuery* query) {
    if (node->mpInfo && objtagCollideFlag(node->mpInfo->mKind)) {
        if (!(node->mpInfo->mQueryFlags & 1) || !query->mFlag) {
            sVector4 hit;
            vec4CopyByFloats(&hit, &gOrigin);
            if (node->mpInfo->mKind == 0x96) {
                sSphere sphere;
                sphereConstruct(&sphere);
                sphere.x = node->mTransform.mRow[3].x;
                sphere.y = node->mTransform.mRow[3].y;
                sphere.z = node->mTransform.mRow[3].z;
                sphere.w = node->mpInfo->mBox.mMax.x;
                f32 t;
                if (segmentFindSphereHit(&sphere, query->mpSegment, &t, &hit)) {
                    keepNearest(query, node, parent, &hit);
                }
            } else if (node->mpInfo->mKind == 0x97) {
                sCapsule capsule;
                capsuleConstruct(&capsule);
                collisionBoxCapsule(&node->mpInfo->mBox, &capsule);
                sVector4 point;
                __ct__8sVector4Fv(&point);
                if (capsuleIntersectSegmentThroughMatrix(&capsule, query->mpSegment, &node->mTransform, &point)) {
                    keepNearest(query, node, parent, &point);
                }
            } else {
                if (boundsIntersectSegment(&node->mpInfo->mBox, query->mpSegment, &node->mTransform, &hit)) {
                    matrixTransformDirection(&hit, &node->mTransform, &hit);
                    vec3AddInPlace(&hit, &node->mTransform.mRow[3]);
                    keepNearest(query, node, parent, &hit);
                }
            }
        }
    }
}

// the sphere at centre (radius) and the query's sphere overlap
static inline bool spheresTouch(const sVector4& centre, const sSphere* sphere, f32 radius) {
    f32 reach = radius + sphere->w;
    f32 reachSq = reach * reach;
    return psDistSq3(&centre, sphere) < reachSq;
}

// the callback of slot 97's walk
extern "C" void contactNodeKeepFirstSphereHit(sContactNode* node, sContactNode* parent, sSphereQuery* query) {
    const sSphere* sphere;
    if (node->mpInfo && objtagCollideFlag(node->mpInfo->mKind)) {
        sContactInfo* info = node->mpInfo;
        sVector4 point;
        if (info->mKind == 0x96) {
            sphere = query->mpSphere;
            sVector4 centre;
            centre.x = node->mTransform.mRow[3].x;
            centre.y = node->mTransform.mRow[3].y;
            centre.z = node->mTransform.mRow[3].z;
            centre.w = info->mBox.mMax.x;
            f32 radius = centre.w;
            if (spheresTouch(centre, sphere, radius) && !query->mpNode) {
                assignVec4(&point, psSub3(*(const sVector4*)sphere, centre));
                psScaleVec4InPlace(&point, radius / (query->mpSphere->w + radius));
                psAddVec3(&point, &point, &centre);
                query->mpNode = node;
                query->mpParent = parent;
                psCopyVec4(&query->mPoint, &point);
            }
        } else if (info->mKind == 0x97) {
            sCapsule capsule;
            collisionBoxPlacedCapsule(&info->mBox, &node->mTransform, &capsule);
            if (capsuleIntersectSphere(&capsule, query->mpSphere, &point) && !query->mpNode) {
                query->mpNode = node;
                query->mpParent = parent;
                psCopyVec4(&query->mPoint, &point);
            }
        } else {
            if (boundsIntersectSphereThroughMatrix(&info->mBox, query->mpSphere, &node->mTransform, &point) && !query->mpNode) {
                psXformDirInPlace(&point, &point, &node->mTransform);
                psAddVec3(&point, &point, &node->mTransform.mRow[3]);
                query->mpNode = node;
                query->mpParent = parent;
                psCopyVec4(&query->mPoint, &point);
            }
        }
    }
}

// ---- distances: the length (slots 73-80) and its square (81-86) to an object, a point or the ground plane ----

static inline f32 lengthSquaredXZ(const sVectorXZ& v) {
    return v.x * v.x + v.z * v.z;
}

f32 cWorldObject::getModelRadius() {
    return getRenderable()->getModel()->mBoundingRadius;
}

f32 cWorldObject::getDistanceToId(const cObjectId* id) const {
    cWorldObject* other = static_cast<cWorldObject*>(findObject(*id));
    if (other) {
        sVector4 d = psSub3(*(const sVector4*)other->getBody()->mTransform[3], mPosition);
        return vecLength(&d);
    }
    return -1.0f;
}

f32 cWorldObject::getDistanceToObject(cWorldObject* other) const {
    sVector4 d = psSub3(*(const sVector4*)other->getTransformBody()->mTransform[3], mPosition);
    return vecLength(&d);
}

f32 cWorldObject::getDistanceToPoint(const sVector4* point) const {
    sVector4 d = psSub3(*point, mPosition);
    return vecLength(&d);
}

f32 cWorldObject::getDistanceToPoint3(const sVector3* point) const {
    sVector4 v;
    v.x = point->x;
    v.y = point->y;
    v.z = point->z;
    sVector4 t = psSub3(v, mPosition);
    psCopyVec4(&v, &t);
    return vecLength(&v);
}

f32 cWorldObject::getDistanceXZToPoint(const sVector4* point) const {
    sVectorXZ d;
    d.x = point->x - mPosition.x;
    d.z = point->z - mPosition.z;
    return psSqrtNewton(lengthSquaredXZ(d));
}

f32 cWorldObject::getDistanceXZToPoint2D(const sVector2* point) const {
    sVectorXZ d;
    d.x = point->x - mPosition.x;
    d.z = point->y - mPosition.z;
    return psSqrtNewton(lengthSquaredXZ(d));
}

f32 cWorldObject::getDistanceSqToId(const cObjectId* id) const {
    cWorldObject* other = static_cast<cWorldObject*>(findObject(*id));
    if ((s32)id->mValue == (s32)gNoObject[0]) {
        return -1.0f;
    }
    sVector4 d = psSub3(*(const sVector4*)other->getBody()->mTransform[3], mPosition);
    return psLengthSq3(&d);
}

f32 cWorldObject::getDistanceSqToObject(cWorldObject* other) const {
    sVector4 d = psSub3(*(const sVector4*)other->getTransformBody()->mTransform[3], mPosition);
    return psLengthSq3(&d);
}

f32 cWorldObject::getDistanceSqToPoint(const sVector4* point) const {
    sVector4 d = psSub3(*point, mPosition);
    return psLengthSq3(&d);
}

f32 cWorldObject::getDistanceSqToPoint3(const sVector3* point) const {
    sVector4 v;
    v.x = point->x;
    v.y = point->y;
    v.z = point->z;
    sVector4 t = psSub3(v, mPosition);
    psCopyVec4(&v, &t);
    return psLengthSq3(&v);
}

f32 cWorldObject::getDistanceSqXZToPoint(const sVector4* point) const {
    sVectorXZ d;
    d.x = point->x - mPosition.x;
    d.z = point->z - mPosition.z;
    return lengthSquaredXZ(d);
}

f32 cWorldObject::getDistanceSqXZToPoint2D(const sVector2* point) const {
    sVectorXZ d;
    d.x = point->x - mPosition.x;
    d.z = point->y - mPosition.z;
    return lengthSquaredXZ(d);
}

// the terrain probe found ground (a height above the -1 of none)
static inline bool hasGround(const cProbeHit* hit) {
    return hit->mPosition.y > -1.0f;
}

// slot 87: stands the object on the ground under it: the probe gets the ground point and normal, and the
// object's up and heading follow the normal; false without ground
int cWorldObject::alignToGround(cGroundProbe* probe) {
    f32 xz[2];
    xz[0] = mPosition.x;
    xz[1] = mPosition.z;
    worldProbeTerrainAt(gWorld, xz, &probe->mHit);
    if (hasGround(&probe->mHit)) {
        psCopyVec4(&probe->mStart, &probe->mHit.mPosition);
        psCopyVec4(&probe->mAim, &probe->mHit.mNormal);
    } else {
        probe->mStart.x = xz[0];
        probe->mStart.y = -1.0f;
        probe->mStart.z = xz[1];
        psCopyVec4(&probe->mAim, &gAxisY);
    }
    if (probe->mStart.y >= 0.0f) {
        psCopyVec4(&mUp, &probe->mAim);
        mRight.x = mUp.y * mForward.z - mUp.z * mForward.y;
        mRight.y = mUp.z * mForward.x - mUp.x * mForward.z;
        mUp.w = 0.0f;
        mRight.z = mUp.x * mForward.y - mUp.y * mForward.x;
        mRight.w = 0.0f;
        f32 length = psSqrtNewton(psLengthSq3(&mRight));
        if (length > 0.000001f) {
            f32 scale = 1.0f / length;
            mRight.x *= scale;
            mRight.y *= scale;
            mRight.z *= scale;
        } else {
            mRight.z = 0.0f;
            mRight.y = 0.0f;
            mRight.x = 0.0f;
        }
        mForward.x = mRight.y * mUp.z - mRight.z * mUp.y;
        mForward.y = mRight.z * mUp.x - mRight.x * mUp.z;
        mForward.z = mRight.x * mUp.y - mRight.y * mUp.x;
        mForward.w = mRight.w;
    } else {
        return 0;
    }
    return 1;
}

// slot 88
void cWorldObject::updateLighting() {
}

// slot 89
void cWorldObject::applyExplosionLight() {
}

// The query block that slot 90 hands the world: the nearest object in the way and the segment.
// slot 90: nothing of the world stands between the object (its head, twice the model's radius up) and the point
int cWorldObject::isLineClearTo(sVector4* target, u32 mask) {
    sObstructionQuery query;
    cProbeHit hit;
    u8 scratch[0x40];
    sSegment segment;
    psCopyVec4(&segment.mStart, &mPosition);
    if (getRenderable()->getModel()) {
        cAnimatedModel* model = getRenderable()->getModel();
        segment.mStart.y += 2.0f * model->mBoundingRadius;
    }
    psCopyVec4(&segment.mEnd, target);
    hit.mMask = 0;
    if (worldIntersectSegment(gWorld, &segment, &hit)) {
        return 0;
    }
    query.mpHit = 0;
    query.mpIgnoreA = this;
    query.mpIgnoreB = this;
    query.mpIgnoreC = 0;
    query.mBestDistance = 3.402823466e+38f;
    query.mpSegment = &segment;
    query.mpContact = scratch;
    query.mFlag = 0;
    worldQueryTreesSegment(gWorld, &segment.mStart, mask, (int (*)(void*, void*))worldQueryKeepNearestHitPoint, &query, 3);
    return query.mpHit == 0;
}

// slot 93: the model's bounding sphere
int cWorldObject::getModelCentre(sVector4* out) {
    cRenderableInterface* base = getRenderable();
    if (base) {
        cAnimatedModel* model = base->getModel();
        if (model) {
            psCopyVec4(out, model->mWorldEntry);
            return 1;
        }
    }
    return 0;
}

u8 cWorldObject::getLodLevel() {
    cAnimatedModel* model = getRenderable()->getModel();
    if (model) {
        u32 flags = model->mFlags;
        u32 a = (flags & 0xC) ? model->mDetailLevelView0 : 100;
        u32 b = (flags & 0x30) ? model->mDetailLevelView1 : 100;
        if (b < a) {
            return b;
        }
        return a;
    }
    return 100;
}

f32 cWorldObject::traceGround(cGroundProbe* probe) {
    psCopyVec4(&probe->mStart, &mPosition);
    return probe->trace(this);
}

extern "C" f32 objectProbeGroundHeight(cWorldObject* object) {
    cGroundProbe probe;
    probe.mHit.mMask = 1;
    psCopyVec4Pairs(probe.mStart, &object->mPosition);
    return probe.trace(object);
}

// -1 without ground
extern "C" f32 objectProbeTerrainHeight(cWorldObject* object, cProbeHit* hit) {
    f32 xz[2];
    xz[0] = object->mPosition.x;
    xz[1] = object->mPosition.z;
    worldProbeTerrainAt(gWorld, xz, hit);
    bool ground = hit->mPosition.y > -1.0f;
    return ground ? hit->mPosition.y : -1.0f;
}

f32 cWorldObject::getGroundHeight() {
    cProbeHit hit;
    f32 xz[2];
    xz[0] = mPosition.x;
    xz[1] = mPosition.z;
    hit.mMask = 1;
    worldProbeTerrainAt(gWorld, xz, &hit);
    bool ground = hit.mPosition.y > -1.0f;
    return ground ? hit.mPosition.y : -1.0f;
}

extern "C" f32 objectQueryGroundHeight(cWorldObject* object) {
    sWaterHit hit;
    psCopyVec4Pairs(hit.mPosition, &object->mPosition);
    return getGroundHeight(&hit);
}

// slot 92: takes the placement matrix
void cWorldObject::setPlacement(const sMatrix* placement) {
    psCopyMtx44(&mRight, placement);                         // mRight, mUp, mForward, mPosition: the four rows
}

// a point already relative to the frame's origin turned into the frame
static inline void toLocalFrame(sVector4* local, const sMatrix& m) {
    sMatrix inverse;
    invertRigid(inverse.mRow, m.mRow);
    psXformDirWAfterHigh(local, local, &inverse);
}

// slot 91 (sProbeBody::rayDistance): a ray down from the probe's point against the object's model; the
// height of the hit, -1 for none. A point outside the model's box (in the object's frame) is no hit.
f32 cWorldObject::getRayHitHeight(sProbeQuery* query) {
    if (getRenderable()->getModel()) {
        sVector4 local = psSub3(query->mpResult->mEnd, mPosition);
        toLocalFrame(&local, *reinterpret_cast<const sMatrix*>(&mRight));
        cNodeHierarchy* resource = getRenderable()->getModel()->mpResource;
        if (local.y > resource->mMin.y && local.x >= resource->mMin.x && local.x <= resource->mMax.x
            && local.z >= resource->mMin.z && local.z <= resource->mMax.z) {
            sContact contact;
            sSegment segment;
            psCopyVec4(&segment.mStart, &query->mpResult->mEnd);
            if (query->mpSkip && query->mpSkip->getCollisionModel() && query->mpSkip->getCollisionModel()->mpResource) {
                cNodeHierarchy* skipped = query->mpSkip->getCollisionModel()->mpResource;
                segment.mStart.y += skipped->mMax.y;
            } else {
                segment.mStart.y += 1.0f;
            }
            psCopyVec4(&segment.mEnd, &query->mpResult->mEnd);
            segment.mEnd.y -= 100.0f;
            gSegmentTolerance = 0.5f;
            if (collisionSegmentVsShape(&segment, (sCollisionShape*)getRenderable()->getModel(), &contact, query->mRadius)) {
                gSegmentTolerance = 0.0f;
                return gContactHitPoint.y;
            }
            gSegmentTolerance = 0.0f;
            return -1.0f;
        }
    }
    return -1.0f;
}

// replaces the model by one built from the resource (the animated one when the resource has animations),
// with the old model's draw flags
void cWorldObject::setModelFromResource(const cNodeHierarchy* resource) {
    cAnimatedModel* model;
    if (resource->mAnimationCount) {
        void* memory = animatedModelAllocate(0xE0);
        if (memory) {
            memory = animatedModelConstruct(memory, const_cast<cNodeHierarchy*>(resource), this, 0);   // its resource is not const (its callee takes cNodeHierarchy*)
        }
        model = (cAnimatedModel*)memory;
    } else {
        model = (cAnimatedModel*)new cModelInstance(const_cast<cNodeHierarchy*>(resource), this, 0);   // its resource is not const (the constructor takes cNodeHierarchy*)
    }
    if (model) {
        modelSetShapeFlags(model, getRenderable()->getModel()->mShapeFlags);
        delete getRenderable()->getModel();
        getRenderable()->setModel(model);
        cWorld* world = gWorld;
        worldPlaceModel(world, getRenderable()->getModel(), &mRight, 0);
        getRenderable()->getModel()->placeJoints();
    }
}

// slot 102
u8* cWorldObject::getGroundLightColour() {
    return kColourByteGrey;
}

extern "C" void objectSetDefaultLightColour(cWorldObject* object) {
    object->mLightColour[0] = cWorldObject::sLightColour.r;
    object->mLightColour[1] = cWorldObject::sLightColour.g;
    object->mLightColour[2] = cWorldObject::sLightColour.b;
    object->mLightColour[3] = cWorldObject::sLightColour.a;
}

extern "C" void colourMakeShadeAndTint(u8* out, const u8* colour, f32 strength, f32 blend) {
    f32 shade;
    sRenderSettings* params = gRenderParams;
    if (!params) {
        shade = 0.0f;
    } else {
        int mode = params->meGlobalLightingMode;
        f32 dark = params->mGouraudMapDiffuseScaleDark;
        f32 light = params->mGouraudMapDiffuseScaleBright;
        f32 scale;
        if (mode == 1) scale = 8.0f; else scale = 4.0f;
        f32 bias;
        if (mode == 1) bias = 0.125f; else bias = 0.25f;
        shade = psDotColourU8WeightsLate(colour, gLuminanceWeightsByte) - bias;
        shade *= scale;
        shade *= strength;
        if (shade >= 0.0f) {
            shade *= light;
        } else {
            shade *= dark;
        }
    }
    shade *= 127.5f;
    shade += 127.5f;
    u8 grey = (u8)clampByOd(shade, 0.0f, 255.0f);
    out[0] = grey;
    out[1] = grey;
    out[2] = grey;
    out[3] = 255;
    params = gRenderParams;
    if (blend <= 0.0f && params) {
        blend = params->mGouraudMapSaturationFactor;
    }
    if (blend > 0.0f) {
        u8 tint[4];
        tint[0] = colour[0];
        tint[1] = colour[1];
        tint[2] = colour[2];
        tint[3] = colour[3];
        if (params) {
            if (params->meGlobalLightingMode == 1) {
                psScaleColourRgb(tint, 4.0f);
            } else {
                psScaleColourRgb(tint, 2.0f);
            }
        } else {
            psScaleColourRgb(tint, 2.0f);
        }
        u8 mix[4];
        mix[0] = out[0];
        mix[1] = out[1];
        mix[2] = out[2];
        mix[3] = out[3];
        psModulateColourBHiPtr(mix, tint);
        psBlendColourRgba(out, mix, blend);
        out[3] = 255;
    }
}

extern "C" void objectSetLightColourFromColour(cWorldObject* object, f32 strength, f32 blend, const u8* colour);

extern "C" void objectSetLightColourFromProbeHit(cWorldObject* object, f32 strength, f32 blend, cProbeHit* hit) {
    objectSetLightColourFromColour(object, strength, blend, hit->mColour);
}

extern "C" void objectSetLightColourFromColour(cWorldObject* object, f32 strength, f32 blend, const u8* colour) {
    colourMakeShadeAndTint(object->mLightColour, colour, strength, blend);
}

extern "C" void renderApplySunAmbient() {
    if (gRenderParams) {
        gxSetAmbientColour(&gRenderParams->mSunAmbient);
    }
}

// the model's shape flag 0x01000000
int cWorldObject::isTankCrushable() {
    if (mpModel && (mpModel->mShapeFlags & 0x01000000)) {
        return 1;
    }
    return 0;
}

extern "C" void objectVisitTileGridIfFlagged(cWorldObject* object) {
    u8 flag = object->mbTileGridStale;
    cTileGrid* zones = gTileGrid;
    if (flag && zones->mPathReblocking) {
        object->mbTileGridStale = 0;
        if (object->blocksPathfinding()) {
            tileGridVisitObject(zones, object, 1);
        }
    }
}

inline cWorldObjectPoolEntry::cWorldObjectPoolEntry(cRenderableInterface* target) : mpTarget(target) {
}

extern "C" void worldObjectSetPoolItem(cWorldObject* object, int on) {
    if (on) {
        cObjectPoolList* list = &gWorldObjectPoolList;  // reached through a pointer: the call is virtual
        object->mpPoolItem = new (list->alloc(0xC)) cWorldObjectPoolEntry(object);
    } else if (object->mpPoolItem) {
        delete object->mpPoolItem;
        object->mpPoolItem = 0;
    }
}

// ---- the checkpoint: save and restore walk the object lists with a visitor ----

extern "C" int checkpointSave(s8 checkpoint) {
    cCheckpointSaveVisitor visitor(checkpoint);
    return checkpointVisitObjects(&visitor);
}

extern "C" void checkpointRestore(s8 checkpoint) {
    cCheckpointRestoreVisitor visitor(checkpoint);
    checkpointVisitObjects(&visitor);
}

// the object list: each listed object takes the visitor
template <class L> static inline bool listIsEmpty(const L& l) { return l.mpFirst == l.mpEnd; }

static inline void visitObjects(cPoolVisitor* visitor) {
    cListedObject* object = gUnitPoolList.mpFirst;
    cListedObject* end = gUnitPoolList.mpEnd;
    if (!listIsEmpty(gUnitPoolList)) {
        do {
            cListedObject* current = object;
            object = (cListedObject*)(linkOf(current)->mNext + 1);
            current->accept(visitor);
        } while (object != end);
    }
}

// a grow pool list whose elements are of the class T
template <class T, class L>
static inline void visitPool(L& list, cPoolVisitor* visitor) {
    T* end;
    T* it = (T*)list.mRing.mpBegin;
    end = (T*)list.mRing.mpEnd;
    if (!list.isEmpty()) {
        do {
            T* cur = it;
            it = (T*)(sPoolRing::nodeOf(cur)->mpNext + 1);
            cur->acceptVisitor(visitor);
        } while (it != end);
    }
}

// a pass of the check: the visitor's result starts true, any object it visits may clear it
static inline bool checkObjects(cCheckpointVisitor* visitor) {
    visitor->mResult = true;
    visitObjects(visitor);
    bool result = visitor->mResult;
    return result;
}

template <class T, class L> static inline bool checkPool(L& list, cCheckpointVisitor* visitor) {
    visitor->mResult = true;
    visitPool<T>(list, visitor);
    return visitor->mResult;
}

extern "C" bool checkpointVisitObjects(cCheckpointVisitor* visitor) {
    bool objects = checkObjects(visitor);
    bool pooled = checkPool<cInstallationPoolEntry>(gInstallationPoolList, visitor);
    bool rest = checkPool<cDestroyableObjectPoolEntry>(gDestroyableObjectPoolList, visitor);
    return rest & (objects & pooled);
}

// slot 105: eWORLDOBJ_FLAG_DRAW_REFLECTION
int cWorldObject::drawsReflection() {
    return miWorldObjFlags & 1;
}

// ---- static initialiser: the flags enum, the class's name, type list, descriptor, "Default" group and
// property definitions, and the default light colour ----

#define FLAG(name, value) cFlagValue(name, value)

static cFlagsDescriptor sWorldObjFlags("eWorldObjFlags", FLAG("eWORLDOBJ_FLAG_DRAW_REFLECTION", 1));

REFLECT_STATICS(cWorldObject, cObject, 0, cTypeLink(0))

REFLECT_REGISTRAR(cWorldObjectRegistrar, sWorldObjectRegistrar)

inline cWorldObjectRegistrar::cWorldObjectRegistrar() {
    static cMatrix4x4PropertyDef s_Mat("sMatrix4x4", "Mat", cWorldObject::registerProperty, offsetof(cWorldObject, mRight), 1, 0x40);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cWorldObject, "sUInt32", miWorldObjFlags, 1, 4);
}

sU8ColorInit cWorldObject::sLightColour(127, 127, 127, 255);

#pragma sym on
#include "game/cWorldObjectImpl.h"

extern "C" cWorldObject* __dt__12cWorldObjectFv(cWorldObject* self, int flag);
