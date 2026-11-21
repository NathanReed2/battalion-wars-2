// Observable.cpp: the observer list, ICE's pair manager and the foundation's math helpers.

#include "physx/NxArray.h"
#include "physx/NxCapsule.h"
#include "physx/NxMat33.h"
#include "physx/NxMatInline.h"
#include "physx/NxPlane.h"
#include "physx/NxRay.h"
#include "physx/NxSegment.h"
#include "physx/NxSphere.h"
#include "physx/NxUserAllocator.h"
#include "physx/NxVec3.h"
#include "physx/NxVecInline.h" // the SDK's NxVec3 operators
#include "physx/px_libc.h"
#include "physx/px_types.h"
#include "physx/SceneMembers.h"

// one component of a vector, read through an inline
static inline f32 xOf(const NxVec3& v) { return v.x; }
static inline f32 yOf(const NxVec3& v) { return v.y; }

extern "C" double __fabs(double); // the fabs instruction

// Observer list: each listener's slot 0 gets an event.
struct ObservableList;
struct ObservableListener {
    virtual void onObservableEvent(u32 event, ObservableList* source) = 0;
};
struct ObservableList {
  u32 pad_00; // the vptr of the owning class
  NxArray<ObservableListener*> mListeners;
};

// CRC-32 table (polynomial 0xEDB88320), used by crc32__12NxFoundationFPCvUi
u32 gCrc32Table[256] = {
    0x00000000, 0x77073096, 0xEE0E612C, 0x990951BA,
    0x076DC419, 0x706AF48F, 0xE963A535, 0x9E6495A3,
    0x0EDB8832, 0x79DCB8A4, 0xE0D5E91E, 0x97D2D988,
    0x09B64C2B, 0x7EB17CBD, 0xE7B82D07, 0x90BF1D91,
    0x1DB71064, 0x6AB020F2, 0xF3B97148, 0x84BE41DE,
    0x1ADAD47D, 0x6DDDE4EB, 0xF4D4B551, 0x83D385C7,
    0x136C9856, 0x646BA8C0, 0xFD62F97A, 0x8A65C9EC,
    0x14015C4F, 0x63066CD9, 0xFA0F3D63, 0x8D080DF5,
    0x3B6E20C8, 0x4C69105E, 0xD56041E4, 0xA2677172,
    0x3C03E4D1, 0x4B04D447, 0xD20D85FD, 0xA50AB56B,
    0x35B5A8FA, 0x42B2986C, 0xDBBBC9D6, 0xACBCF940,
    0x32D86CE3, 0x45DF5C75, 0xDCD60DCF, 0xABD13D59,
    0x26D930AC, 0x51DE003A, 0xC8D75180, 0xBFD06116,
    0x21B4F4B5, 0x56B3C423, 0xCFBA9599, 0xB8BDA50F,
    0x2802B89E, 0x5F058808, 0xC60CD9B2, 0xB10BE924,
    0x2F6F7C87, 0x58684C11, 0xC1611DAB, 0xB6662D3D,
    0x76DC4190, 0x01DB7106, 0x98D220BC, 0xEFD5102A,
    0x71B18589, 0x06B6B51F, 0x9FBFE4A5, 0xE8B8D433,
    0x7807C9A2, 0x0F00F934, 0x9609A88E, 0xE10E9818,
    0x7F6A0DBB, 0x086D3D2D, 0x91646C97, 0xE6635C01,
    0x6B6B51F4, 0x1C6C6162, 0x856530D8, 0xF262004E,
    0x6C0695ED, 0x1B01A57B, 0x8208F4C1, 0xF50FC457,
    0x65B0D9C6, 0x12B7E950, 0x8BBEB8EA, 0xFCB9887C,
    0x62DD1DDF, 0x15DA2D49, 0x8CD37CF3, 0xFBD44C65,
    0x4DB26158, 0x3AB551CE, 0xA3BC0074, 0xD4BB30E2,
    0x4ADFA541, 0x3DD895D7, 0xA4D1C46D, 0xD3D6F4FB,
    0x4369E96A, 0x346ED9FC, 0xAD678846, 0xDA60B8D0,
    0x44042D73, 0x33031DE5, 0xAA0A4C5F, 0xDD0D7CC9,
    0x5005713C, 0x270241AA, 0xBE0B1010, 0xC90C2086,
    0x5768B525, 0x206F85B3, 0xB966D409, 0xCE61E49F,
    0x5EDEF90E, 0x29D9C998, 0xB0D09822, 0xC7D7A8B4,
    0x59B33D17, 0x2EB40D81, 0xB7BD5C3B, 0xC0BA6CAD,
    0xEDB88320, 0x9ABFB3B6, 0x03B6E20C, 0x74B1D29A,
    0xEAD54739, 0x9DD277AF, 0x04DB2615, 0x73DC1683,
    0xE3630B12, 0x94643B84, 0x0D6D6A3E, 0x7A6A5AA8,
    0xE40ECF0B, 0x9309FF9D, 0x0A00AE27, 0x7D079EB1,
    0xF00F9344, 0x8708A3D2, 0x1E01F268, 0x6906C2FE,
    0xF762575D, 0x806567CB, 0x196C3671, 0x6E6B06E7,
    0xFED41B76, 0x89D32BE0, 0x10DA7A5A, 0x67DD4ACC,
    0xF9B9DF6F, 0x8EBEEFF9, 0x17B7BE43, 0x60B08ED5,
    0xD6D6A3E8, 0xA1D1937E, 0x38D8C2C4, 0x4FDFF252,
    0xD1BB67F1, 0xA6BC5767, 0x3FB506DD, 0x48B2364B,
    0xD80D2BDA, 0xAF0A1B4C, 0x36034AF6, 0x41047A60,
    0xDF60EFC3, 0xA867DF55, 0x316E8EEF, 0x4669BE79,
    0xCB61B38C, 0xBC66831A, 0x256FD2A0, 0x5268E236,
    0xCC0C7795, 0xBB0B4703, 0x220216B9, 0x5505262F,
    0xC5BA3BBE, 0xB2BD0B28, 0x2BB45A92, 0x5CB36A04,
    0xC2D7FFA7, 0xB5D0CF31, 0x2CD99E8B, 0x5BDEAE1D,
    0x9B64C2B0, 0xEC63F226, 0x756AA39C, 0x026D930A,
    0x9C0906A9, 0xEB0E363F, 0x72076785, 0x05005713,
    0x95BF4A82, 0xE2B87A14, 0x7BB12BAE, 0x0CB61B38,
    0x92D28E9B, 0xE5D5BE0D, 0x7CDCEFB7, 0x0BDBDF21,
    0x86D3D2D4, 0xF1D4E242, 0x68DDB3F8, 0x1FDA836E,
    0x81BE16CD, 0xF6B9265B, 0x6FB077E1, 0x18B74777,
    0x88085AE6, 0xFF0F6A70, 0x66063BCA, 0x11010B5C,
    0x8F659EFF, 0xF862AE69, 0x616BFFD3, 0x166CCF45,
    0xA00AE278, 0xD70DD2EE, 0x4E048354, 0x3903B3C2,
    0xA7672661, 0xD06016F7, 0x4969474D, 0x3E6E77DB,
    0xAED16A4A, 0xD9D65ADC, 0x40DF0B66, 0x37D83BF0,
    0xA9BCAE53, 0xDEBB9EC5, 0x47B2CF7F, 0x30B5FFE9,
    0xBDBDF21C, 0xCABAC28A, 0x53B39330, 0x24B4A3A6,
    0xBAD03605, 0xCDD70693, 0x54DE5729, 0x23D967BF,
    0xB3667A2E, 0xC4614AB8, 0x5D681B02, 0x2A6F2B94,
    0xB40BBE37, 0xC30C8EA1, 0x5A05DF1B, 0x2D02EF8D,
};

extern "C" {

// listeners' event broadcast
void notifyObservers(ObservableList* self, u32 event) {
    u32 count = self->mListeners.mEnd - self->mListeners.mBegin;
    for (u32 i = 0; i < count; i++) {
        self->mListeners.mBegin[i]->onObservableEvent(event, self);
    }
}

int getNumObservers(ObservableList* self) {
    return self->mListeners.mEnd - self->mListeners.mBegin;
}

// the observable's event handler (empty)
void observableEvent() {}

PairManager::PairManager() {
    mCapacity = 0;
    mHashMask = 0;
    mCount = 0;
    mpHashTable = 0;
    mpNext = 0;
    mpEntries = 0;
}

void purge(PairManager* self);

PairManager::~PairManager() {
    purge(this);
}

void purge(PairManager* self) {
    if (self->mpNext) {
        gPxAllocator->free(self->mpNext);
        self->mpNext = 0;
    }
    if (self->mpEntries) {
        gPxAllocator->free(self->mpEntries);
        self->mpEntries = 0;
    }
    if (self->mpHashTable) {
        gPxAllocator->free(self->mpHashTable);
        self->mpHashTable = 0;
    }
    self->mCapacity = 0;
    self->mHashMask = 0;
    self->mCount = 0;
}

sPxPairManagerEntry* findPair__11PairManagerCFUsUs(PairManager* self, u32 id0, u32 id1) {
    int key;
    u32* table = self->mpHashTable;
    if (table == 0) {
        return 0;
    }
    u32 first = id0;
    if (first > id1) {
        id0 = id1;
        id1 = first;
    }
    key = (id0 & 0xFFFF) | (id1 << 16);
    key += ~(key << 15);
    key ^= key >> 10;
    key += key << 3;
    key ^= key >> 6;
    key += ~(key << 11);
    key ^= key >> 16;
    u32 index = table[self->mHashMask & key];
    while (index != 0xFFFFFFFF && self->mpEntries[index].differs(id0, id1)) {
        index = self->mpNext[index];
    }
    if (index == 0xFFFFFFFF) {
        return 0;
    }
    return &self->mpEntries[index];
}

sPxPairManagerEntry* PxIdPairTableInsert(PairManager* self, u32 id0, u16 id1, u32 value, int overwrite) {
    if (id0 > id1) {
        u32 first = id0;
        id0 = id1;
        id1 = first;
    }
    u32 slot = self->bucketOf(id0, id1);
    sPxPairManagerEntry* found = self->find(slot, id0, id1);
    if (found) {
        if (overwrite) {
            found->mValue = value;
        }
        return found;
    }
    if (self->mCount >= self->mCapacity) {
        u32 capacity = PairManager::powerOfTwoAbove(self->mCount + 1);
        self->mCapacity = capacity;
        self->mHashMask = capacity - 1;
        if (self->mpHashTable) {
            gPxAllocator->free(self->mpHashTable);
            self->mpHashTable = 0;
        }
        u32* table = (u32*)gPxAllocator->malloc(self->mCapacity * 4, 0);
        self->mpHashTable = table;
        u32* p = table;
        for (u32 n = self->mCapacity; n != 0; n--) {
            *p++ = 0xFFFFFFFF;
        }
        sPxPairManagerEntry* entries = (sPxPairManagerEntry*)gPxAllocator->malloc(self->mCapacity * 8, 0);
        u32* next = (u32*)gPxAllocator->malloc(self->mCapacity * 4, 0);
        if (self->mCount) {
            memcpy(entries, self->mpEntries, self->mCount * 8);
        }
        for (u32 i = 0; i < self->mCount; i++) {
            int oldKey = self->mpEntries[i].mId0 | (self->mpEntries[i].mId1 << 16);
            u32 oldSlot = PairManager::hashKey(oldKey) & self->mHashMask;
            next[i] = self->mpHashTable[oldSlot];
            self->mpHashTable[oldSlot] = i;
        }
        if (self->mpNext) {
            gPxAllocator->free(self->mpNext);
            self->mpNext = 0;
        }
        if (self->mpEntries) {
            gPxAllocator->free(self->mpEntries);
            self->mpEntries = 0;
        }
        self->mpEntries = entries;
        self->mpNext = next;
        slot = self->bucketOf(id0, id1);
    }
    self->mpEntries[self->mCount].mId0 = id0;
    self->mpEntries[self->mCount].mId1 = id1;
    self->mpEntries[self->mCount].mValue = value;
    self->mpNext[self->mCount] = self->mpHashTable[slot];
    self->mpHashTable[slot] = self->mCount;
    return &self->mpEntries[self->mCount++];
}

// ICE PairManager::RemovePair: the two chain walks, then the last entry moved into the removed one's place
int PxIdPairTableRemove(PairManager* self, u32 id0, u16 id1, u32* value) {
    if (id0 > id1) {
        u32 first = id0;
        id0 = id1;
        id1 = first;
    }
    u32 slot = self->bucketOf(id0, id1);
    sPxPairManagerEntry* found = self->find(slot, id0, id1);
    if (found == 0) {
        return 0;
    }
    if (value) {
        *value = found->mValue;
    }
    u32 index = self->indexOf(found);
    u32 offset = self->mpHashTable[slot];
    u32 previous = 0xFFFFFFFF;
    while (offset != index) {
        previous = offset;
        offset = self->mpNext[offset];
    }
    if (previous != 0xFFFFFFFF) {
        self->mpNext[previous] = self->mpNext[index];
    } else {
        self->mpHashTable[slot] = self->mpNext[index];
    }
    {
        u32 last = self->mCount - 1;
        if (last == index) {
            self->mCount--;
            return 1;
        }
        const sPxPairManagerEntry* lastEntry = &self->mpEntries[last];
        int lastKey = lastEntry->mId0 | (lastEntry->mId1 << 16);
        u32 lastSlot = PairManager::hashKey(lastKey) & self->mHashMask;
        u32 offset = self->mpHashTable[lastSlot];
        u32 previous = 0xFFFFFFFF;
        while (offset != last) {
            previous = offset;
            offset = self->mpNext[offset];
        }
        if (previous != 0xFFFFFFFF) {
            self->mpNext[previous] = self->mpNext[last];
        } else {
            self->mpHashTable[lastSlot] = self->mpNext[last];
        }
        self->mpEntries[index] = self->mpEntries[last];
        self->mpNext[index] = self->mpHashTable[lastSlot];
        self->mpHashTable[lastSlot] = index;
        self->mCount--;
    }
    return 1;
}

// squared distance of a point to a ray; *t gets the point's parameter along the ray, 0 before its origin
f32 computeDistanceSquared(const NxRay* ray, const NxVec3* point, f32* t) {
    NxVec3 diff;
    f32 pointY = point->y;
    diff.x = point->x - ray->origin.x;
    diff.y = pointY - ray->origin.y;
    diff.z = point->z - ray->origin.z;
    f32 along = diff.x * ray->direction.x + diff.y * ray->direction.y + diff.z * ray->direction.z;
    if (along <= 0.0f) {
        along = 0.0f;
    } else {
        NxVec3 on(along * ray->direction.x, along * ray->direction.y, along * ray->direction.z);
        diff.x = diff.x - on.x;
        diff.y = diff.y - on.y;
        diff.z = diff.z - on.z;
    }
    if (t) {
        *t = along;
    }
    return diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
}

// The SDK's computeSquareDistance(segment, point, t)
f32 PxSegmentPointDistanceSq(const NxSegment* segment, const NxVec3* point, f32* t) {
    NxVec3 diff = *point - segment->start;
    NxVec3 dir = segment->end - segment->start;
    f32 fT = diff.dot(dir);
    if (fT <= 0.0f) {
        fT = 0.0f;
    } else {
        f32 sqrLen = dir.magnitudeSquared();
        if (fT >= sqrLen) {
            fT = 1.0f;
            diff -= dir;
        } else {
            fT /= sqrLen;
            diff -= fT * dir;
        }
    }
    if (t) {
        *t = fT;
    }
    return diff.magnitudeSquared();
}

// the epsilon widens the merged radius
void PxSphereMerge(NxSphere* out, NxSphere* a, NxSphere* b) {
    NxVec3 delta;
    f32 centerX = b->center.x;
    f32 centerY = b->center.y;
    delta.x = centerX - a->center.x;
    delta.y = centerY - a->center.y;
    delta.z = b->center.z - a->center.z;
    f32 distSq = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
    f32 dr = b->radius - a->radius;
    if (dr * dr >= distSq) {
        out->center.x = ((dr >= 0.0f) ? b : a)->center.x;
        out->center.y = ((dr >= 0.0f) ? b : a)->center.y;
        out->center.z = ((dr >= 0.0f) ? b : a)->center.z;
        out->radius = ((dr >= 0.0f) ? b : a)->radius;
    } else {
        f32 dist = PxFastSqrt(distSq);
        out->center.x = a->center.x;
        out->center.y = a->center.y;
        out->center.z = a->center.z;
        if (dist > 1.1920929e-7f) {
            f32 s = (dist + dr) / (2.0f * dist);
            NxVec3 on = nxScaledBy(s, delta);
            out->center.x = out->center.x + on.x;
            out->center.y = out->center.y + on.y;
            out->center.z = out->center.z + on.z;
        }
        out->radius = 0.5f * (b->radius + (dist + a->radius));
    }
}

// Ritter's bounding sphere (Graphics Gems): the six extreme points, the widest pair as the first diameter, then the
// points outside grow it.
int PxSphereFromPoints(NxSphere* out, u32 count, const NxVec3* points) {
    if (points == 0) {
        return 0;
    }
    NxVec3 minX, maxX, minY, maxY, minZ, maxZ;
    minX.x = minY.y = minZ.z = 3.402823466e+38f;
    maxX.x = maxY.y = maxZ.z = NX_MIN_REAL;
    const NxVec3* p = points;
    for (u32 i = 0; i < count; i++) {
        if (p->x < minX.x) {
            minX.x = p->x;
            minX.y = p->y;
            minX.z = p->z;
        }
        if (p->x > maxX.x) {
            maxX.x = p->x;
            maxX.y = p->y;
            maxX.z = p->z;
        }
        if (p->y < minY.y) {
            minY.x = p->x;
            minY.y = p->y;
            minY.z = p->z;
        }
        if (p->y > maxY.y) {
            maxY.x = p->x;
            maxY.y = p->y;
            maxY.z = p->z;
        }
        if (p->z < minZ.z) {
            minZ.x = p->x;
            minZ.y = p->y;
            minZ.z = p->z;
        }
        if (p->z > maxZ.z) {
            maxZ.x = p->x;
            maxZ.y = p->y;
            maxZ.z = p->z;
        }
        p++;
    }
    f32 dx = maxX.x - minX.x;
    f32 dy = maxX.y - minX.y;
    f32 dz = maxX.z - minX.z;
    f32 spanX = dx * dx + dy * dy + dz * dz;
    dx = maxY.x - minY.x;
    dy = maxY.y - minY.y;
    dz = maxY.z - minY.z;
    f32 spanY = dx * dx + dy * dy + dz * dz;
    dx = maxZ.x - minZ.x;
    dy = maxZ.y - minZ.y;
    dz = maxZ.z - minZ.z;
    f32 spanZ = dx * dx + dy * dy + dz * dz;

    NxVec3 lo = minX;
    NxVec3 hi = maxX;
    f32 span = spanX;
    if (spanY > span) {
        span = spanY;
        lo = minY;
        hi = maxY;
    }
    if (spanZ > span) {
        lo = minZ;
        hi = maxZ;
    }
    out->center.x = 0.5f * (lo.x + hi.x);
    out->center.y = 0.5f * (lo.y + hi.y);
    out->center.z = 0.5f * (lo.z + hi.z);
    f32 rx = hi.x - out->center.x;
    f32 ry = hi.y - out->center.y;
    f32 rz = hi.z - out->center.z;
    f32 radiusSq = rx * rx + ry * ry + rz * rz;
    out->radius = PxFastSqrt(radiusSq);
    p = points;
    for (u32 i = 0; i < count; i++) {
        f32 dx = p->x - out->center.x;
        f32 dy = p->y - out->center.y;
        f32 dz = p->z - out->center.z;
        f32 distSq = dx * dx + dy * dy + dz * dz;
        if (distSq > radiusSq) {
            f32 dist = PxFastSqrt(distSq);
            f32 radius = 0.5f * (out->radius + dist);
            out->radius = radius;
            radiusSq = radius * radius;
            f32 rest = dist - radius;
            out->center.x = (radius * out->center.x + rest * p->x) / dist;
            out->center.y = (radius * out->center.y + rest * p->y) / dist;
            out->center.z = (radius * out->center.z + rest * p->z) / dist;
        }
        p++;
    }
    return 1;
}

void PxSphereSetEmpty(NxSphere* self) {
    self->radius = -0.001f;
    self->center.x = self->center.y = self->center.z = 0.0f;
}

void PxSphereFromPoint(NxSphere* self, const NxVec3* center) {
    self->radius = 0.0001f;
    self->center.x = center->x;
    self->center.y = center->y;
    self->center.z = center->z;
}

// The SDK's NxVec3 operator/ reusing its parameter (its other operators: NxVecOps.h)
static inline NxVec3 sphDiv(const NxVec3& v, f32 f) { f = 1.0f / f; return NxVec3(v.x * f, v.y * f, v.z * f); }

// the sphere around the segment from a to b: Capens' MiniBall Sphere(O, A) (a = A - O, o = 0.5 a, radius |o| + epsilon,
// centre O + o) through the SDK helpers above
NxSphere* PxSphereThroughTwoPoints(NxSphere* self, const NxVec3* a, const NxVec3* b) {
    NxVec3 d = nxVecMinus(*b, *a);
    NxVec3 o = nxScaledBy(0.5f, d);
    self->radius = PxFastSqrt(nxMagSq(o)) + 0.0001f;
    self->center = nxVecPlus(*a, o);
    return self;
}

// circumcentre a + (|e2|^2 ((e1 x e2) x e1) + |e1|^2 (e2 x (e1 x e2))) / (2 |e1 x e2|^2): Capens' MiniBall Sphere(O, A, B)
// as the SDK's NxFoundation::Miniball constructor writes it, with the NxVec3 operators; the
// quotient through the member operator/
NxSphere* PxSphereThroughThreePoints(NxSphere* out, const NxVec3* a, const NxVec3* b, const NxVec3* c) {
    NxVec3 e1 = *b - *a;
    NxVec3 e2 = *c - *a;
    f32 denom = 2.0f * nxCross(e1, e2).magnitudeSquared();
    NxVec3 o = (e2.magnitudeSquared() * nxCross(nxCross(e1, e2), e1) + e1.magnitudeSquared() * nxCross(e2, nxCross(e1, e2))) / denom;
    out->radius = o.magnitude() + 0.0001f;
    out->center = *a + o;
    return out;
}

// circumcentre a + (|w|^2 (u x v) + |v|^2 (w x u) + |u|^2 (v x w)) / (2 det(u, v, w)), the terms in the SDK's order;
// u, v, w copied as a matrix for NxMat33::determinant
static inline f32 sphDetM(const NxMat33& m) { return m.m[0][0] * m.m[1][1] * m.m[2][2] + m.m[0][1] * m.m[1][2] * m.m[2][0] + m.m[0][2] * m.m[1][0] * m.m[2][1] - m.m[0][2] * m.m[1][1] * m.m[2][0] - m.m[0][1] * m.m[1][0] * m.m[2][2] - m.m[0][0] * m.m[1][2] * m.m[2][1]; }

NxSphere* PxSphereThroughFourPoints(NxSphere* out, const NxVec3* a, const NxVec3* b, const NxVec3* c, const NxVec3* d) {
    NxVec3 u = nxVecMinus(*b, *a);
    NxVec3 v = nxVecMinus(*c, *a);
    NxVec3 w = nxVecMinus(*d, *a);
    NxMat33 rows;
    rows.m[0][0] = u.x;
    rows.m[0][1] = u.y;
    rows.m[0][2] = u.z;
    rows.m[1][0] = v.x;
    rows.m[1][1] = v.y;
    rows.m[1][2] = v.z;
    rows.m[2][0] = w.x;
    rows.m[2][1] = w.y;
    rows.m[2][2] = w.z;
    f32 denom = 2.0f * sphDetM(rows);
    NxVec3 o = sphDiv(nxVecPlus(nxVecPlus(nxScaledBy(nxMagSq(w), nxCross(u, v)), nxScaledBy(nxMagSq(v), nxCross(w, u))), nxScaledBy(nxMagSq(u), nxCross(v, w))), denom);
    out->radius = 0.0001f + PxFastSqrt(nxMagSq(o));
    out->center = nxVecPlus(*a, o);
    return out;
}

void PxSphereCopy(NxSphere* self, const NxSphere* other) {
    self->radius = other->radius;
    self->center.x = other->center.x;
    self->center.y = other->center.y;
    self->center.z = other->center.z;
}

f32 PxSphereExcessDistanceSq(NxSphere* self, NxVec3* point) {
    f32 dx = point->x - self->center.x;
    f32 dy = point->y - self->center.y;
    f32 dz = point->z - self->center.z;
    return dx * dx + dy * dy + dz * dz - self->radius * self->radius;
}

void PxSmallestSphereRecurse(NxSphere* out, NxVec3** points, u32 count, u32 supportCount) {
    PxSphereSetEmpty(out);
    switch (supportCount) {
    case 0: {
        NxSphere s;
        PxSphereSetEmpty(&s);
        PxSphereCopy(out, &s);
        break;
    }
    case 1: {
        NxSphere s;
        PxSphereFromPoint(&s, points[-1]);
        PxSphereCopy(out, &s);
        break;
    }
    case 2: {
        NxSphere s;
        PxSphereThroughTwoPoints(&s, points[-1], points[-2]);
        PxSphereCopy(out, &s);
        break;
    }
    case 3: {
        NxSphere s;
        PxSphereThroughThreePoints(&s, points[-1], points[-2], points[-3]);
        PxSphereCopy(out, &s);
        break;
    }
    case 4: {
        NxSphere s;
        PxSphereThroughFourPoints(&s, points[-1], points[-2], points[-3], points[-4]);
        PxSphereCopy(out, &s);
        return;
    }
    }
    for (u32 i = 0; i < count; i++) {
        if (PxSphereExcessDistanceSq(out, points[i]) > 0.0f) {
            for (u32 j = i; j > 0; j--) {
                NxVec3* t = points[j];
                points[j] = points[j - 1];
                points[j - 1] = t;
            }
            NxSphere s;
            PxSmallestSphereRecurse(&s, points + 1, i, supportCount + 1);
            PxSphereCopy(out, &s);
        }
    }
}

void PxSmallestSphere(NxSphere* out, NxVec3* points, u32 count) {
    NxVec3** pointers = (NxVec3**)gPxAllocator->malloc(count * 4, 0);
    for (u32 i = 0; i < count; i++) {
        pointers[i] = &points[i];
    }
    PxSmallestSphereRecurse(out, pointers, count, 0);
    if (pointers) {
        gPxAllocator->free(pointers);
    }
}

int computeSphere(NxSphere* out, u32 count, NxVec3* points) {
    if (count == 0 || points == 0) {
        return 0;
    }
    NxSphere a;
    PxSphereFromPoints(&a, count, points);
    NxSphere b;
    PxSphereSetEmpty(&b);
    NxSphere c;
    PxSmallestSphere(&c, points, count);
    if (c.radius > a.radius || c.radius < 0.0f) {
        out->center.x = a.center.x;
        out->center.y = a.center.y;
        out->center.z = a.center.z;
        out->radius = a.radius;
        return 1;
    }
    out->center.x = c.center.x;
    out->center.y = c.center.y;
    out->center.z = c.center.z;
    out->radius = c.radius;
    return 2;
}
// NxMath::abs
static inline double nxFabsD(double x) { return __fabs(x); }
static inline f32 nxFabsF(f32 x) { return (f32)nxFabsD((double)x); }
static inline f32 nxAbs(f32 a) { return nxFabsF(a); }

// the SDK's NxMat33::getColumn(col, v) and NxVec3::dot (operator|)
static inline void bbColumn(const NxMat33& m, int col, NxVec3& v) { v.x = m.m[0][col]; v.y = m.m[1][col]; v.z = m.m[2][col]; }
// oriented boxes (half sizes, centre, rotation of A, then of B; the rotation columns are the axes) overlap: separating
// axis test on the 3 + 3 face axes, and on the 9 edge cross products when testEdgeAxes is set (the SDK's boxBoxIntersect)
bool PxBoxBoxOverlap(const NxVec3* extentsA, const NxVec3* centerA, const NxMat33* rotA, const NxVec3* extentsB, const NxVec3* centerB, const NxMat33* rotB, int testEdgeAxes) {
    f32 ra;
    f32 rb;
    f32 t;
    NxVec3 axisA[3];
    bbColumn(*rotA, 0, axisA[0]);
    bbColumn(*rotA, 1, axisA[1]);
    bbColumn(*rotA, 2, axisA[2]);
    NxVec3 axisB[3];
    bbColumn(*rotB, 0, axisB[0]);
    bbColumn(*rotB, 1, axisB[1]);
    bbColumn(*rotB, 2, axisB[2]);
    NxVec3 v = nxVecMinus(*centerB, *centerA);
    NxVec3 tA(nxDot(v, axisA[0]), nxDot(v, axisA[1]), nxDot(v, axisA[2]));
    f32 R[3][3];
    f32 absR[3][3];
    for (NxU32 i = 0; i < 3; i++) {
        for (NxU32 j = 0; j < 3; j++) {
            R[i][j] = nxDot(axisA[i], axisB[j]);
            absR[i][j] = 0.000001f + nxAbs(R[i][j]);
        }
    }
    for (NxU32 i = 0; i < 3; i++) {
        ra = (*extentsA)[i];
        rb = (*extentsB)[0] * absR[i][0] + (*extentsB)[1] * absR[i][1] + (*extentsB)[2] * absR[i][2];
        t = nxAbs(tA[i]);
        if (t > ra + rb) {
            return false;
        }
    }
    for (NxU32 j = 0; j < 3; j++) {
        ra = (*extentsA)[0] * absR[0][j] + (*extentsA)[1] * absR[1][j] + (*extentsA)[2] * absR[2][j];
        rb = (*extentsB)[j];
        t = nxAbs(tA[0] * R[0][j] + tA[1] * R[1][j] + tA[2] * R[2][j]);
        if (t > ra + rb) {
            return false;
        }
    }
    if (testEdgeAxes) {
        ra = (*extentsA)[1] * absR[2][0] + (*extentsA)[2] * absR[1][0];
        rb = (*extentsB)[1] * absR[0][2] + (*extentsB)[2] * absR[0][1];
        t = nxAbs(tA[2] * R[1][0] - tA[1] * R[2][0]);
        if (t > ra + rb) {
            return false;
        }
        ra = (*extentsA)[1] * absR[2][1] + (*extentsA)[2] * absR[1][1];
        rb = (*extentsB)[0] * absR[0][2] + (*extentsB)[2] * absR[0][0];
        t = nxAbs(tA[2] * R[1][1] - tA[1] * R[2][1]);
        if (t > ra + rb) {
            return false;
        }
        ra = (*extentsA)[1] * absR[2][2] + (*extentsA)[2] * absR[1][2];
        rb = (*extentsB)[0] * absR[0][1] + (*extentsB)[1] * absR[0][0];
        t = nxAbs(tA[2] * R[1][2] - tA[1] * R[2][2]);
        if (t > ra + rb) {
            return false;
        }
        ra = (*extentsA)[0] * absR[2][0] + (*extentsA)[2] * absR[0][0];
        rb = (*extentsB)[1] * absR[1][2] + (*extentsB)[2] * absR[1][1];
        t = nxAbs(tA[0] * R[2][0] - tA[2] * R[0][0]);
        if (t > ra + rb) {
            return false;
        }
        ra = (*extentsA)[0] * absR[2][1] + (*extentsA)[2] * absR[0][1];
        rb = (*extentsB)[0] * absR[1][2] + (*extentsB)[2] * absR[1][0];
        t = nxAbs(tA[0] * R[2][1] - tA[2] * R[0][1]);
        if (t > ra + rb) {
            return false;
        }
        ra = (*extentsA)[0] * absR[2][2] + (*extentsA)[2] * absR[0][2];
        rb = (*extentsB)[0] * absR[1][1] + (*extentsB)[1] * absR[1][0];
        t = nxAbs(tA[0] * R[2][2] - tA[2] * R[0][2]);
        if (t > ra + rb) {
            return false;
        }
        ra = (*extentsA)[0] * absR[1][0] + (*extentsA)[1] * absR[0][0];
        rb = (*extentsB)[1] * absR[2][2] + (*extentsB)[2] * absR[2][1];
        t = nxAbs(tA[1] * R[0][0] - tA[0] * R[1][0]);
        if (t > ra + rb) {
            return false;
        }
        ra = (*extentsA)[0] * absR[1][1] + (*extentsA)[1] * absR[0][1];
        rb = (*extentsB)[0] * absR[2][2] + (*extentsB)[2] * absR[2][0];
        t = nxAbs(tA[1] * R[0][1] - tA[0] * R[1][1]);
        if (t > ra + rb) {
            return false;
        }
        ra = (*extentsA)[0] * absR[1][2] + (*extentsA)[1] * absR[0][2];
        rb = (*extentsB)[0] * absR[2][1] + (*extentsB)[1] * absR[2][0];
        t = nxAbs(tA[1] * R[0][2] - tA[0] * R[1][2]);
        if (t > ra + rb) {
            return false;
        }
    }
    return true;
}

// line through a and b against a plane: *t = distance along (b - a) normalised, *hit the point; a parallel line leaves
// *t alone and hits at a
void PxLinePlaneIntersect(const NxVec3* a, const NxVec3* b, const NxPlane* plane, f32* t, NxVec3* hit) {
    f32 z;
    f32 y;
    NxVec3 dir;
    f32 bY = b->y;
    dir.x = b->x - a->x;
    dir.y = bY - a->y;
    dir.z = b->z - a->z;
    f32 length = PxFastSqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    if (length) {
        f32 inv = 1.0f / length;
        dir.x = dir.x * inv;
        dir.y = dir.y * inv;
        dir.z = dir.z * inv;
    }
    f32 denom = plane->normal.x * dir.x + plane->normal.y * dir.y + plane->normal.z * dir.z;
    if (-0.0000001 < denom && denom < 0.0000001) {
        f32 x = a->x;
        y = a->y;
        z = a->z;
        hit->x = x;
        hit->y = y;
        hit->z = z;
    } else {
        f32 dist = a->x * plane->normal.x + a->y * plane->normal.y + a->z * plane->normal.z;
        f32 s = -(plane->distance + dist) / denom;
        *t = s;
        *hit = nxVecPlus(*a, nxVecScaled(dir, s));
    }
}

// the SDK's NxVec3::normalize (magnitude through NxMath::sqrt)
static inline f32 bsnNormalize(NxVec3& v)
{
    f32 m = PxFastSqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (m) {
        f32 il = 1.0f / m;
        v.x *= il;
        v.y *= il;
        v.z *= il;
    }
    return m;
}

// ray (origin, direction) against a plane (normal, distance): *t along the ray, *hit the point
int rayPlaneIntersect(const NxRay* ray, const NxPlane* plane, f32* t, NxVec3* hit) {
    f32 denom = ray->direction.x * plane->normal.x + ray->direction.y * plane->normal.y + ray->direction.z * plane->normal.z;
    if (-0.0000001 < denom && denom < 0.0000001) {
        return 0;
    }
    f32 dist = ray->origin.x * plane->normal.x + ray->origin.y * plane->normal.y + ray->origin.z * plane->normal.z;
    f32 tt = -(plane->distance + dist) / denom;
    *t = tt;
    *hit = nxVecPlus(ray->origin, nxScaledBy(tt, ray->direction));
    return 1;
}

// ray against a sphere: *t the distance to the first hit (also stored when it lies beyond maxDistance), *hit the point; an origin inside hits at once with *t = 0
// The SDK's parameter order (NxRaySphereIntersect: origin, dir, length, center, radius, hit_time, hit_pos)
bool PxRaySphereIntersect(const NxVec3* rayStart, const NxVec3* rayDir, f32 maxDistance, const NxVec3* sphereCenter, f32 radius, f32* t, NxVec3* hit) {
    NxVec3 offset = nxVecMinus(*sphereCenter, *rayStart);
    f32 comp = nxDot(*rayDir, offset);
    f32 sqrDist = nxDot(offset, offset);
    f32 radiusSq = radius * radius;
    if (sqrDist <= radiusSq) {
        *hit = *rayStart;
        *t = 0.0f;
        return true;
    }
    if (comp <= 0.0f || comp - maxDistance > radius) {
        return false;
    }
    f32 d = radiusSq - (sqrDist - comp * comp);
    if (d < 0.0f) {
        return false;
    }
    *t = comp - (f32)sqrt(d);
    if (*t > maxDistance) {
        return false;
    }
    *hit = nxVecPlus(*rayStart, nxVecScaled(*rayDir, *t));
    return true;
}

// -1e-6, the determinant epsilon (Actor.cpp and OPC_RayCollider compare a determinant with it)
extern const f32 gRayTriMinusEpsilon = -1e-6f;

// ray against a capsule (cylinder with a sphere at each end): up to two distances along the ray in t, returns how many
// (the SDK's rayCapsuleIntersect, after Magic Software's: the axis as kW, the basis kU / kV, a, b, c per hemisphere)
u32 PxRayCapsuleIntersect(const NxVec3* rayStart, const NxVec3* rayDir, const NxCapsule* capsule, f32* t) {
    NxVec3 side0;
    NxVec3 side1;
    NxVec3 axisDir;
    NxVec3 axis;
    capsule->computeDirection(axis);
    axisDir = axis;
    f32 axisLength = bsnNormalize(axisDir);
    if (nxAbs(axisDir.x) >= nxAbs(axisDir.y)) {
        f32 inv = 1.0f / PxFastSqrt(axisDir.x * axisDir.x + axisDir.z * axisDir.z);
        side0.x = -axisDir.z * inv;
        side0.y = 0.0f;
        side0.z = axisDir.x * inv;
    } else {
        f32 inv = 1.0f / (axisDir.y * axisDir.y + axisDir.z * axisDir.z);
        side0.x = 0.0f;
        side0.y = axisDir.z * inv;
        side0.z = -axisDir.y * inv;
    }
    side1 = nxCross(axisDir, side0);
    bsnNormalize(side1);
    NxVec3 localDir(nxDot(side0, *rayDir), nxDot(side1, *rayDir), nxDot(axisDir, *rayDir));
    f32 dirLength = bsnNormalize(localDir);
    f32 scale = 1.0f / dirLength;
    NxVec3 rel = nxVecMinus(*rayStart, capsule->start);
    NxVec3 localOrigin(nxDot(side0, rel), nxDot(side1, rel), nxDot(axisDir, rel));
    f32 radiusSq = capsule->radius * capsule->radius;
    if (nxAbs(localDir.z) >= 0.9999999f || dirLength < 1.1920929e-7f) {
        // along the axisDiff: only the end discs can be hit
        f32 along = rayDir->x * axis.x + rayDir->y * axis.y + rayDir->z * axis.z;
        f32 disc = radiusSq - localOrigin.x * localOrigin.x - localOrigin.y * localOrigin.y;
        if (along < 0.0f && disc >= 0.0f) {
            f32 root = PxFastSqrt(disc);
            t[0] = scale * (localOrigin.z + root);
            t[1] = scale * -(root + (axisLength - localOrigin.z));
            return 2;
        }
        if (along > 0.0f && disc >= 0.0f) {
            f32 root = PxFastSqrt(disc);
            t[0] = scale * -(localOrigin.z + root);
            t[1] = scale * (root + (axisLength - localOrigin.z));
            return 2;
        }
        return 0;
    }
    f32 a = localDir.x * localDir.x + localDir.y * localDir.y;
    f32 b = localOrigin.x * localDir.x + localOrigin.y * localDir.y;
    f32 c = localOrigin.x * localOrigin.x + localOrigin.y * localOrigin.y - radiusSq;
    f32 disc = b * b - a * c;
    if (disc < 0.0f) {
        return 0;
    }
    int count = 0;
    if (disc > 0.0f) {
        f32 root = PxFastSqrt(disc);
        f32 invA = 1.0f / a;
        f32 t0 = invA * (-b - root);
        f32 z0 = t0 * localDir.z + localOrigin.z;
        if (0.0f <= z0 && z0 <= axisLength) {
            t[0] = t0 * scale;
            count = 1;
        }
        f32 t1 = invA * (-b + root);
        f32 z1 = t1 * localDir.z + localOrigin.z;
        if (0.0f <= z1 && z1 <= axisLength) {
            t[count++] = t1 * scale;
        }
        if (count == 2) {
            return 2;
        }
    } else {
        f32 t0 = -b / a;
        f32 z0 = t0 * localDir.z + localOrigin.z;
        if (0.0f <= z0 && z0 <= axisLength) {
            t[0] = t0 * scale;
            return 1;
        }
    }
    // sphere at the start
    b += localOrigin.z * localDir.z;
    c += localOrigin.z * localOrigin.z;
    disc = b * b - c;
    if (disc > 0.0f) {
        f32 root = PxFastSqrt(disc);
        f32 t0 = -b - root;
        f32 z0 = t0 * localDir.z + localOrigin.z;
        if (z0 <= 0.0f) {
            t[count++] = t0 * scale;
            if (count == 2) {
                return 2;
            }
        }
        f32 t1 = -b + root;
        f32 z1 = t1 * localDir.z + localOrigin.z;
        if (z1 <= 0.0f) {
            t[count++] = t1 * scale;
            if (count == 2) {
                return 2;
            }
        }
    } else if (disc == 0.0f) {
        f32 t0 = -b;
        f32 z0 = t0 * localDir.z + localOrigin.z;
        if (z0 <= 0.0f) {
            t[count++] = t0 * scale;
            if (count == 2) {
                return 2;
            }
        }
    }
    // sphere at the end
    b -= localDir.z * axisLength;
    c += axisLength * (axisLength - 2.0f * localOrigin.z);
    disc = b * b - c;
    if (disc > 0.0f) {
        f32 root = PxFastSqrt(disc);
        f32 t0 = -b - root;
        f32 z0 = t0 * localDir.z + localOrigin.z;
        if (z0 >= axisLength) {
            t[count++] = t0 * scale;
            if (count == 2) {
                return 2;
            }
        }
        f32 t1 = -b + root;
        f32 z1 = t1 * localDir.z + localOrigin.z;
        if (z1 >= axisLength) {
            t[count++] = t1 * scale;
            if (count == 2) {
                return 2;
            }
        }
    } else if (disc == 0.0f) {
        f32 t0 = -b;
        f32 z0 = t0 * localDir.z + localOrigin.z;
        if (z0 >= axisLength) {
            t[count++] = t0 * scale;
            if (count == 2) {
                return 2;
            }
        }
    }
    return count;
}

// angle at `vertex` of the triangle `tri` (three vertex indices): atan2(|a x b|, a . b) of the two edges leaving it
// (ICE's Angle)
f32 PxTriangleCornerAngle(const NxVec3* vertices, const u32* tri, u32 vertex) {
    int a = 0;
    int b = 0;
    if (vertex == tri[0]) {
        a = 2;
        b = 1;
    } else if (vertex == tri[1]) {
        a = 2;
        b = 0;
    } else if (vertex == tri[2]) {
        a = 0;
        b = 1;
    }
    NxVec3 ea = nxVecMinus(vertices[tri[a]], vertices[vertex]);
    NxVec3 eb = nxVecMinus(vertices[tri[b]], vertices[vertex]);
    f32 cosine = nxDot(ea, eb);
    NxVec3 cross;
    nxCrossInto(cross, ea, eb);
    f32 sine = PxFastSqrt(nxMagSq(cross));
    return (f32)atan2(sine, cosine);
}

// The SDK's NxVec3 operators and normalize (magnitude through NxMath::sqrt)
static inline void bsnAddTo(NxVec3& a, const NxVec3& b) { a.x += b.x; a.y += b.y; a.z += b.z; }

// vertex normals of an indexed triangle mesh: each face normal (from the 32- or 16-bit indices; neither: vertices 0, 1, 2) added to its
// three vertices weighted by the corner angle, then normalised; flipWinding swaps the last two indices of each face. Returns 0 on bad input.
// The 32-bit indices as the SDK's NxU32; the second loop steps a second counter updated after i.
// The face normal as (v2 - v0) ^ (v1 - v0) then normalize(), += normal * angle per corner.
int PxBuildSmoothNormals(u32 faceCount, u32 vertexCount, const NxVec3* vertices, const NxU32* indices32, const u16* indices16, NxVec3* vertexNormals, int flipWinding) {
    if (!vertices || !vertexNormals || !faceCount || !vertexCount) {
        return 0;
    }
    NxVec3* faceNormals = (NxVec3*)gPxAllocator->malloc(faceCount * sizeof(NxVec3), 0);
    if (!faceNormals) {
        return 0;
    }
    const NxU32 c = flipWinding != 0;
    NxU32 i;
    for (i = 0; i < faceCount; i++) {
        const NxU32 ref0 = indices32 ? indices32[i * 3 + 0] : indices16 ? indices16[i * 3 + 0] : 0;
        const NxU32 ref1 = indices32 ? indices32[i * 3 + 1 + c] : indices16 ? indices16[i * 3 + 1 + c] : 1;
        const NxU32 ref2 = indices32 ? indices32[i * 3 + 2 - c] : indices16 ? indices16[i * 3 + 2 - c] : 2;
        faceNormals[i] = nxCross(nxVecMinus(vertices[ref2], vertices[ref0]), nxVecMinus(vertices[ref1], vertices[ref0]));
        bsnNormalize(faceNormals[i]);
    }
    memset(vertexNormals, 0, vertexCount * sizeof(NxVec3));
    NxU32 face;
    for (i = 0, face = 0; i < faceCount; i++, face++) {
        u32 ref[3];
        ref[0] = indices32 ? indices32[face * 3 + 0] : indices16 ? indices16[face * 3 + 0] : 0;
        ref[1] = indices32 ? indices32[face * 3 + 1] : indices16 ? indices16[face * 3 + 1] : 1;
        ref[2] = indices32 ? indices32[face * 3 + 2] : indices16 ? indices16[face * 3 + 2] : 2;
        bsnAddTo(vertexNormals[ref[0]], nxVecScaled(faceNormals[face], PxTriangleCornerAngle(vertices, ref, ref[0])));
        bsnAddTo(vertexNormals[ref[1]], nxVecScaled(faceNormals[face], PxTriangleCornerAngle(vertices, ref, ref[1])));
        bsnAddTo(vertexNormals[ref[2]], nxVecScaled(faceNormals[face], PxTriangleCornerAngle(vertices, ref, ref[2])));
    }

    for (i = 0; i < vertexCount; i++) {
        bsnNormalize(vertexNormals[i]);
    }
    if (faceNormals) {
        gPxAllocator->free(faceNormals);
    }
    return 1;
}

// the bounds (min, max) of count points
void computeBounds(NxVec3* lower, NxVec3* upper, int count, NxVec3* points) {
    if (count == 0 || points == 0) {
        return;
    }
    upper->x = NX_MIN_REAL;
    upper->y = NX_MIN_REAL;
    upper->z = NX_MIN_REAL;
    lower->x = 3.402823466e+38f;
    lower->y = 3.402823466e+38f;
    lower->z = 3.402823466e+38f;
    for (int i = 0; i != count; i++) {
        if (points->x > upper->x) upper->x = points->x;
        if (points->x < lower->x) lower->x = points->x;
        if (points->y > upper->y) upper->y = points->y;
        if (points->y < lower->y) lower->y = points->y;
        if (points->z > upper->z) upper->z = points->z;
        if (points->z < lower->z) lower->z = points->z;
        points++;
    }
}

// two unit vectors perpendicular to a normal and to each other (the SDK's NxNormalToTangents: t1.set, t2 = n x t1 by
// components, then both normalised)
void PxNormalToTangents(const NxVec3* normal, NxVec3* tangent0, NxVec3* tangent1) {
    if (nxAbs(normal->z) > 0.7071067811865476) {
        f32 a = normal->y * normal->y + normal->z * normal->z;
        f32 k = 1.0f / PxFastSqrt(a);
        tangent0->set(0.0f, -normal->z * k, normal->y * k);
        tangent1->set(a * k, -normal->x * tangent0->z, normal->x * tangent0->y);
    } else {
        f32 a = normal->x * normal->x + normal->y * normal->y;
        f32 k = 1.0f / PxFastSqrt(a);
        tangent0->set(-normal->y * k, normal->x * k, 0.0f);
        tangent1->set(-normal->z * tangent0->y, normal->z * tangent0->x, a * k);
    }
    f32 length = PxFastSqrt(tangent0->x * tangent0->x + tangent0->y * tangent0->y + tangent0->z * tangent0->z);
    if (length) {
        f32 inv = 1.0f / length;
        tangent0->x = tangent0->x * inv;
        tangent0->y = tangent0->y * inv;
        tangent0->z = tangent0->z * inv;
    }
    length = PxFastSqrt(tangent1->x * tangent1->x + tangent1->y * tangent1->y + tangent1->z * tangent1->z);
    if (length) {
        f32 inv = 1.0f / length;
        tangent1->x = tangent1->x * inv;
        tangent1->y = tangent1->y * inv;
        tangent1->z = tangent1->z * inv;
    }
}

// one plane rotation of the pair (g, h): g' = c g - s h, h' = s g + c h
static inline void PxJacobiRotate(double* g, double* h, double c, double s) {
    double x = *g;
    double y = *h;
    *g = x * c - y * s;
    *h = x * s + y * c;
}

// cyclic Jacobi method on the symmetric n x n matrix a (doubles by rows, the upper triangle is read): rotates each
// off-diagonal pair to zero until the off-diagonal squares sum below 1e-12 of their start sum plus half the diagonal
// squares; a's diagonal then holds the eigenvalues, the rows of v the eigenvectors. Returns 0 after 100 sweeps.
int PxJacobiEigen(int n, double* a, double* v) {
    double diagonal;
    double offDiagonal;
    diagonal = offDiagonal = 0.0;
    int i, j;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            v[i * n + j] = 0.0;
        }
        v[i * n + i] = 1.0;
        diagonal += a[i * n + i] * a[i * n + i];
        for (j = i + 1; j < n; j++) {
            offDiagonal += a[i * n + j] * a[i * n + j];
        }
    }
    double threshold = (double)1e-6f * 1e-6f * (diagonal / 2.0 + offDiagonal);
    for (int sweep = 0; sweep < 100; sweep++) {
        double sum = 0.0;
        for (int p = 0; p < n - 1; p++) {
            for (int q = p + 1; q < n; q++) {
                sum += a[p * n + q] * a[p * n + q];
            }
        }
        if (sum < threshold) {
            return 1;
        }
        for (int p = 0; p < n - 1; p++) {
            for (int q = p + 1; q < n; q++) {
                double magnitude = __fabs(a[p * n + q]);
                if (magnitude < 1e-20f) {
                    continue;
                }
                double t = (a[q * n + q] - a[p * n + p]) / (2.0 * a[p * n + q]);
                if (t >= 0.0) {
                    t = 1.0 / (t + sqrt(t * t + 1.0));
                } else {
                    t = 1.0 / (t - sqrt(t * t + 1.0));
                }
                double s;
                double c = 1.0 / sqrt(t * t + 1.0);
                s = t * c;
                double shift = t * a[p * n + q];
                a[p * n + p] -= shift;
                a[q * n + q] += shift;
                a[p * n + q] = 0.0;
                for (int j = 0; j < p; j++) {
                    PxJacobiRotate(&a[j * n + p], &a[j * n + q], c, s);
                }
                for (int j = p + 1; j < q; j++) {
                    PxJacobiRotate(&a[p * n + j], &a[j * n + q], c, s);
                }
                for (int j = q + 1; j < n; j++) {
                    PxJacobiRotate(&a[p * n + j], &a[q * n + j], c, s);
                }
                for (int j = 0; j < n; j++) {
                    PxJacobiRotate(&v[p * n + j], &v[q * n + j], c, s);
                }
            }
        }
    }
    return 0;
}

// eigenvalues and eigenvectors (the columns of eigenvectors) of the symmetric matrix m by PxJacobiEigen; on no
// convergence eigenvalues = (1, 1, 1) and eigenvectors is left alone
bool diagonalizeInertiaTensor(const NxMat33* m, NxVec3* eigenvalues, NxMat33* eigenvectors) {
    double a[3][3];
    double v[3][3];
    f32 m22, m12, m02, m21, m11, m01, m20, m10, m00;
    m00 = m->m[0][0];
    m10 = m->m[1][0];
    m20 = m->m[2][0];
    m01 = m->m[0][1];
    m11 = m->m[1][1];
    m21 = m->m[2][1];
    m02 = m->m[0][2];
    m12 = m->m[1][2];
    m22 = m->m[2][2];
    a[0][0] = m00;
    a[0][1] = m10;
    a[0][2] = m20;
    a[1][0] = m01;
    a[1][1] = m11;
    a[1][2] = m21;
    a[2][0] = m02;
    a[2][1] = m12;
    a[2][2] = m22;
    if (PxJacobiEigen(3, &a[0][0], &v[0][0]) == 0) {
        eigenvalues->x = 1.0f;
        eigenvalues->y = 1.0f;
        eigenvalues->z = 1.0f;
        return false;
    }
    f32 x, y, z;
    z = a[2][2];
    y = a[1][1];
    x = a[0][0];
    eigenvalues->x = x;
    eigenvalues->y = y;
    eigenvalues->z = z;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            eigenvectors->m[i][j] = v[j][i];
        }
    }
    return true;
}

// the rotation taking the unit vector src onto the unit vector dst; nearly parallel or opposite vectors take two
// reflections through the coordinate axis least aligned with src
// Moller-Hughes fromToRotation
void PxMat33FromToRotation(const NxVec3* src, const NxVec3* dst, NxMat33* out) {
    NxVec3 axis;
    nxCrossInto(axis, *src, *dst);
    f32 e = nxDot(*src, *dst);
    f32 f = (e >= 0.0f) ? e : -e;
    if (f > 1.0 - 1e-6f) {
        NxVec3 u;
        NxVec3 v;
        f32 x[3];
        x[0] = (src->x > 0.0) ? src->x : -src->x;
        x[1] = (src->y > 0.0) ? src->y : -src->y;
        x[2] = (src->z > 0.0) ? src->z : -src->z;
        if (x[0] < x[1]) {
            if (x[0] < x[2]) {
                x[0] = 1.0f;
                x[1] = x[2] = 0.0f;
            } else {
                x[2] = 1.0f;
                x[0] = x[1] = 0.0f;
            }
        } else {
            if (x[1] < x[2]) {
                x[1] = 1.0f;
                x[0] = x[2] = 0.0f;
            } else {
                x[2] = 1.0f;
                x[0] = x[1] = 0.0f;
            }
        }
        u[0] = x[0] - (*src)[0];
        u[1] = x[1] - (*src)[1];
        u[2] = x[2] - (*src)[2];
        v[0] = x[0] - (*dst)[0];
        v[1] = x[1] - (*dst)[1];
        v[2] = x[2] - (*dst)[2];
        f32 c1 = 2.0f / nxDot(u, u);
        f32 c2 = 2.0f / nxDot(v, v);
        f32 c3 = c1 * c2 * nxDot(u, v);
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                out->m[i][j] = -c1 * u[i] * u[j] - c2 * v[i] * v[j] + c3 * v[i] * u[j];
            }
            out->m[i][i] += 1.0;
        }
    } else {
        f32 h = 1.0f / (1.0f + e);
        f32 hx = h * axis.x;
        f32 hz = h * axis.z;
        f32 hxy = hx * axis.y;
        f32 hxz = hx * axis.z;
        f32 hyz = hz * axis.y;
        out->m[0][0] = e + hx * axis.x;
        out->m[0][1] = hxy - axis.z;
        out->m[0][2] = hxz + axis.y;
        out->m[1][0] = hxy + axis.z;
        out->m[1][1] = e + h * axis.y * yOf(axis);
        out->m[1][2] = hyz - axis.x;
        out->m[2][0] = hxz - axis.y;
        out->m[2][1] = hyz + axis.x;
        out->m[2][2] = e + hz * axis.z;
    }
}

// CRC-32 of size bytes: start value 0, no final inversion
u32 crc32__12NxFoundationFPCvUi(u8* data, u32 size) {
    u32 crc = 0;
    while (size-- != 0) {
        crc = (crc >> 8) ^ gCrc32Table[*data++ ^ (crc & 0xFF)];
    }
    return crc;
}

// out = m * diag(d) * transpose(m), symmetric: the SDK's transformInertiaTensor:
// the diagonal first, then the three mirrored pairs
void transformInertiaTensor(const NxVec3* d, const NxMat33* m, NxMat33* out) {
    const f32 axx = d->x * m->m[0][0], axy = d->x * m->m[1][0], axz = d->x * m->m[2][0];
    const f32 byx = d->y * m->m[0][1], byy = d->y * m->m[1][1], byz = d->y * m->m[2][1];
    const f32 czx = d->z * m->m[0][2], czy = d->z * m->m[1][2], czz = d->z * m->m[2][2];

    out->m[0][0] = axx * m->m[0][0] + byx * m->m[0][1] + czx * m->m[0][2];
    out->m[1][1] = axy * m->m[1][0] + byy * m->m[1][1] + czy * m->m[1][2];
    out->m[2][2] = axz * m->m[2][0] + byz * m->m[2][1] + czz * m->m[2][2];
    out->m[0][1] = out->m[1][0] = axx * m->m[1][0] + byx * m->m[1][1] + czx * m->m[1][2];
    out->m[0][2] = out->m[2][0] = axx * m->m[2][0] + byx * m->m[2][1] + czx * m->m[2][2];
    out->m[1][2] = out->m[2][1] = axy * m->m[2][0] + byy * m->m[2][1] + czy * m->m[2][2];
}

// the SDK's unary minus (NxVec3::operator-() const)
static inline NxVec3 negated(const NxVec3& v) {
    return NxVec3(-v.x, -v.y, -v.z);
}

// the SDK's NxVec3::cross
static inline void crossOf(NxVec3& n, const NxVec3& left, const NxVec3& right) {
    f32 a = (left.y * right.z) - (left.z * right.y);
    f32 b = (left.z * right.x) - (left.x * right.z);
    f32 c = (left.x * right.y) - (left.y * right.x);
    n.x = a;
    n.y = b;
    n.z = c;
}

// separating-axis test of the triangle (corner0, corner1, corner2) against the box boxCenter +- halfSize: the box
// axes, the triangle's plane, then the nine edge x axis cross products (Opcode's triBoxOverlap in NxVec3 form).
// True when no axis separates them.
bool PxTriangleBoxOverlap(const NxVec3* corner0, const NxVec3* corner1, const NxVec3* corner2, const NxVec3* boxCenter, const NxVec3* halfSize) {
    NxVec3 t0;
    NxVec3 t1;
    NxVec3 t2;
    NxVec3 e0;
    NxVec3 e1;
    NxVec3 normal;
    NxVec3 vmin;
    NxVec3 vmax;
    NxVec3 e2;
    f32 fez;
    f32 min;
    f32 max;
    f32 swap;
    f32 rad;
    f32 fex;
    f32 fey;
    const f32* h = &halfSize->x;

    t0.x = corner0->x - boxCenter->x;
    t1.x = corner1->x - boxCenter->x;
    t2.x = corner2->x - boxCenter->x;
    min = max = t0.x;
    if (t1.x < min) min = t1.x;
    if (t1.x > max) max = t1.x;
    if (t2.x < min) min = t2.x;
    if (t2.x > max) max = t2.x;
    if (min > halfSize->x || max < -halfSize->x) return false;

    t0.y = corner0->y - boxCenter->y;
    t1.y = corner1->y - boxCenter->y;
    t2.y = corner2->y - boxCenter->y;
    min = max = t0.y;
    if (t1.y < min) min = t1.y;
    if (t1.y > max) max = t1.y;
    if (t2.y < min) min = t2.y;
    if (t2.y > max) max = t2.y;
    if (min > halfSize->y || max < -halfSize->y) return false;

    t0.z = corner0->z - boxCenter->z;
    t1.z = corner1->z - boxCenter->z;
    t2.z = corner2->z - boxCenter->z;
    min = max = t0.z;
    if (t1.z < min) min = t1.z;
    if (t1.z > max) max = t1.z;
    if (t2.z < min) min = t2.z;
    if (t2.z > max) max = t2.z;
    if (min > halfSize->z || max < -halfSize->z) return false;

    e0.subtract(t1, t0);
    e1.subtract(t2, t1);
    crossOf(normal, e0, e1);
    f32 d = negated(normal).dot(t0);
    const NxVec3& planeNormal = normal;
    for (int q = 0; q < 3; q++) {
        if (planeNormal[q] > 0.0f) {
            vmin[q] = -(*halfSize)[q];
            vmax[q] = (*halfSize)[q];
        } else {
            vmin[q] = (*halfSize)[q];
            vmax[q] = -(*halfSize)[q];
        }
    }
    if (normal.dot(vmin) + d > 0.0f) return false;
    if (normal.dot(vmax) + d < 0.0f) return false;

    fey = nxAbs(e0.y);
    fez = nxAbs(e0.z);
    min = e0.z * t0.y - e0.y * t0.z;
    max = e0.z * t2.y - e0.y * t2.z;
    if (min > max) {
        swap = max;
        max = min;
        min = swap;
    }
    rad = fez * halfSize->y + fey * halfSize->z;
    if (min > rad || max < -rad) return false;
    fex = nxAbs(e0.x);
    min = e0.x * t0.z - e0.z * t0.x;
    max = e0.x * t2.z - e0.z * t2.x;
    if (min > max) {
        swap = max;
        max = min;
        min = swap;
    }
    rad = fez * halfSize->x + fex * halfSize->z;
    if (min > rad || max < -rad) return false;
    min = e0.y * t1.x - e0.x * t1.y;
    max = e0.y * t2.x - e0.x * t2.y;
    if (min > max) {
        swap = max;
        max = min;
        min = swap;
    }
    rad = fey * halfSize->x + fex * halfSize->y;
    if (min > rad || max < -rad) return false;

    fey = nxAbs(e1.y);
    fez = nxAbs(e1.z);
    min = e1.z * t0.y - e1.y * t0.z;
    max = e1.z * t2.y - e1.y * t2.z;
    if (min > max) {
        swap = max;
        max = min;
        min = swap;
    }
    rad = fez * halfSize->y + fey * halfSize->z;
    if (min > rad || max < -rad) return false;
    fex = nxAbs(e1.x);
    min = e1.x * t0.z - e1.z * t0.x;
    max = e1.x * t2.z - e1.z * t2.x;
    if (min > max) {
        swap = max;
        max = min;
        min = swap;
    }
    rad = fez * halfSize->x + fex * halfSize->z;
    if (min > rad || max < -rad) return false;
    min = e1.y * t0.x - e1.x * t0.y;
    max = e1.y * t1.x - e1.x * t1.y;
    if (min > max) {
        swap = max;
        max = min;
        min = swap;
    }
    rad = fey * halfSize->x + fex * halfSize->y;
    if (min > rad || max < -rad) return false;

    e2.subtract(*corner0, *corner2);
    fey = nxAbs(e2.y);
    fez = nxAbs(e2.z);
    min = e2.z * t0.y - e2.y * t0.z;
    max = e2.z * t1.y - e2.y * t1.z;
    if (min > max) {
        swap = max;
        max = min;
        min = swap;
    }
    rad = fez * halfSize->y + fey * halfSize->z;
    if (min > rad || max < -rad) return false;
    fex = nxAbs(e2.x);
    min = e2.x * t0.z - e2.z * t0.x;
    max = e2.x * t1.z - e2.z * t1.x;
    if (min > max) {
        swap = max;
        max = min;
        min = swap;
    }
    rad = fez * halfSize->x + fex * halfSize->z;
    if (min > rad || max < -rad) return false;
    min = e2.y * t1.x - e2.x * t1.y;
    max = e2.y * t2.x - e2.x * t2.y;
    if (min > max) {
        swap = max;
        max = min;
        min = swap;
    }
    rad = fey * halfSize->x + fex * halfSize->y;
    if (min > rad || max < -rad) return false;
    return true;
}
} // extern "C"
