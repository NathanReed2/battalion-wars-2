// Surface probe: a request filled in by the world query.
#ifndef GAME_CGROUNDPROBE_H
#define GAME_CGROUNDPROBE_H

#include "game/cObjectId.h"
#include "game/cProbeHit.h"

class cDestroyableObject;

struct cProbeHit;

class cWorldObject;

// Normal source behind mpOwner.
struct sProbeOwner {
  u8 pad_00[0x28];
  sVector4 mNormal;
};

// What the world query's callback writes for the nearest hit: the probe's hit members as one record.
struct sProbeResult {
  sVector4 mEnd;
  cObjectId mObjectId;
  f32 mScale;
  u8 mFlag;                    // callback tests it before checking the hit's flags
  u8 pad_19[3];
  sProbeOwner* mpOwner;
  s8 mSurface;
};

class cGroundProbe {
public:
    // Starts at the origin pointing down, with no hit object.
    cGroundProbe() : mHit(15, cProbeHit::kWholeCopy), mObjectId(gNoObject[0]) {
        clearEnd();
        mObjectId = gNoObject[0];
        mScale = 1.0f;
        mFlag = 0;
        mpOwner = 0;
        mSurface = -1;
        psCopyVec4Pairs(mStart, &gOrigin);
        mStart.y = -1.0f;
        psCopyVec4(&mAim, &gAxisY);
    }
    // The same; resetEnd places mEnd.
    enum IdFirst { kIdFirst };
    cGroundProbe(IdFirst) : mHit(15, cProbeHit::kWholeCopy), mObjectId(gNoObject[0]) {
        resetEnd();
        mObjectId = gNoObject[0];
        mScale = 1.0f;
        mFlag = 0;
        mpOwner = 0;
        mSurface = -1;
        psCopyVec4Pairs(mStart, &gOrigin);
        mStart.y = -1.0f;
        psCopyVec4(&mAim, &gAxisY);
    }
    // mEnd at the origin, y -1
    void clearEnd() {
        sVector4* end = &mEnd;
        psCopyVec4(end, &gOrigin);
        end->y = -1.0f;
    }
    void resetEnd() {
        sVector4* end = &mEnd;
        psCutPad(end);
        psCopyVec4(end, &gOrigin);
        end->y = -1.0f;
    }
    // A probe left for groundProbeConstruct to construct.
    enum OutOfLine { kOutOfLine };
    cGroundProbe(OutOfLine) : mHit(cProbeHit::kUnset) {}
    f32 trace(cWorldObject* skip);          // skip is the object to ignore, callers pass 0
    f32 castRay(cWorldObject*, f32);        // (skip, radius)
    // the copy, member by member (the padding not copied)
    cGroundProbe(const cGroundProbe& other);

  sVector4 mStart;
  sVector4 mAim;
  cProbeHit mHit;
  sVector4 mEnd;
  s32 mObjectId;
  f32 mScale;
  u8 mFlag;
  u8 pad_69[3];
  sProbeOwner* mpOwner;
  s8 mSurface;
  u8 pad_74[4];
};

typedef char cGroundProbe_size_check[sizeof(cGroundProbe) == 0x78 ? 1 : -1];

// The constructor out of line. The large
// functions that call it (cameraSetPlacement, aimComputePoint, aimUpdateDecalAndReticule, ...) build their probe in a
// sGroundProbeSpace through it.
extern "C" void groundProbeConstruct(cGroundProbe* probe);

// Room for a cGroundProbe that groundProbeConstruct constructs.
struct sGroundProbeSpace {
    u32 mWords[sizeof(cGroundProbe) / 4];
    cGroundProbe* construct() {
        cGroundProbe* probe = reinterpret_cast<cGroundProbe*>(this);
        groundProbeConstruct(probe);
        return probe;
    }
    // the probe itself
    cGroundProbe& probe() {
        return *reinterpret_cast<cGroundProbe*>(this);
    }
};

f32 getTerrainHeight(cProbeHit* hit, f32 x, f32 z);

cDestroyableObject* pickEntity(void* query);

#endif
