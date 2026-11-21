// OPCODE's colliders as the static pruner runs them on its AABB tree (OPC_AABBCollider AABB, OPC_LSSCollider LSS / OBB,
// OPC_PlanesCollider planes, OPC_RayCollider ray / sphere, OPC_TreeCollider tree / volume; sizes from the constructors and code).
#ifndef PHYSX_OPCODECOLLIDER_H
#define PHYSX_OPCODECOLLIDER_H

#include "physx/IceCore.h"
#include "physx/IceMaths.h"
#include "physx/OpcodeAABBTree.h"

extern "C" double __fabs(double); // the fabs instruction

namespace Opcode {

// Container::Add of a run, skipped when it is empty (the colliders' copy).
inline void addPrimitives(IceCore::Container& container, const udword* entries, udword nb)
{
    if (entries && nb) {
        container.Add(entries, nb);
    }
}

// A collision model as the colliders read it (OPCODE's BaseModel): its mesh, the model code (bit 0 quantized, bit 1
// no leaf nodes, bit 2 a single node) and its tree.
class BaseModel {
public:
  void* __vt;
  const void* mIMesh;
    BOOL HasSingleNode() const { return mModelCode & 4; } // OPC_SINGLE_NODE

  udword mModelCode;
  const void* mSource;
  const void* mTree;
};

// A model over a no-leaf tree whose leaf boxes hold triangle runs (OPCODE's HybridModel).
class HybridModel : public BaseModel {
public:
  udword mNbLeaves;
  const udword* mTriangles; // LeafTriangles: (index << 4) | (count - 1)
  udword mNbPrimitives;
  const udword* mIndices;    // the triangle indices the runs index, or 0
};

// The quantized no-leaf tree's dequantization coefficients.
class AABBQuantizedNoLeafTree {
public:
  void* __vt;
  udword mNbNodes;
  const void* mNodes;
  IceMaths::Point mCenterCoeff;
  IceMaths::Point mExtentsCoeff;
};

struct IndexedTriangle {
    udword mVRef[3];
};

struct VertexPointers {
    const IceMaths::Point* Vertex[3];
};

// The triangles and vertices a model is built over.
class MeshInterface {
public:
    void GetTriangle(VertexPointers& vp, udword index) const;

  u8 pad_00[0x10];
  const IndexedTriangle* mTris;
  const IceMaths::Point* mVerts;
};

// The per-query caches the static pruner keeps in its scratch object.
// The touched primitives and the model they belong to (Collide stores the container in mTouchedPrimitives).
struct VolumeCache {
  IceCore::Container* TouchedPrimitives;
  const void* Model;
};
struct SphereCache : public VolumeCache {
  IceMaths::Point Center; // the last query's fat sphere
  f32 FatRadius2;
  f32 FatCoeff;
};
struct AABBCache : public VolumeCache {
  u8 FatBox[0x18]; // a CollisionAABB
  f32 FatCoeff;
};
struct OBBCache : public VolumeCache {
  IceMaths::OBB FatBox; // the last query's fat box (OBBCollider::InitQuery)
  f32 FatCoeff;
};
struct LSSCache : public VolumeCache {
  IceMaths::LSS Previous; // the fat capsule of the last query (mRadius holds its squared radius)
  f32 FatCoeff;
};

// The box of an AABB query as center and extents.
struct CollisionAABB {
    f32 GetMin(udword axis) const { return mCenter[axis] - mExtents[axis]; }
    f32 GetMax(udword axis) const { return mCenter[axis] + mExtents[axis]; }

  IceMaths::Point mCenter;
  IceMaths::Point mExtents;
};

// Base of every collider: mFlags bit 0 first contact, bit 1 temporal coherence. vtable: the destructor,
// ValidateSettings (pure), InitQuery.
class Collider {
public:
    Collider();
    virtual ~Collider();
    virtual const char* ValidateSettings() = 0;
    virtual void InitQuery(); // contact and temporal hit flags (bits 2 and 3) cleared

    void SetFirstContact(bool flag)
    {
        if (flag) {
            mFlags |= 1;
        } else {
            mFlags &= ~1;
        }
    }
    void SetTemporalCoherence(bool flag)
    {
        if (flag) {
            mFlags |= 2;
        } else {
            mFlags &= ~2;
        }
    }

    BOOL FirstContactEnabled() const { return mFlags & 1; }      // OPC_FIRST_CONTACT
    BOOL TemporalCoherenceEnabled() const { return mFlags & 2; } // OPC_TEMPORAL_COHERENCE
    BOOL GetContactStatus() const { return mFlags & 4; }        // OPC_CONTACT
    BOOL SkipPrimitiveTests() const { return mFlags & 0x10; }   // OPC_NO_PRIMITIVE_TESTS

  udword mFlags;
  const void* mCurrentModel;
  const void* mIMesh;
};

// The no-leaf trees' nodes: a child is a node pointer, or a primitive index * 2 + 1.
struct AABBNoLeafNode {
    BOOL HasPosLeaf() const { return mPosData & 1; }
    BOOL HasNegLeaf() const { return mNegData & 1; }
    const AABBNoLeafNode* GetPos() const { return (const AABBNoLeafNode*)mPosData; }
    const AABBNoLeafNode* GetNeg() const { return (const AABBNoLeafNode*)mNegData; }
    udword GetPosPrimitive() const { return mPosData >> 1; }
    udword GetNegPrimitive() const { return mNegData >> 1; }

  CollisionAABB mAABB;
  udword mPosData;
  udword mNegData;
};
struct AABBQuantizedNoLeafNode {
    BOOL HasPosLeaf() const { return mPosData & 1; }
    BOOL HasNegLeaf() const { return mNegData & 1; }
    const AABBQuantizedNoLeafNode* GetPos() const { return (const AABBQuantizedNoLeafNode*)mPosData; }
    const AABBQuantizedNoLeafNode* GetNeg() const { return (const AABBQuantizedNoLeafNode*)mNegData; }
    udword GetPosPrimitive() const { return mPosData >> 1; }
    udword GetNegPrimitive() const { return mNegData >> 1; }

  s16 mCenter[3];
  u16 mExtents[3];
  udword mPosData;
  udword mNegData;
};

// The base of the volume colliders.
class VolumeCollider : public Collider {
public:
    VolumeCollider();
    virtual ~VolumeCollider() = 0;
    virtual const char* ValidateSettings();
    virtual void InitQuery(); // Collider's, and the two test counters cleared

    // First contact found (contact and first-contact flags).
    BOOL ContactFound() const { return (mFlags & 5) == 5; }

    // Bit 4 (OPC_NO_PRIMITIVE_TESTS): the touched leaves dumped without their primitives tested.
    void SetPrimitiveTests(bool flag)
    {
        if (!flag) {
            mFlags |= 0x10;
        } else {
            mFlags &= ~0x10;
        }
    }

    // The primitives the last query touched (none before the first).
    udword GetNbTouchedPrimitives() const { return mTouchedPrimitives ? mTouchedPrimitives->GetNbEntries() : 0; }
    const udword* GetTouchedPrimitives() const { return mTouchedPrimitives ? mTouchedPrimitives->GetEntries() : 0; }

    // Every primitive under the node into mTouchedPrimitives (stopping at a first contact).
    void _Dump(const AABBNoLeafNode* node);
    void _Dump(const AABBQuantizedNoLeafNode* node);

    // The cache was filled for the current model; otherwise it is claimed for it.
    BOOL IsCacheValid(VolumeCache& cache)
    {
        if (cache.Model != mCurrentModel) {
            cache.Model = mCurrentModel;
            return FALSE;
        }
        return TRUE;
    }

  IceCore::Container* mTouchedPrimitives;
  IceMaths::Point mCenterCoeff; // the quantized trees' dequantization
  IceMaths::Point mExtentsCoeff;
  udword mNbVolumeBVTests;
  udword mNbVolumePrimTests;
};

// OPCODE's CollisionFace: a ray hit.
struct CollisionFace {
  udword mFaceID;
  f32 mDistance;
  f32 mU;
  f32 mV;
};

class RayCollider : public Collider {
public:
    RayCollider();
    virtual ~RayCollider();
    virtual const char* ValidateSettings();
    bool Collide(const IceMaths::Ray& ray, const AABBTree* tree, IceCore::ContainerSizeT& touched);

    void SetMaxDist(f32 maxDist) { mMaxDist = maxDist; }

    // The tree walks of Collide: the boxes the segment (finite mMaxDist) or the ray crosses, leaves into box_indices.
    void _SegmentStab(const AABBTreeNode* node, IceCore::Container& box_indices);
    void _RayStab(const AABBTreeNode* node, IceCore::Container& box_indices);
    BOOL SegmentAABBOverlap(const IceMaths::Point& center, const IceMaths::Point& extents);
    BOOL RayAABBOverlap(const IceMaths::Point& center, const IceMaths::Point& extents);
    // The ray into model space, the 1-triangle case and the cached face (temporal coherence), then mData / mFDir.
    BOOL InitQuery(const IceMaths::Ray& world_ray, const IceMaths::Matrix4x4* world = 0, udword* face_id = 0);
    BOOL RayTriOverlap(const IceMaths::Point& vert0, const IceMaths::Point& vert1, const IceMaths::Point& vert2);

  IceMaths::Point mOrigin;
  IceMaths::Point mDir;
  IceMaths::Point mFDir;  // |mDir| (segment: halved)
  IceMaths::Point mData;  // the segment's half direction
  IceMaths::Point mData2; // the segment's center
  CollisionFace mStabbedFace;
  IceCore::Container* mStabbedFaces; // CollisionFaces: four udwords a face
  udword mNbRayBVTests;
  udword mNbRayPrimTests;
  udword mNbIntersections;
  u8 pad_6C[0x18];
  f32 mMaxDist;
  f32 mGeomEpsilon;
  bool mClosestHit;
  bool mCulling;
  u8 pad_8E[0x2];
};

class HybridRayCollider : public RayCollider {
public:
    HybridRayCollider();
    virtual ~HybridRayCollider();

  IceCore::Container mTouchedBoxes;
};

// The tree-tree collider; only its settings check is written.
class AABBTreeCollider : public Collider {
public:
    AABBTreeCollider();
    virtual ~AABBTreeCollider();
    virtual const char* ValidateSettings();

    // Member names as OPCODE 1.3's AABBTreeCollider
  IceCore::Container mPairs;
  const void* mIMesh0;
  const void* mIMesh1;
  udword mNbBVBVTests;
  udword mNbPrimPrimTests;
  udword mNbBVPrimTests;
  u8 pad_34[0xB4];
  IceMaths::Point mLeafVerts[3];
  u8 pad_10C[4];
  bool mFullBoxBoxTest;
  bool mFullPrimBoxTest;
};

class SphereCollider : public VolumeCollider {
public:
    SphereCollider();
    virtual ~SphereCollider();
    BOOL InitQuery(SphereCache& cache, const IceMaths::Sphere& sphere, const IceMaths::Matrix4x4* worlds = 0,
                   const IceMaths::Matrix4x4* worldm = 0);
    // The triangle against the sphere (mCenter, mRadius2): a vertex inside, or its squared distance.
    BOOL SphereTriOverlap(const IceMaths::Point& vert0, const IceMaths::Point& vert1, const IceMaths::Point& vert2);
    bool Collide(SphereCache& cache, const IceMaths::Sphere& sphere, const AABBTree* tree);
    void _Collide(const AABBTreeNode* node);
    BOOL SphereAABBOverlap(const IceMaths::Point& center, const IceMaths::Point& extents);
    BOOL SphereContainsBox(const IceMaths::Point& bc, const IceMaths::Point& be);

  IceMaths::Point mCenter;
  f32 mRadius2;
};

class HybridSphereCollider : public SphereCollider {
public:
    HybridSphereCollider();
    virtual ~HybridSphereCollider();

  IceCore::Container mTouchedBoxes;
};

class AABBCollider : public VolumeCollider {
public:
    AABBCollider();
    virtual ~AABBCollider();
    bool Collide(AABBCache& cache, const CollisionAABB& box, const AABBTree* tree);

    // The tree walk: the primitives of every node the box touches (all of a node the box contains).
    void _Collide(const AABBTreeNode* node);
    BOOL TriBoxOverlap(); // mLeafVerts against mBox

    BOOL AABBAABBOverlap(const IceMaths::Point& extents, const IceMaths::Point& center)
    {
        mNbVolumeBVTests++;
        f32 tx = mBox.mCenter.x - center.x;
        f32 ex = extents.x + mBox.mExtents.x;
        if ((*(udword*)&tx & 0x7FFFFFFF) > *(udword*)&ex) {
            return FALSE;
        }
        f32 ty = mBox.mCenter.y - center.y;
        f32 ey = extents.y + mBox.mExtents.y;
        if ((*(udword*)&ty & 0x7FFFFFFF) > *(udword*)&ey) {
            return FALSE;
        }
        f32 tz = mBox.mCenter.z - center.z;
        f32 ez = extents.z + mBox.mExtents.z;
        if ((*(udword*)&tz & 0x7FFFFFFF) > *(udword*)&ez) {
            return FALSE;
        }
        return TRUE;
    }
    BOOL AABBContainsBox(const IceMaths::Point& bc, const IceMaths::Point& be)
    {
        if (mMin.x > bc.x - be.x) {
            return FALSE;
        }
        if (mMin.y > bc.y - be.y) {
            return FALSE;
        }
        if (mMin.z > bc.z - be.z) {
            return FALSE;
        }
        if (mMax.x < bc.x + be.x) {
            return FALSE;
        }
        if (mMax.y < bc.y + be.y) {
            return FALSE;
        }
        if (mMax.z < bc.z + be.z) {
            return FALSE;
        }
        return TRUE;
    }

  CollisionAABB mBox;
  IceMaths::Point mMin;
  IceMaths::Point mMax;
  IceMaths::Point mLeafVerts[3];
};

class HybridAABBCollider : public AABBCollider {
public:
    HybridAABBCollider();
    virtual ~HybridAABBCollider();

  IceCore::Container mTouchedBoxes;
};

class OBBCollider : public VolumeCollider {
public:
    OBBCollider();
    virtual ~OBBCollider();
    virtual const char* ValidateSettings();
    bool Collide(OBBCache& cache, const IceMaths::OBB& box, const AABBTree* tree);
    BOOL InitQuery(OBBCache& cache, const IceMaths::OBB& box, const IceMaths::Matrix4x4* worldb = 0,
                   const IceMaths::Matrix4x4* worldm = 0);

    // The leaf triangle (in box space) against the box: its axes, the triangle's plane, the nine edge crosses.
    BOOL TriBoxOverlap();
    // The tree walk without primitive tests: every leaf under an overlapping node is a contact.
    void _CollideNoPrimitiveTest(const AABBNoLeafNode* node);
    // The tree walk on a plain AABBTree (Collide's): every primitive under a contained node or leaf.
    void _Collide(const AABBTreeNode* node);
    void _CollideNoPrimitiveTest(const AABBQuantizedNoLeafNode* node);

    // The node's box (center, extents) against the OBB: OPCODE's separating axis test (the nine cross products
    // only with mFullBoxBoxTest or on the first test).
    BOOL BoxBoxOverlap(const IceMaths::Point& extents, const IceMaths::Point& center);
    // The box (bc, be) inside the OBB.
    BOOL OBBContainsBox(const IceMaths::Point& bc, const IceMaths::Point& be);

  IceMaths::Matrix3x3 mAR; // absolute rotation
  IceMaths::Matrix3x3 mRModelToBox;
  IceMaths::Matrix3x3 mRBoxToModel;
  IceMaths::Point mTModelToBox;
  IceMaths::Point mTBoxToModel;
  IceMaths::Point mBoxExtents;
  IceMaths::Point mB0; // the box's max / min in model space, for OBBContainsBox
  IceMaths::Point mB1;
  f32 mBBx1;
  f32 mBBy1;
  f32 mBBz1;
  f32 mBB_1;
  f32 mBB_2;
  f32 mBB_3;
  f32 mBB_4;
  f32 mBB_5;
  f32 mBB_6;
  f32 mBB_7;
  f32 mBB_8;
  f32 mBB_9;
  IceMaths::Point mLeafVerts[3]; // the leaf triangle in box space
  bool mFullBoxBoxTest;
  u8 pad_131[0xF];
  udword mCachedPrimitive; // -1 in the constructor
  u8 pad_144[0x5C];
};

class HybridOBBCollider : public OBBCollider {
public:
    HybridOBBCollider();
    virtual ~HybridOBBCollider();
    bool Collide(OBBCache& cache, const IceMaths::OBB& box, const HybridModel& model,
                 const IceMaths::Matrix4x4* worldb = 0, const IceMaths::Matrix4x4* worldm = 0);

  IceCore::Container mTouchedBoxes;
};

class PlanesCollider : public VolumeCollider {
public:
    PlanesCollider();
    virtual ~PlanesCollider();
    virtual const char* ValidateSettings();

  udword mNbPlanes;
  IceMaths::Plane* mPlanes; // new[] array
  u8 pad_3C[0xC];
};

class HybridPlanesCollider : public PlanesCollider {
public:
    HybridPlanesCollider();
    virtual ~HybridPlanesCollider();

  IceCore::Container mTouchedBoxes;
};

class LSSCollider : public VolumeCollider {
public:
    LSSCollider();
    virtual ~LSSCollider();
    bool Collide(LSSCache& cache, const IceMaths::LSS& lss, const AABBTree* tree);

    // The capsule in model space, the cache and the single-triangle / temporal coherence shortcuts (TRUE: done).
    BOOL InitQuery(LSSCache& cache, const IceMaths::LSS& lss, const IceMaths::Matrix4x4* worldl,
                   const IceMaths::Matrix4x4* worldm);

    // The tree walk: the primitives of every node the capsule's segment box touches.
    void _Collide(const AABBTreeNode* node);

    // The capsule's segment box (inflated by its radius) against a node's box, OPCODE's segment-AABB separating axes
    // (inline in OPC_LSSCollider.cpp, as OPCODE's OPC_LSSAABBOverlap.h).
    BOOL LSSAABBOverlap(const IceMaths::Point& center, const IceMaths::Point& extents);

  IceMaths::Segment mSeg; // the capsule's segment
  IceMaths::Point mSDir; // half its direction
  IceMaths::Point mFDir; // the absolute values of mSDir
  IceMaths::Point mSCen; // its center
  f32 mRadius;
  f32 mRadius2;
};

class HybridLSSCollider : public LSSCollider {
public:
    HybridLSSCollider();
    virtual ~HybridLSSCollider();

  IceCore::Container mTouchedBoxes;
};

// dest = source * rot + trans.
void TransformPoint(IceMaths::Point& dest, const IceMaths::Point& source, const IceMaths::Matrix3x3& rot,
                    const IceMaths::Point& trans);

} // namespace Opcode

#endif
