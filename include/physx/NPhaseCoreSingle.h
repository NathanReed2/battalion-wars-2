// NPhaseCoreSingle: the single-threaded implementation of NPhaseCore. The pair list's head is a sentinel
// pair that points at itself.
#ifndef PHYSX_NPHASECORESINGLE_H
#define PHYSX_NPHASECORESINGLE_H

#include "physx/NPhaseCore.h"
#include "physx/SIP.h"
#include "physx/TriggerPairs.h"

// An element of the core's VRD pair array: the two shapes' words and the type
struct sPxVRDPairEntry {
  u32 mpTriggerShape;
  u32 mpOtherShape;
  s32 mStatus;
};

class NPhaseCoreSingle : public NPhaseCore {
public:
    NPhaseCoreSingle(void*);  // the scene
    static void* operator new(unsigned long size, int type) { return gPxAllocator->malloc(size, type); } // the scene's constructor makes it
    static void operator delete(void* block) { gPxAllocator->free(block); }
    virtual ~NPhaseCoreSingle();
    virtual ShapeInstancePair2* insertPair(Shape& shape0, Shape& shape1);
    virtual void beginNarrowPhase();
    virtual void narrowPhase();
    virtual void beginCCDPhase();
    virtual void doCCDMotions();
    virtual void callContactCallbacks(NxUserContactReport* report, IceCore::Container& stream);
    virtual void processGroupToAxisConstraints(AxisConstraintPool& pool, Body* group, f32 a, f32 b);
    virtual void purgeShapePairs(NPhasePairCallback callback, void* userData, Shape* shape);
    virtual void purgeAllPairs(NPhasePairCallback callback, void* userData);
    virtual void purgeObsoletePairs(NPhasePairCallback callback, void* userData);
    virtual void updateTriggerCallbackBuffer(void* buffer);
    virtual void purgeTriggerPair(Shape* shape);
    virtual void visualize(NxU32 flags, NxFoundation::DebugRenderable& renderable);
    virtual void getVRDData(NvVRDReporter* reporter);
    virtual void addTriggerData(NxArray<sPxTriggerDataPair>* pairs);
    virtual void flushTouchBuff();

  TriggerPairs mTriggerPairs;    // the pair lists
  NxArray<sPxVRDPairEntry, PxArrayKujuAllocator> mVRDPairs;  // VRD pairs, appended by the near phase
  u32 mbInNarrowPhase;    // zeroed
  u32 mbInCCDPhase;    // zeroed
  u32 mPairCount;    // zeroed
  ShapeInstancePair2 mPairListHead;    // the pair list's sentinel: shapes and pool 0, flags -1, next / prev itself, its cache built with (0, 0)
  u32 mTouchBuff[32];    // the array NPhaseCore::mpTouchBuff points at (capacity 0x20)
  SIPPoolManager mSIPPoolManager;    // passed on by the core's shape pair functions
};

#endif
