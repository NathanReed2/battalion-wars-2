// IceContainer: ICE's core helpers the OPCODE code uses: the udword and size_t containers, the handle manager, the
// 3x3 / 4x4 matrix pieces of the OBB, the OBB's corners and containment test, and the radix sort.

#include "physx/IceMaths.h"
#include "game/kuju_ps.h"
#include "physx/Actor.h"
#include "physx/NpActor.h"
#include "physx/NxBounds3.h"
#include "physx/NxBox.h"
#include "physx/NxCapsule.h"
#include "physx/NxMat34.h"
#include "physx/NxPlane.h"
#include "physx/NxRay.h"
#include "physx/NxSegment.h"
#include "physx/NxSphere.h"
#include "physx/NpJointDesc.h"
#include "physx/PxPruner.h"

using namespace IceCore;
using namespace IceMaths;

extern "C" double __fabs(double); // the fabs instruction
extern "C" NxMat34 actorGetGlobalPose(Actor* actor);                          // Actor.cpp
extern "C" void PxNormalToTangents(NxVec3* normal, NxVec3* tangent0, NxVec3* tangent1); // Observable
extern "C" f32 PxFastSqrt(f32 x);                                            // below: the square root

// The forwarders' targets (Box, FPU, Observable)
extern "C" bool boxContainsPoint(const NxBox& box, const NxVec3& point);
extern "C" void PxBoxFromBoundsPose(NxBox* box, const NxBounds3* bounds, const NxMat34* pose);
extern "C" bool PxBoxFacePlanes(const NxBox* box, NxPlane* planes);
extern "C" bool PxBoxCorners(const NxBox* box, NxVec3* out);
extern "C" bool computeBoxVertexNormals(const NxBox* box, NxVec3* out);
extern "C" u32* getBoxEdges();
extern "C" int* getBoxEdgesAxes();
extern "C" u32* getBoxTriangles();
extern "C" NxVec3* getBoxLocalEdgeNormals();
extern "C" void computeBoxWorldEdgeNormal(NxBox* box, int n, NxVec3* out);
extern "C" void PxCapsuleAroundBox(const NxBox* box, NxCapsule* capsule);
extern "C" bool PxBoxInsideBox(const NxBox* a, const NxBox* b);
extern "C" u32* getBoxQuads();
extern "C" u32* boxVertexToQuad(int n);
extern "C" void PxBoxAroundCapsule(const NxCapsule* capsule, NxBox* box);
extern "C" void setFPUPrecision24();
extern "C" void setFPUPrecision53();
extern "C" void setFPUPrecision64();
extern "C" void setFPURoundingChop();
extern "C" void setFPURoundingUp();
extern "C" void setFPURoundingDown();
extern "C" void setFPURoundingNear();
extern "C" void setFPUExceptions();
extern "C" int intChop(f32* p);
extern "C" int intFloor(f32* p);
extern "C" int intCeil(f32* p);
extern "C" f32 computeDistanceSquared(const NxRay* ray, const NxVec3* point, f32* t);
extern "C" f32 PxSegmentPointDistanceSq(const NxSegment* segment, const NxVec3* point, f32* t);
extern "C" int computeSphere(NxSphere* out, u32 count, NxVec3* points);
extern "C" int PxSphereFromPoints(NxSphere* out, u32 count, NxVec3* points);
extern "C" void PxSphereMerge(NxSphere* out, NxSphere* a, NxSphere* b);
extern "C" bool diagonalizeInertiaTensor(NxMat33* m, NxVec3* eigenvalues, NxMat33* eigenvectors);
extern "C" void PxMat33FromToRotation(NxVec3* src, NxVec3* dst, NxMat33* out);
extern "C" void computeBounds(NxVec3* lower, NxVec3* upper, int count, NxVec3* points);
extern "C" u32 crc32__12NxFoundationFPCvUi(u8* data, u32 size);
extern "C" bool PxRayAabbEntry(f32* boxMin, f32* boxMax, f32* start, f32* heading, f32* entry);
extern "C" u32 PxRayAabbEntryPlane(f32* boxMin, f32* boxMax, f32* start, f32* heading, f32* entry, f32* dist);
extern "C" bool PxSegmentBoxContact(NxVec3* start, NxVec3* end, NxVec3* boxMin, NxVec3* boxMax, NxVec3* contact);
extern "C" bool PxSegmentObbOverlap(NxVec3* start, NxVec3* end, NxVec3* boxCentre, NxVec3* halfSize, NxMat33* axes);
extern "C" bool PxRayObbOverlap(NxRay* line, NxVec3* boxCentre, NxVec3* halfSize, NxMat33* axes);
extern "C" bool segmentAABBIntersect(NxVec3* start, NxVec3* end, NxVec3* boxMin, NxVec3* boxMax);
extern "C" bool PxTriangleBoxOverlap(NxVec3* corner0, NxVec3* corner1, NxVec3* corner2, NxVec3* boxCenter, NxVec3* halfSize);

#include "physx/MSLFabs.h" // MSL's math.h pair

// ---- Container ----

Container::Container()
    : mMaxNbEntries(0), mCurNbEntries(0), mEntries(0), mGrowthFactor(2.0f)
{
}

Container::~Container()
{
    Empty();
}

// Entries the caller owns: a negative growth factor stops Empty and Resize from freeing or growing them.
void Container::InitSharedBuffers(udword maxEntries, udword* entries)
{
    Empty();
    mMaxNbEntries = maxEntries;
    mEntries = entries;
    mGrowthFactor = -1.0f;
}

Container& Container::Empty()
{
    if (mGrowthFactor >= 0.0f) {
        ICE_FREE(mEntries);
    }
    mCurNbEntries = mMaxNbEntries = 0;
    return *this;
}

bool Container::Resize(udword needed)
{
    if (mGrowthFactor <= 0.0f) {
        return false;
    }

    mMaxNbEntries = mMaxNbEntries ? udword((f32)mMaxNbEntries * mGrowthFactor) : 7;
    if (mMaxNbEntries < mCurNbEntries + needed) {
        mMaxNbEntries = mCurNbEntries + needed;
    }

    udword* newEntries = (udword*)GetAllocator()->malloc(mMaxNbEntries * sizeof(udword), MEMORY_UNK_40);
    if (!newEntries) {
        return false;
    }
    if (mCurNbEntries) {
        memcpy(newEntries, mEntries, mCurNbEntries * sizeof(udword));
    }
    ICE_FREE(mEntries);
    mEntries = newEntries;
    return true;
}

// ---- ContainerSizeT ----

ContainerSizeT::ContainerSizeT()
    : mMaxNbEntries(0), mCurNbEntries(0), mEntries(0), mGrowthFactor(2.0f)
{
}

ContainerSizeT::~ContainerSizeT()
{
    Empty();
}

void ContainerSizeT::InitSharedBuffers(udword maxEntries, unsigned long* entries)
{
    Empty();
    mMaxNbEntries = maxEntries;
    mEntries = entries;
    mGrowthFactor = -1.0f;
}

ContainerSizeT& ContainerSizeT::Empty()
{
    if (mGrowthFactor >= 0.0f) {
        ICE_FREE(mEntries);
    }
    mCurNbEntries = mMaxNbEntries = 0;
    return *this;
}

// Removes the first entry equal to entry: the last entry takes its place.
bool ContainerSizeT::Delete(unsigned long entry)
{
    for (udword i = 0; i < mCurNbEntries; i++) {
        if (mEntries[i] == entry) {
            DeleteIndex(i);
            return true;
        }
    }
    return false;
}

bool ContainerSizeT::Resize(udword needed)
{
    if (mGrowthFactor <= 0.0f) {
        return false;
    }

    mMaxNbEntries = mMaxNbEntries ? udword((f32)mMaxNbEntries * mGrowthFactor) : 7;
    if (mMaxNbEntries < mCurNbEntries + needed) {
        mMaxNbEntries = mCurNbEntries + needed;
    }

    unsigned long* newEntries =
        (unsigned long*)GetAllocator()->malloc(mMaxNbEntries * sizeof(unsigned long), MEMORY_UNK_40);
    if (!newEntries) {
        return false;
    }
    if (mCurNbEntries) {
        memcpy(newEntries, mEntries, mCurNbEntries * sizeof(unsigned long));
    }
    ICE_FREE(mEntries);
    mEntries = newEntries;
    return true;
}

// ---- HandleManager ----

HandleManager::HandleManager()
    : mCurrentNbObjects(0), mNbFreeIndices(0)
{
    mMaxNbObjects = 2;
    mObjects = (void**)GetAllocator()->malloc(mMaxNbObjects * sizeof(void*), MEMORY_UNK_42);
    mOutToIn = (unsigned short*)GetAllocator()->malloc(mMaxNbObjects * sizeof(unsigned short), MEMORY_UNK_43);
    mInToOut = (unsigned short*)GetAllocator()->malloc(mMaxNbObjects * sizeof(unsigned short), MEMORY_UNK_44);
    mStamps = (unsigned short*)GetAllocator()->malloc(mMaxNbObjects * sizeof(unsigned short), MEMORY_UNK_45);
    memset(mOutToIn, 0xFF, mMaxNbObjects * sizeof(unsigned short));
    memset(mInToOut, 0xFF, mMaxNbObjects * sizeof(unsigned short));
    memset(mStamps, 0, mMaxNbObjects * sizeof(unsigned short));
}

HandleManager::~HandleManager()
{
    SetupLists();
}

// Frees the four lists and takes the given ones.
bool HandleManager::SetupLists(void** objects, unsigned short* outToIn, unsigned short* inToOut,
                               unsigned short* stamps)
{
    ICE_FREE(mStamps);
    ICE_FREE(mInToOut);
    ICE_FREE(mOutToIn);
    ICE_FREE(mObjects);

    mObjects = objects;
    mOutToIn = outToIn;
    mInToOut = inToOut;
    mStamps = stamps;
    return true;
}

udword HandleManager::Add(void* object)
{
    if (mNbFreeIndices) {
        // recycle the virtual index kept after the last object
        unsigned short freeIndex = mInToOut[mCurrentNbObjects];
        mObjects[mCurrentNbObjects] = object;
        mOutToIn[freeIndex] = (unsigned short)mCurrentNbObjects++;
        mNbFreeIndices--;
        return (mStamps[freeIndex] << 16) | freeIndex;
    }

    if (mCurrentNbObjects == mMaxNbObjects) {
        mMaxNbObjects <<= 1;
        if (mMaxNbObjects > 0xFFFF) {
            mMaxNbObjects = 0xFFFF;
        }
        void** newList = (void**)GetAllocator()->malloc(mMaxNbObjects * sizeof(void*), MEMORY_UNK_42);
        unsigned short* newOTI =
            (unsigned short*)GetAllocator()->malloc(mMaxNbObjects * sizeof(unsigned short), MEMORY_UNK_43);
        unsigned short* newITO =
            (unsigned short*)GetAllocator()->malloc(mMaxNbObjects * sizeof(unsigned short), MEMORY_UNK_44);
        unsigned short* newStamps =
            (unsigned short*)GetAllocator()->malloc(mMaxNbObjects * sizeof(unsigned short), MEMORY_UNK_45);
        memcpy(newList, mObjects, mCurrentNbObjects * sizeof(void*));
        memcpy(newOTI, mOutToIn, mCurrentNbObjects * sizeof(unsigned short));
        memcpy(newITO, mInToOut, mCurrentNbObjects * sizeof(unsigned short));
        memcpy(newStamps, mStamps, mCurrentNbObjects * sizeof(unsigned short));
        memset(newOTI + mCurrentNbObjects, 0xFF, (mMaxNbObjects - mCurrentNbObjects) * sizeof(unsigned short));
        memset(newITO + mCurrentNbObjects, 0xFF, (mMaxNbObjects - mCurrentNbObjects) * sizeof(unsigned short));
        memset(newStamps + mCurrentNbObjects, 0, (mMaxNbObjects - mCurrentNbObjects) * sizeof(unsigned short));
        SetupLists(newList, newOTI, newITO, newStamps);
    }

    mObjects[mCurrentNbObjects] = object;
    mOutToIn[mCurrentNbObjects] = (unsigned short)mCurrentNbObjects;
    mInToOut[mCurrentNbObjects] = (unsigned short)mCurrentNbObjects;
    udword index = mCurrentNbObjects++;
    return (mStamps[index] << 16) | index;
}

void HandleManager::Remove(udword handle)
{
    unsigned short virtualIndex = (unsigned short)handle;
    if (virtualIndex >= mMaxNbObjects) {
        return;
    }
    unsigned short physicalIndex = mOutToIn[virtualIndex];
    if (physicalIndex == 0xFFFF) {
        return;
    }
    if (physicalIndex >= mMaxNbObjects) {
        return;
    }
    if (mCurrentNbObjects) {
        if (mStamps[virtualIndex] != handle >> 16) {
            return;
        }
        // the last object fills the hole; its virtual index is remapped
        mObjects[physicalIndex] = mObjects[--mCurrentNbObjects];
        mOutToIn[mInToOut[mCurrentNbObjects]] = (unsigned short)physicalIndex;
        mInToOut[physicalIndex] = mInToOut[mCurrentNbObjects];
        // the freed virtual index is kept after the last object
        mInToOut[mCurrentNbObjects] = virtualIndex;
        mOutToIn[virtualIndex] = 0xFFFF;
        mNbFreeIndices++;
        mStamps[virtualIndex]++;
    }
}

// ---- Matrices ----

Matrix3x3::operator Matrix4x4() const
{
    return Matrix4x4(m[0][0], m[0][1], m[0][2], 0.0f, m[1][0], m[1][1], m[1][2], 0.0f, m[2][0], m[2][1], m[2][2], 0.0f,
                     0.0f, 0.0f, 0.0f, 1.0f);
}

// Inverse of a rotation plus translation: the transposed rotation and the translation rotated back.
void IceMaths::InvertPRMatrix(Matrix4x4& dest, const Matrix4x4& src)
{
    dest.m[0][0] = src.m[0][0];
    dest.m[1][0] = src.m[0][1];
    dest.m[2][0] = src.m[0][2];
    dest.m[3][0] = -(src.m[3][0] * src.m[0][0] + src.m[3][1] * src.m[0][1] + src.m[3][2] * src.m[0][2]);

    dest.m[0][1] = src.m[1][0];
    dest.m[1][1] = src.m[1][1];
    dest.m[2][1] = src.m[1][2];
    dest.m[3][1] = -(src.m[3][0] * src.m[1][0] + src.m[3][1] * src.m[1][1] + src.m[3][2] * src.m[1][2]);

    dest.m[0][2] = src.m[2][0];
    dest.m[1][2] = src.m[2][1];
    dest.m[2][2] = src.m[2][2];
    dest.m[3][2] = -(src.m[3][0] * src.m[2][0] + src.m[3][1] * src.m[2][1] + src.m[3][2] * src.m[2][2]);

    dest.m[0][3] = 0.0f;
    dest.m[1][3] = 0.0f;
    dest.m[2][3] = 0.0f;
    dest.m[3][3] = 1.0f;
}

// ---- OBB ----

// The eight corners: 0 = ---, 1 = +--, 2 = ++-, 3 = -+-, 4 = --+, 5 = +-+, 6 = +++, 7 = -++ (axes 0, 1, 2).
bool OBB::ComputePoints(Point* pts) const
{
    if (!pts) {
        return false;
    }

    Point axis0 = mRot[0];
    Point axis1 = mRot[1];
    Point axis2 = mRot[2];

    axis0 *= mExtents.x;
    axis1 *= mExtents.y;
    axis2 *= mExtents.z;

    pts[0] = mCenter - axis0 - axis1 - axis2;
    pts[1] = mCenter + axis0 - axis1 - axis2;
    pts[2] = mCenter + axis0 + axis1 - axis2;
    pts[3] = mCenter - axis0 + axis1 - axis2;
    pts[4] = mCenter - axis0 - axis1 + axis2;
    pts[5] = mCenter + axis0 - axis1 + axis2;
    pts[6] = mCenter + axis0 + axis1 + axis2;
    pts[7] = mCenter - axis0 + axis1 + axis2;

    return true;
}

// The twelve edges as corner index pairs (ComputePoints' numbering).
const udword* OBB::GetEdges() const
{
    static udword Indices[] = {0, 1, 1, 2, 2, 3, 3, 0, 7, 6, 6, 5, 5, 4, 4, 7, 1, 5, 6, 2, 3, 7, 4, 0};
    return Indices;
}

// This box lies inside box: box's frame is inverted, this box moved into it and its bounds compared per axis.
BOOL OBB::IsInside(const OBB& box) const
{
    Matrix4x4 m0Inv;
    {
        Matrix4x4 m0 = box.mRot;
        m0.SetTrans(box.mCenter);
        InvertPRMatrix(m0Inv, m0);
    }

    OBB in0;
    Rotate(m0Inv, in0);

    const Matrix3x3& mtx = in0.mRot;

    f32 f = fabsf(mtx.m[0][0] * mExtents.x) + fabsf(mtx.m[1][0] * mExtents.y) + fabsf(mtx.m[2][0] * mExtents.z) -
            box.mExtents.x;
    if (f > in0.mCenter.x) {
        return FALSE;
    }
    if (-f < in0.mCenter.x) {
        return FALSE;
    }

    f = fabsf(mtx.m[0][1] * mExtents.x) + fabsf(mtx.m[1][1] * mExtents.y) + fabsf(mtx.m[2][1] * mExtents.z) -
        box.mExtents.y;
    if (f > in0.mCenter.y) {
        return FALSE;
    }
    if (-f < in0.mCenter.y) {
        return FALSE;
    }

    f = fabsf(mtx.m[0][2] * mExtents.x) + fabsf(mtx.m[1][2] * mExtents.y) + fabsf(mtx.m[2][2] * mExtents.z) -
        box.mExtents.z;
    if (f > in0.mCenter.z) {
        return FALSE;
    }
    if (-f < in0.mCenter.z) {
        return FALSE;
    }

    return TRUE;
}

// ---- RadixSort ----

#define INVALID_RANKS (mCurrentSize & 0x80000000)
#define VALIDATE_RANKS mCurrentSize &= 0x7FFFFFFF

RadixSort::RadixSort()
    : mCurrentSize(0), mRanks(0), mRanks2(0), mTotalCalls(0), mNbHits(0), mDeleteRanks(true)
{
    mCurrentSize |= 0x80000000;
}

RadixSort::~RadixSort()
{
    if (mDeleteRanks) {
        ICE_FREE(mRanks2);
        ICE_FREE(mRanks);
    }
}

bool RadixSort::Resize(udword nb)
{
    if (mDeleteRanks) {
        ICE_FREE(mRanks2);
        ICE_FREE(mRanks);

        mRanks = (udword*)GetAllocator()->malloc(nb * sizeof(udword), MEMORY_UNK_48);
        if (!mRanks) {
            return false;
        }
        mRanks2 = (udword*)GetAllocator()->malloc(nb * sizeof(udword), MEMORY_UNK_49);
        if (!mRanks2) {
            return false;
        }
    }
    return true;
}

// The four byte histograms in one read of the input (big-endian: the first byte is the most significant). The input
// read in the previous sorted order stops at the first value out of order; if there is none the previous ranks stay.
#define CREATE_HISTOGRAMS(type, buffer)                                                                                \
    memset(histogram, 0, 256 * 4 * sizeof(udword));                                                                    \
                                                                                                                       \
    const unsigned char* p = (const unsigned char*)input;                                                              \
    const unsigned char* pe = &p[nb * 4];                                                                              \
    udword* h3 = &histogram[768];                                                                                      \
    udword* h2 = &histogram[512];                                                                                      \
    udword* h1 = &histogram[256];                                                                                      \
    udword* h0 = &histogram[0];                                                                                        \
                                                                                                                       \
    bool alreadySorted = true;                                                                                         \
                                                                                                                       \
    if (INVALID_RANKS) {                                                                                               \
        const type* running = (const type*)buffer;                                                                     \
        type prevVal = *running;                                                                                       \
                                                                                                                       \
        while (p != pe) {                                                                                              \
            type val = *running++;                                                                                     \
            if (val < prevVal) {                                                                                       \
                alreadySorted = false;                                                                                 \
                break;                                                                                                 \
            }                                                                                                          \
            prevVal = val;                                                                                             \
                                                                                                                       \
            h3[*p++]++;                                                                                                \
            h2[*p++]++;                                                                                                \
            h1[*p++]++;                                                                                                \
            h0[*p++]++;                                                                                                \
        }                                                                                                              \
                                                                                                                       \
        if (alreadySorted) {                                                                                           \
            mNbHits++;                                                                                                 \
            for (udword i = 0; i < nb; i++) {                                                                          \
                mRanks[i] = i;                                                                                         \
            }                                                                                                          \
            return *this;                                                                                              \
        }                                                                                                              \
    } else {                                                                                                           \
        const udword* indices = mRanks;                                                                                \
        type prevVal = (type)buffer[*indices];                                                                         \
                                                                                                                       \
        while (p != pe) {                                                                                              \
            type val = (type)buffer[*indices++];                                                                       \
            if (val < prevVal) {                                                                                       \
                alreadySorted = false;                                                                                 \
                break;                                                                                                 \
            }                                                                                                          \
            prevVal = val;                                                                                             \
                                                                                                                       \
            h3[*p++]++;                                                                                                \
            h2[*p++]++;                                                                                                \
            h1[*p++]++;                                                                                                \
            h0[*p++]++;                                                                                                \
        }                                                                                                              \
                                                                                                                       \
        if (alreadySorted) {                                                                                           \
            mNbHits++;                                                                                                 \
            return *this;                                                                                              \
        }                                                                                                              \
    }                                                                                                                  \
                                                                                                                       \
    while (p != pe) {                                                                                                  \
        h3[*p++]++;                                                                                                    \
        h2[*p++]++;                                                                                                    \
        h1[*p++]++;                                                                                                    \
        h0[*p++]++;                                                                                                    \
    }

// A pass whose byte is the same in every value is skipped (the byte is read at the pass number, as on x86).
#define CHECK_PASS_VALIDITY(pass)                                                                                      \
    const udword* curCount = &histogram[pass << 8];                                                                    \
    bool performPass = true;                                                                                           \
    udword uniqueVal = *(((const unsigned char*)input) + pass);                                                        \
    if (curCount[uniqueVal] == nb) {                                                                                   \
        performPass = false;                                                                                           \
    }

RadixSort& RadixSort::Sort(const udword* input, udword nb, RadixHint hint)
{
    if (!input || !nb || nb & 0x80000000) {
        return *this;
    }

    mTotalCalls++;

    CheckResize(nb);

    udword histogram[256 * 4];
    udword* link[256];

    if (hint == RADIX_UNSIGNED) {
        CREATE_HISTOGRAMS(udword, input);
    } else {
        CREATE_HISTOGRAMS(int, input);
    }

    // The negative values: the upper half of the most significant byte's histogram.
    udword nbNegativeValues = 0;
    if (hint == RADIX_SIGNED) {
        udword* h3 = &histogram[768];
        for (udword i = 128; i < 256; i++) {
            nbNegativeValues += h3[i];
        }
    }

    for (udword j = 0; j < 4; j++) {
        CHECK_PASS_VALIDITY(j);

        if (performPass) {
            if (j != 3 || hint == RADIX_UNSIGNED) {
                link[0] = mRanks2;
                for (udword i = 1; i < 256; i++) {
                    link[i] = link[i - 1] + curCount[i - 1];
                }
            } else {
                // the positive values go after the negative ones
                link[0] = &mRanks2[nbNegativeValues];
                for (udword i = 1; i < 128; i++) {
                    link[i] = link[i - 1] + curCount[i - 1];
                }
                link[128] = mRanks2;
                for (udword i = 129; i < 256; i++) {
                    link[i] = link[i - 1] + curCount[i - 1];
                }
            }

            const unsigned char* inputBytes = (const unsigned char*)input;
            inputBytes += 3 - j;
            if (INVALID_RANKS) {
                for (udword i = 0; i < nb; i++) {
                    *link[inputBytes[i << 2]]++ = i;
                }
                VALIDATE_RANKS;
            } else {
                const udword* indices = mRanks;
                const udword* indicesEnd = &mRanks[nb];
                while (indices != indicesEnd) {
                    udword id = *indices++;
                    *link[inputBytes[id << 2]]++ = id;
                }
            }

            udword* tmp = mRanks;
            mRanks = mRanks2;
            mRanks2 = tmp;
        }
    }
    return *this;
}

RadixSort& RadixSort::Sort(const float* input2, udword nb)
{
    if (!input2 || !nb || nb & 0x80000000) {
        return *this;
    }

    mTotalCalls++;

    const udword* input = (const udword*)input2;

    CheckResize(nb);

    udword histogram[256 * 4];
    udword* link[256];

    {
        CREATE_HISTOGRAMS(float, input2);
    }

    udword nbNegativeValues = 0;
    udword* h3 = &histogram[768];
    for (udword i = 128; i < 256; i++) {
        nbNegativeValues += h3[i];
    }

    for (udword j = 0; j < 4; j++) {
        if (j != 3) {
            CHECK_PASS_VALIDITY(j);

            if (performPass) {
                link[0] = mRanks2;
                for (udword i = 1; i < 256; i++) {
                    link[i] = link[i - 1] + curCount[i - 1];
                }

                const unsigned char* inputBytes = (const unsigned char*)input;
                inputBytes += 3 - j;
                if (INVALID_RANKS) {
                    for (udword i = 0; i < nb; i++) {
                        *link[inputBytes[i << 2]]++ = i;
                    }
                    VALIDATE_RANKS;
                } else {
                    const udword* indices = mRanks;
                    const udword* indicesEnd = &mRanks[nb];
                    while (indices != indicesEnd) {
                        udword id = *indices++;
                        *link[inputBytes[id << 2]]++ = id;
                    }
                }

                udword* tmp = mRanks;
                mRanks = mRanks2;
                mRanks2 = tmp;
            }
        } else {
            CHECK_PASS_VALIDITY(j);

            if (performPass) {
                // the positive values after the negative ones, the negative ones in reverse order
                link[0] = &mRanks2[nbNegativeValues];
                for (udword i = 1; i < 128; i++) {
                    link[i] = link[i - 1] + curCount[i - 1];
                }

                link[255] = mRanks2;
                for (udword i = 0; i < 127; i++) {
                    link[254 - i] = link[255 - i] + curCount[255 - i];
                }
                for (udword i = 128; i < 256; i++) {
                    link[i] += curCount[i];
                }

                if (INVALID_RANKS) {
                    for (udword i = 0; i < nb; i++) {
                        udword radix = input[i] >> 24;
                        if (radix < 128) {
                            *link[radix]++ = i;
                        } else {
                            *(--link[radix]) = i;
                        }
                    }
                    VALIDATE_RANKS;
                } else {
                    for (udword i = 0; i < nb; i++) {
                        udword radix = input[mRanks[i]] >> 24;
                        if (radix < 128) {
                            *link[radix]++ = mRanks[i];
                        } else {
                            *(--link[radix]) = mRanks[i];
                        }
                    }
                }

                udword* tmp = mRanks;
                mRanks = mRanks2;
                mRanks2 = tmp;
            } else {
                // a skipped sign pass still reverses the list when every value is negative
                if (uniqueVal >= 128) {
                    if (INVALID_RANKS) {
                        for (udword i = 0; i < nb; i++) {
                            mRanks2[i] = nb - i - 1;
                        }
                        VALIDATE_RANKS;
                    } else {
                        for (udword i = 0; i < nb; i++) {
                            mRanks2[i] = mRanks[nb - i - 1];
                        }
                    }

                    udword* tmp = mRanks;
                    mRanks = mRanks2;
                    mRanks2 = tmp;
                }
            }
        }
    }
    return *this;
}

// ---- the segment distance, the signature manager, the joint description helpers, the
// exported forwarders and the square root

// s * p by value (ICE's friend operator*(float, const Point&))
extern "C" IceMaths::Point __ml__8IceMathsFfRCQ28IceMaths5Point(const IceMaths::Point& p, f32 s);

// the squared distance from a point to the segment, and the parameter of the closest point
f32 Segment::SquareDistance(const Point& point, f32* t) const
{
    Point diff = point - mP0;
    Point dir = mP1 - mP0;
    f32 fT = diff | dir;
    if (fT <= 0.0f) {
        fT = 0.0f;
    } else {
        f32 sqrLen = dir | dir;
        if (fT >= sqrLen) {
            fT = 1.0f;
            diff -= dir;
        } else {
            fT /= sqrLen;
            diff -= __ml__8IceMathsFfRCQ28IceMaths5Point(dir, fT);
        }
    }
    if (t) {
        *t = fT;
    }
    return diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
}

// The signature manager: the handle manager the signed objects register with (created by the first one, released by
// ReleaseSignatureManager from the SDK's destructor)
HandleManager* gHandleManager;

void ReleaseSignatureManager()
{
    if (gHandleManager) {
        delete gHandleManager;
        gHandleManager = 0;
    }
}

// registers the object with the signature manager (created here on first use); the
// handle is the object's signature
PrunerSignature::PrunerSignature()
{
    mUpdateCount = 0;
    if (!gHandleManager) {
        gHandleManager = new ((MemoryType)0x25) HandleManager;
    }
    if (gHandleManager) {
        mHandle = gHandleManager->Add(this);
    }
}

PrunerSignature::~PrunerSignature()
{
    if (gHandleManager) {
        gHandleManager->Remove(mHandle);
    }
}

// The SDK's NxMat33::multiplyByTranspose(src, dst) and NxMat34::multiplyByInverseRT by value
static inline void mulTranspose(const NxMat33& m, const NxVec3& src, NxVec3& dst)
{
    f32 x = m.m[0][0] * src.x + m.m[1][0] * src.y + m.m[2][0] * src.z;
    f32 y = m.m[0][1] * src.x + m.m[1][1] * src.y + m.m[2][1] * src.z;
    f32 z = m.m[0][2] * src.x + m.m[1][2] * src.y + m.m[2][2] * src.z;
    dst.x = x;
    dst.y = y;
    dst.z = z;
}

static inline NxVec3 transposeTimes(const NxMat33& m, const NxVec3& src)
{
    NxVec3 dst;
    mulTranspose(m, src, dst);
    return dst;
}

static inline NxVec3 vecMinus(const NxVec3& a, const NxVec3& b)
{
    NxVec3 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    return r;
}

static inline NxVec3 inverseRT(const NxMat34& m, const NxVec3& src)
{
    NxVec3 dst;
    mulTranspose(m.rotation, vecMinus(src, m.translation), dst);
    return dst;
}

// A joint description's body: the core actor of the Np actor, none without one
static inline Actor* coreActor(NxActor* actor)
{
    Actor* core = 0;
    if (actor) {
        core = &static_cast<NpActor*>(actor)->mCoreActor;
    }
    return core;
}

// the joint description's local anchors from a global one (NxJointDesc::setGlobalAnchor)
extern "C" void NpJointDesc_SetGlobalAnchor__FR11NxJointDescRC6NxVec3(NpJointDesc* desc, const NxVec3* anchor)
{
    for (int i = 0; i < 2; i++) {
        Actor* core = coreActor(desc->actor[i]);
        if (core) {
            desc->localAnchor[i] = inverseRT(actorGetGlobalPose(core), *anchor);
        } else {
            desc->localAnchor[i] = *anchor;
        }
    }
}

// the local axes and normals from a global axis, normalised, with its second tangent as the normal
// (NxJointDesc::setGlobalAxis)
extern "C" void NpJointDesc_SetGlobalAxis__FR11NxJointDescRC6NxVec3(NpJointDesc* desc, const NxVec3* globalAxis)
{
    NxVec3 axis = *globalAxis;
    NxVec3 normal;
    NxVec3 tangent;
    f32 length = PxFastSqrt(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
    if (length) {
        f32 inverse = 1.0f / length;
        axis.x *= inverse;
        axis.y *= inverse;
        axis.z *= inverse;
    }
    PxNormalToTangents(&axis, &tangent, &normal);
    for (int i = 0; i < 2; i++) {
        Actor* core = coreActor(desc->actor[i]);
        if (core) {
            NxMat34 pose = actorGetGlobalPose(core);
            desc->localAxis[i] = transposeTimes(pose.rotation, axis);
            desc->localNormal[i] = transposeTimes(pose.rotation, normal);
        } else {
            desc->localAxis[i] = axis;
            desc->localNormal[i] = normal;
        }
    }
}

// the exported entry points of the geometry helpers, each a tail branch to its body
extern "C" bool NpBoxContainsPoint__FRC5NxBoxRC6NxVec3(const NxBox& box, const NxVec3& point) { return boxContainsPoint(box, point); }
extern "C" void NpCreateBox__FR5NxBoxRC9NxBounds3RC7NxMat34(NxBox* box, const NxBounds3* bounds, const NxMat34* pose) { PxBoxFromBoundsPose(box, bounds, pose); }
extern "C" bool NpComputeBoxPlanes__FRC5NxBoxP7NxPlane(const NxBox* box, NxPlane* planes) { return PxBoxFacePlanes(box, planes); }
extern "C" bool NpComputeBoxPoints__FRC5NxBoxP6NxVec3(const NxBox* box, NxVec3* out) { return PxBoxCorners(box, out); }
extern "C" bool NpComputeBoxVertexNormals__FRC5NxBoxP6NxVec3(NxBox* box, NxVec3* out) { return computeBoxVertexNormals(box, out); }
extern "C" u32* NpGetBoxEdges__Fv() { return getBoxEdges(); }
extern "C" int* NpGetBoxEdgesAxes__Fv() { return getBoxEdgesAxes(); }
extern "C" u32* NpGetBoxTriangles__Fv() { return getBoxTriangles(); }
extern "C" NxVec3* NpGetBoxLocalEdgeNormals__Fv() { return getBoxLocalEdgeNormals(); }
extern "C" void NpComputeBoxWorldEdgeNormal__FRC5NxBoxUiR6NxVec3(NxBox* box, int n, NxVec3* out) { computeBoxWorldEdgeNormal(box, n, out); }
extern "C" void NpComputeCapsuleAroundBox__FRC5NxBoxR9NxCapsule(const NxBox* box, NxCapsule* capsule) { PxCapsuleAroundBox(box, capsule); }
extern "C" bool NpIsBoxAInsideBoxB__FRC5NxBoxRC5NxBox(const NxBox* a, const NxBox* b) { return PxBoxInsideBox(a, b); }
extern "C" u32* NpGetBoxQuads__Fv() { return getBoxQuads(); }
extern "C" u32* NpBoxVertexToQuad__FUi(int n) { return boxVertexToQuad(n); }
extern "C" void NpComputeBoxAroundCapsule__FRC9NxCapsuleR5NxBox(const NxCapsule* capsule, NxBox* box) { PxBoxAroundCapsule(capsule, box); }
extern "C" void NpSetFPUPrecision24__Fv() { setFPUPrecision24(); }
extern "C" void NpSetFPUPrecision53__Fv() { setFPUPrecision53(); }
extern "C" void NpSetFPUPrecision64__Fv() { setFPUPrecision64(); }
extern "C" void NpSetFPURoundingChop__Fv() { setFPURoundingChop(); }
extern "C" void NpSetFPURoundingUp__Fv() { setFPURoundingUp(); }
extern "C" void NpSetFPURoundingDown__Fv() { setFPURoundingDown(); }
extern "C" void NpSetFPURoundingNear__Fv() { setFPURoundingNear(); }
extern "C" void NpSetFPUExceptions__Fb() { setFPUExceptions(); }
extern "C" int NpIntChop__FRCf(f32* p) { return intChop(p); }
extern "C" int NpIntFloor__FRCf(f32* p) { return intFloor(p); }
extern "C" int NpIntCeil__FRCf(f32* p) { return intCeil(p); }
extern "C" f32 NpComputeDistanceSquared__FRC5NxRayRC6NxVec3Pf(const NxRay* ray, const NxVec3* point, f32* t) { return computeDistanceSquared(ray, point, t); }
extern "C" f32 NpComputeSquareDistance__FRC9NxSegmentRC6NxVec3Pf(const NxSegment* segment, const NxVec3* point, f32* t) { return PxSegmentPointDistanceSq(segment, point, t); }
extern "C" int NpComputeSphere__FR8NxSphereUiPC6NxVec3(NxSphere* out, u32 count, NxVec3* points) { return computeSphere(out, count, points); }
extern "C" int NpFastComputeSphere__FR8NxSphereUiPC6NxVec3(NxSphere* out, u32 count, NxVec3* points) { return PxSphereFromPoints(out, count, points); }
extern "C" void NpMergeSpheres__FR8NxSphereRC8NxSphereRC8NxSphere(NxSphere* out, NxSphere* a, NxSphere* b) { PxSphereMerge(out, a, b); }
extern "C" void NpNormalToTangents__FRC6NxVec3R6NxVec3R6NxVec3(NxVec3* normal, NxVec3* tangent0, NxVec3* tangent1) { PxNormalToTangents(normal, tangent0, tangent1); }
extern "C" bool NpDiagonalizeInertiaTensor__FRC7NxMat33R6NxVec3R7NxMat33(NxMat33* m, NxVec3* eigenvalues, NxMat33* eigenvectors) { return diagonalizeInertiaTensor(m, eigenvalues, eigenvectors); }
extern "C" void NpFindRotationMatrix__FRC6NxVec3RC6NxVec3R7NxMat33(NxVec3* src, NxVec3* dst, NxMat33* out) { PxMat33FromToRotation(src, dst, out); }
extern "C" void NpComputeBounds__FR6NxVec3R6NxVec3UiPC6NxVec3(NxVec3* lower, NxVec3* upper, int count, NxVec3* points) { computeBounds(lower, upper, count, points); }
extern "C" u32 NpCrc32__FPCvUi(u8* data, u32 size) { return crc32__12NxFoundationFPCvUi(data, size); }
extern "C" bool NpRayAABBIntersect__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3R6NxVec3(f32* boxMin, f32* boxMax, f32* start, f32* heading, f32* entry) { return PxRayAabbEntry(boxMin, boxMax, start, heading, entry); }
extern "C" u32 NpRayAABBIntersect2__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3R6NxVec3Rf(f32* boxMin, f32* boxMax, f32* start, f32* heading, f32* entry, f32* dist) { return PxRayAabbEntryPlane(boxMin, boxMax, start, heading, entry, dist); }
extern "C" bool NpSegmentBoxIntersect__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3R6NxVec3(NxVec3* start, NxVec3* end, NxVec3* boxMin, NxVec3* boxMax, NxVec3* contact) { return PxSegmentBoxContact(start, end, boxMin, boxMax, contact); }
extern "C" bool NpSegmentOBBIntersect__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3RC7NxMat33(NxVec3* start, NxVec3* end, NxVec3* boxCentre, NxVec3* halfSize, NxMat33* axes) { return PxSegmentObbOverlap(start, end, boxCentre, halfSize, axes); }
extern "C" bool NpRayOBBIntersect__FRC5NxRayRC6NxVec3RC6NxVec3RC7NxMat33(NxRay* line, NxVec3* boxCentre, NxVec3* halfSize, NxMat33* axes) { return PxRayObbOverlap(line, boxCentre, halfSize, axes); }
extern "C" bool NpSegmentAABBIntersect__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3(NxVec3* start, NxVec3* end, NxVec3* boxMin, NxVec3* boxMax) { return segmentAABBIntersect(start, end, boxMin, boxMax); }
extern "C" bool NpTriBoxIntersect__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3(NxVec3* corner0, NxVec3* corner1, NxVec3* corner2, NxVec3* boxCenter, NxVec3* halfSize) { return PxTriangleBoxOverlap(corner0, corner1, corner2, boxCenter, halfSize); }

// the square root (FastSqrt)
extern "C" f32 PxFastSqrt(f32 x)
{
    f32 estimate;
    f32 square;
    f32 half = 0.5f;
    f32 three = 3.0f;
    if (x <= 1.24726e-37f) {
        return 0.0f;
    }
    estimate = rsqrtEstimate(x);
    square = estimate * estimate;
    estimate = (three - square * x) * (estimate * half);
    return x * (estimate >= 0.0f ? estimate : x);
}
