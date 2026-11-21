#ifndef GAME_COBJECT_H
#define GAME_COBJECT_H

#include "game/cEntity.h"
class cTypeList;

class sProbeMaterial;
class sProbeBody;
class sDamageSource;
class cPhysicsObject;
class cHitTestInterface;
class cRenderableInterface;
class cUnitPartB4;

// The base of every game object: the flags and the virtuals the ground probe and the
// renderer ask every object.
class cObject : public cEntity {
public:
    REFLECT_DECLARE(cObject)
    REFLECT_DECLARE_SUPER(cObject)
    cObject() { mFlags = 0x30000; }
    virtual ~cObject();
    virtual sProbeMaterial* getMaterial();
    virtual sDamageSource* getDamageSource() { return 0; }
    virtual sProbeBody* getTransformBody();                   // cWorldObject's returns this
    virtual sProbeBody* getBody();                  // cWorldObject's returns this
    virtual int getMassComponent() { return 0; }
    virtual int getContactInterface() { return 0; }
    virtual cRenderableInterface* getRenderable();                 // cWorldObject's returns its renderable base
    virtual cRenderableInterface* getRenderableBase();
    virtual cHitTestInterface* getHitTestInterface();                 // cWorldObject's returns its hit-test base
    virtual cUnitPartB4* getCameraData() { return 0; }                  // cBuildingImp's returns its camera data
    virtual void* getVelocityInterface() { return 0; }
    virtual int isTankCrushable();                           // cWorldObject's tests the model's shape flag 0x01000000
    virtual int decaysWhenDead() { return 0; }
    virtual bool isCrushableBy(cPhysicsObject*) { return false; }
    virtual int isRadarFlashing() { return (mFlags & 0x40) != 0; }                           // radar blip

    static cTypeList sBaseTypes;

  u32 mFlags;                  // 0x30000 at construction; 0x40 radar flash blip
};

// cObject's free functions
extern "C" {
cObject* objectFindLiveById(const s32*);
bool objectIsLive(cObject*);  // mFlags 0x900000 clear
}

#endif
