// The physics SDK interface (NxPhysicsSDK): 14 members, the primary part of the implementation's table.
// One static object implements it.
#ifndef PHYSX_NXPHYSICSSDKINTERFACE_H
#define PHYSX_NXPHYSICSSDKINTERFACE_H

#include "physx/px_types.h"

class NxScene;            // scene interface (NxScene.h)
class NxHeightFieldInterface;   // height-field interface
class NxInterfaceStats;            // the statistics interface
class NxFoundationSDK;            // foundation interface
class NxSceneDesc;           // scene descriptor
class NxHeightFieldDesc;           // height-field descriptor

class NxPhysicsSDKInterface {
public:
    virtual ~NxPhysicsSDKInterface() {}   // defined by the implementation
    virtual void release() = 0;
    virtual bool setParameter(int, f32) = 0;   // false for an unknown parameter
    virtual f32 getParameter(int) = 0;
    virtual NxScene* createScene(const NxSceneDesc*) = 0;   // constructs an NpScene
    virtual void releaseScene(NxScene*) = 0;   // reports a double deletion
    virtual u32 getNbScenes() const = 0;   // the scenes' count
    virtual NxScene* getScene(u32) = 0;   // a scene by index
    virtual NxHeightFieldInterface* createHeightField(const NxHeightFieldDesc*) = 0;   // constructs an NpHeightField
    virtual void releaseHeightField(NxHeightFieldInterface*) = 0;   // reports a double deletion
    virtual u32 getInternalVersion(u32*, u32*, u32*) const = 0;   // 4, 2, 0; returns 0xF1
    virtual NxInterfaceStats* getInterface() = 0;   // the statistics interface
    virtual u32 getHWVersion() = 0;   // 0
    virtual NxFoundationSDK* getFoundationSDK() = 0;   // the foundation object
};

#endif
