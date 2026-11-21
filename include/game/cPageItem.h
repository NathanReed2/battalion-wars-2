// The items of a page (units): only the virtuals and members cUnitGroupSelector and cPageManager
// use are declared with their signatures; the others, named after cUnit's virtuals at the same index, are void.
#ifndef GAME_CPAGEITEM_H
#define GAME_CPAGEITEM_H

#include "game/cEntity.h"

struct sPageItemInfo {
  u8 pad_000[0x1AC];
    void* mUnitSprite;
};

class cPageItem : public cEntity {
public:
    virtual void writeObjectProperties();
    virtual void getMaterial();
    virtual void getDamageSource();
    virtual void getTransformBody();
    virtual void getBody();
    virtual void getMassComponent();
    virtual void getContactInterface();
    virtual void getRenderable();
    virtual void getRenderableBase();
    virtual void getHitTestInterface();
    virtual void getCameraData();
    virtual void getVelocityInterface();
    virtual void isTankCrushable();
    virtual void decaysWhenDead();
    virtual void isCrushableBy();
    virtual void isRadarFlashing();
    virtual void hitTestTableOffset();
    virtual void hitTestTypeInfo();
    virtual void hitTestGetInterface();
    virtual void hitTestTouchesSphere();
    virtual void hitTestHitsSegment();
    virtual void hitTestReachesCylinder();
    virtual void hitTestGetFlags();
    virtual void renderableTableOffset();
    virtual void renderableTypeInfo();
    virtual void renderableDraw();
    virtual void renderableSetModel();
    virtual void renderableGetDrawKey();
    virtual void renderableGetReachModel();
    virtual void renderableGetModel();
    virtual void renderableGetId();
    virtual void renderableUsesSpecialRender();
    virtual void renderableDrawsReflection();
    virtual void updatableTableOffset();
    virtual void updatableTypeInfo();
    virtual void updatableOnUpdate();
    virtual void updatableLateUpdate();
    virtual void updatableGetUpdateKey();
    virtual void msgQueueTableOffset();
    virtual void msgQueueTypeInfo();
    virtual void msgQueueDestroy();
    virtual void msgQueueGetClassId();
    virtual void msgQueueGetOwner();
    virtual void writeWorldObjectProperties();
    virtual void getId();
    virtual void findRenderable();
    virtual void getReachModel();
    virtual void getModel();
    virtual void setModel();
    virtual void draw();
    virtual void setPolynodeDisplayListCommand();
    virtual void onUpdate();
    virtual void getDrawKey();
    virtual void getUpdateKey();
    virtual void clearChangedFlags();
    virtual void hasChanged();
    virtual void getLifeState();
    virtual void getModelRadius();
    virtual void getLodLevel();
    virtual void getDistanceToId();
    virtual void getDistanceToObject();
    virtual void getDistanceToPoint();
    virtual void getDistanceToPoint3();
    virtual void getDistanceXZToPoint();
    virtual void getDistanceXZToPoint2D();
    virtual void getDistanceSqToId();
    virtual void getDistanceSqToObject();
    virtual void getDistanceSqToPoint();
    virtual void getDistanceSqToPoint3();
    virtual void getDistanceSqXZToPoint();
    virtual void getDistanceSqXZToPoint2D();
    virtual void alignToGround();
    virtual void updateLighting();
    virtual void applyExplosionLight();
    virtual void isLineClearTo();
    virtual void getRayHitHeight();
    virtual void setPlacement();
    virtual void getModelCentre();
    virtual void getAimPoint();
    virtual void getBoundingRadius();
    virtual void reachesCylinder();
    virtual void touchesSphere();
    virtual void hitsSegment();
    virtual void vanish();
    virtual void saveCheckpoint();
    virtual void restoreCheckpoint();
    virtual void getGroundLightColour();
    virtual void blocksPathfinding();
    virtual void refreshWorldObject();
    virtual void drawsReflection();
    virtual void writeScriptableProperties();
    virtual void materialTableOffset();
    virtual void materialTypeInfo();
    virtual void materialGetMaterial();
    virtual void materialGetHealthPercent();
    virtual void materialSetHealthPercent();
    virtual void materialGetMaxHealth();
    virtual void materialGetHealth();
    virtual void materialAddHealth();
    virtual void materialSetFullHealth();
    virtual void materialIsOnFire();
    virtual void materialGetDamageTypes();
    virtual void materialGetDamageFactors();
    virtual void materialGetDefaultDamageFactor();
    virtual void materialTakeDamage();
    virtual void materialScaleDamage();
    virtual void materialGetFlags();
    virtual void materialSetFlags();
    virtual void materialClearFlags();
    virtual void materialGetDeadModel();
    virtual void materialSetFirstFlag();
    virtual void materialSetNetFlag();
    virtual void materialHasNetFlag();
    virtual void materialHasSecondFlag();
    virtual void materialSetDamagedFlag();
    virtual void materialTakeDamagedFlag();
    virtual void materialSetThirdFlag();
    virtual void materialHasThirdFlag();
    virtual void materialSetFourthFlag();
    virtual void materialHasFourthFlag();
    virtual void materialGetSurface();
    virtual void materialGetHealthFraction();
    virtual void materialGetDamageFraction();
    virtual void materialGetNumLeftBehindCollisionNodes();
    virtual void materialGetDamageTypeFactor();
    virtual void materialUpdateEffects();
    virtual void materialAttachTaggedEffects();
    virtual void materialRefreshEffects();
    virtual void materialGetTakingDamageEffect();
    virtual void materialGetDrowningEffect();
    virtual void materialGetTakingHealingEffect();
    virtual void velocityTableOffset();
    virtual void velocityTypeInfo();
    virtual void velocityGetVelocity();
    virtual void cameraTableOffset();
    virtual void cameraTypeInfo();
    virtual void cameraGetCamPos();
    virtual void cameraGetCamLookPos();
    virtual void cameraGetCamPos2();
    virtual void cameraGetCamLookPos2();
    virtual void cameraGetFocusOffset();
    virtual void cameraGetPivotOffset();
    virtual void massTableOffset();
    virtual void massTypeInfo();
    virtual void massGetMass();
    virtual void writeUnitProperties();
    virtual void getMoveController();
    virtual void getNavigationController();
    virtual void getSeats();
    virtual void getVehicleSeats();
    virtual void getAnimationStateMachine();
    virtual void getSpecialState();
    virtual sPageItemInfo* getInfo();                                   // the object stored in the binding
    virtual u32 getUnitSortKey();                                              // the sort key
    virtual void canApplyMovement();
    virtual void canAvoidUnits();
    virtual void getFollowDistance();
    virtual void getExtraRadius();
    virtual void applyBlast();
    virtual void receiveImpulse();
    virtual void applyRamForce();
    virtual void avoidApproachingUnit();
    virtual void getTypeFlags();
    virtual void getTouchShapeMask();
    virtual void getVelocity();
    virtual void getUnitIcon();
    virtual s8 getGroupType();                                               // the item's id, the key of the cursor slots

    u8 pad_0[0x2E0 - sizeof(cEntity)];
  s32 mContainerId;                                       // what carries the unit (cUnit::mContainerId); gNoObject when nothing
  u8 pad_2E4[4];
  u8 mFlags2E8;                                           // bit 0: carried; bits 0-2 == 1: skipped by the page sources
  u8 pad_2E9[0x340 - 0x2E9];
  s32 mArmy;                                              // compared with a player's army (cUnit::mOwnerArmy)
  u8 pad_344[4];
  f32 mPlayerDistanceSq;                                            // the page sources' tie-break
};

#endif
