// What the ground probe (cGroundProbe) reaches through a cWorldObject: its material, its collision body
// and, for a cDestroyableObject, its shape (sDestroyBase).
#ifndef GAME_NET_SPROBE_H
#define GAME_NET_SPROBE_H

#include "game/cReflect.h"
#include "game/sProbeMaterial.h"

struct sProbeQuery;
struct sU8Color;
struct sVector4;
struct sMatrix;

// Collision body of the object.
class sProbeBody : public cReflect {
public:
    virtual void writeEntityProperties(); virtual void onLevelLoaded(); virtual void onLevelStart(); virtual void writeObjectProperties(); virtual void getMaterial(); virtual void getDamageSource(); virtual void getTransformBody(); virtual void getBody(); virtual void getPhysicsObject(); virtual void getContactHandler(); virtual void getRenderable(); virtual void getRenderableBase(); virtual void getHitTestInterface(); virtual void getCameraData(); virtual void getVelocityInterface(); virtual void isTankCrushable(); virtual void decaysWhenDead(); virtual void isCrushableBy(); virtual void isRadarFlashing(); virtual void hitTestBaseOffset(); virtual void hitTestBaseTypeInfo(); virtual void hitTestGetInterface(); virtual void hitTestTouchesSphere(); virtual void hitTestHitsSegment(); virtual void hitTestReachesCylinder(); virtual void hitTestExtraQuery(); virtual void renderableBaseOffset(); virtual void renderableBaseTypeInfo(); virtual void renderableDraw(); virtual void renderableSetModel(); virtual void renderableGetDrawKey(); virtual void renderableGetReachModel(); virtual void renderableGetModel(); virtual void renderableGetId(); virtual void renderableTestFlag(); virtual void renderableDrawsReflection(); virtual void updatableBaseOffset(); virtual void updatableBaseTypeInfo(); virtual void updatableOnUpdate(); virtual void updatableOnIdle(); virtual void updatableGetUpdateKey(); virtual void msgQueueBaseOffset(); virtual void msgQueueBaseTypeInfo(); virtual void msgQueueDestroy(); virtual void msgQueueGetClassId(); virtual void msgQueueGetOwner(); virtual void writeWorldObjectProperties(); virtual void getId(); virtual void getRenderableInterface(); virtual void getReachModel(); virtual void getModel(); virtual void setModel(); virtual void draw(); virtual void setPolynodeDisplayListCommand(); virtual void onUpdate(); virtual void getDrawKey(); virtual void getUpdateKey(); virtual void clearHiddenFlags(); virtual void isHiddenFlagSet(); virtual void getLifeState(); virtual void getModelRadius(); virtual void getLodLevel(); virtual void getDistanceToId(); virtual void getDistanceToObject(); virtual void getDistanceToPoint(); virtual void getDistanceToPoint3(); virtual void getDistanceXZToPoint(); virtual void getDistanceXZToPoint2D(); virtual void getDistanceSqToId(); virtual void getDistanceSqToObject(); virtual void getDistanceSqToPoint(); virtual void getDistanceSqToPoint3(); virtual void getDistanceSqXZToPoint(); virtual void getDistanceSqXZToPoint2D(); virtual void alignToGround(); virtual void onAlignedToGround();
    virtual void applyExplosionLight(const sU8Color* colour, const sVector4* centre, u8 frames, f32 radius, f32 distanceSq);   // an explosion lights the object; cWorldObject's own does nothing
    virtual void isLineClearTo();
    virtual f32 rayDistance(sProbeQuery* query);
    virtual void setPlacement(const sMatrix* placement); virtual void getModelCentre(); virtual void getAimPoint(); virtual void getBoundingRadius(); virtual void reachesCylinder(); virtual void touchesSphere(); virtual void hitsSegment(); virtual void vanish(); virtual void saveCheckpoint(); virtual void restoreCheckpoint();
    virtual const u8* getColour();          // four bytes

  u8 pad_14[0x30 - 0x14];
  f32 mTransform[4][4];        // row 3 is the position
};

#endif
