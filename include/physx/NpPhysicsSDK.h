// NpPhysicsSDK: the physics-SDK implementation. Layout: the interface, NxInterfaceStats, then the members;
// size 0x30. The constructor also stores the object in a global.
#ifndef PHYSX_NPPHYSICSSDK_H
#define PHYSX_NPPHYSICSSDK_H

#include "physx/NxPhysicsSDKInterface.h"
#include "physx/NxInterfaceStats.h"
#include "physx/NxArray.h"
#include "physx/SceneMembers.h"

class NxScene;   // scene interface
class PhysicsSDK;
typedef PhysicsSDK NvPhysicsSDK;   // core physics SDK (PhysicsSDK.h)
class NxFoundationSDK;   // foundation interface (NxFoundationSDK.h)

class NpPhysicsSDK : public NxPhysicsSDKInterface, public NxInterfaceStats {
public:
    NpPhysicsSDK(void*);
    static void* operator new(unsigned long, int);   // defined inline in the source
    static void operator delete(void*);   // defined inline in the source
    virtual ~NpPhysicsSDK();
    virtual void release();
    virtual bool setParameter(int, f32);
    virtual f32 getParameter(int);
    virtual NxScene* createScene(const NxSceneDesc*);
    virtual void releaseScene(NxScene*);
    virtual u32 getNbScenes() const;
    virtual NxScene* getScene(u32);
    virtual NxHeightFieldInterface* createHeightField(const NxHeightFieldDesc*);
    virtual void releaseHeightField(NxHeightFieldInterface*);
    virtual u32 getInternalVersion(u32*, u32*, u32*) const;
    virtual NxInterfaceStats* getInterface();
    virtual u32 getHWVersion();
    virtual NxFoundationSDK* getFoundationSDK();

    // secondary group: NxInterfaceStats::getVersionNumber / getInterfaceType (its own inline copies),
    // thunk; then the own method
    virtual int getHeapSize(u32*, u32*);   // override of NxInterfaceStats::getHeapSize: both outputs 0, returns 0

    u32 getNbScenesFast() const { return mScenes.size(); }   // inline

  NxArray<NxScene*> mScenes;    // the scenes
  NxArray<NxHeightFieldInterface*> mHeightFields;    // zeroed; the height fields
  NxMutex mMutex; // constructed / destroyed with the SDK
  u8 pad_29[3];
  NvPhysicsSDK* mCoreSDK;    // the core SDK (the setParameter / getParameter target)
};

#endif
