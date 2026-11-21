// NPhaseCore: the near phase core's abstract base (its only implementation is NPhaseCoreSingle).
#ifndef PHYSX_NPHASECORE_H
#define PHYSX_NPHASECORE_H

#include "physx/NxArray.h"
#include "physx/px_types.h"
#include "physx/SceneMembers.h"

#include "physx/NPhaseContext.h"

extern "C" u32 PxTlsAllocSlot();                  // FPU: a new thread-local slot
extern "C" bool PxTlsFreeSlot(int n);             // FPU: the slot released

class Shape;
class Body;
class NxUserContactReport;
class NvVRDReporter;
class AxisConstraintPool;
struct ShapeInstancePair2;
struct sPxTriggerDataPair;
namespace IceCore { class Container; }
namespace NxFoundation { class DebugRenderable; }

typedef void (*NPhasePairCallback)(ShapeInstancePair2* pair, void* userData);

// NPhaseCore: the near phase interface with its common data (the touch buffer, the thread-local slot and the
// thread contexts); the destructor releases them.
class NPhaseCore {
public:
    NPhaseCore(void* owner)
        : mpTouchBuff(0)
        , mTouchBuffCount(0)
        , mTouchBuffCapacity(0)
        , mScene((u32)owner)
    {
        mBufferSize = 0;
        mTlsSlot = PxTlsAllocSlot();
    }
    // the thread contexts deleted, the thread-local slot released, then the members
    virtual ~NPhaseCore()
    {
        for (u32 i = 0; i < mContexts.size(); i++) {
            if (mContexts[i]) {
                delete mContexts[i];
                mContexts[i] = 0;
            }
        }
        clear(mContexts);
        PxTlsFreeSlot(mTlsSlot);
        mTlsSlot = 0xFFFFFFFF;
    }
    virtual ShapeInstancePair2* insertPair(Shape& shape0, Shape& shape1) = 0;
    virtual void beginNarrowPhase() = 0;
    virtual void narrowPhase() = 0;
    virtual void beginCCDPhase() = 0;
    virtual void doCCDMotions() = 0;
    virtual void callContactCallbacks(NxUserContactReport* report, IceCore::Container& stream) = 0;
    virtual void processGroupToAxisConstraints(AxisConstraintPool& pool, Body* group, f32 a, f32 b) = 0;
    virtual void purgeShapePairs(NPhasePairCallback callback, void* userData, Shape* shape) = 0;
    virtual void purgeAllPairs(NPhasePairCallback callback, void* userData) = 0;
    virtual void purgeObsoletePairs(NPhasePairCallback callback, void* userData) = 0;
    virtual void updateTriggerCallbackBuffer(void* buffer) = 0;
    virtual void purgeTriggerPair(Shape* shape) = 0;
    virtual void visualize(NxU32 flags, NxFoundation::DebugRenderable& renderable) = 0;         // empty
    virtual void getVRDData(NvVRDReporter* reporter) = 0;
    virtual void addTriggerData(NxArray<sPxTriggerDataPair>* pairs) = 0;
    virtual void flushTouchBuff() = 0;

  u32 mpTouchBuff;    // array data, inside the object
  u32 mTouchBuffCount;    // its count
  u32 mTouchBuffCapacity;    // its capacity, 0x20
  u32 mTlsSlot;    // the thread-local slot; -1 when released
  NxMutex mContextLock;        // the thread contexts' lock
  u8 pad_15[3];
  NxArray<NPhaseContext*, PxArrayKujuAllocator> mContexts;    // the thread contexts
  u32 mBufferSize;
  u32 mScene;    // the scene
};

#endif
