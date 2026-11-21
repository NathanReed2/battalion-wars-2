// Reflected class: the building unit; abstract. Bases: cUnitCarrier and cBuildingRig.
#ifndef GAME_CBUILDINGIMP_H
#define GAME_CBUILDINGIMP_H

#include "game/cUnitCarrier.h"
#include "game/cObjectIdRef.h"
#include "game/sVector4Ret.h"
#include "game/cBuildingImpBase.h"
#include "game/cBuildingRig.h"

class cObjectCreateArgs;
class cBuildingImp;
class cUnitHolder;

class cBuildingImp : public cUnitCarrier, public cBuildingRig {
public:
    cBuildingImp();
    virtual ~cBuildingImp();

    // overrides of cUnitCarrier's virtuals (and of the ones it inherits)
    virtual void onPropertyChanged(const cFxString& name, int index);
    virtual void onLevelLoaded();
    virtual cUnitPartB4* getCameraData();                                  // the cUnitPartB4 base (null-checked)
    virtual void* getVelocityInterface();
    virtual void draw();
    virtual void setPolynodeDisplayListCommand(int);
    virtual int onUpdate();
    virtual int getAimPoint(sVector4* position, cAttachedWeapon*, int);
    virtual u8* getGroundLightColour();
    virtual int blocksPathfinding();
    virtual void refreshPathBlocking();
    virtual cSeatList* getSeats();
    virtual cUnitBase* getInfo();
    virtual void avoidApproachingUnit(cUnit* other);
    virtual u32 getTypeFlags();
    virtual u32 getTouchShapeMask();
    virtual int getTargetClassMask();
    virtual f32 getHeading();
    virtual f32 getPitch();
    virtual cNodeHierarchy* getModelResource();
    virtual void reduceHealth(int amount, cUnit* attacker);
    virtual void onDamaged(f32 damage, cReflect* attacker, int type);
    virtual sVector4Ret getBodyCentre();
    virtual void postPhysicsUpdate();
    virtual void onPlayerLeaving();
    virtual void onPlayerEntered();
    virtual cObjectIdRef unloadSeat(u8 seat, const sVector3* position, f32 unused, u8 send);
    virtual cSeatBase** getSeatData();
    virtual void onKilled(cUnit* unit, int, int);
    virtual void setScriptedFlag(int);
    virtual int updateDying();
    virtual void updateDead();
    virtual int getMovementState(int);
    virtual f32 getRetargetTime();
    virtual f32 getSightRange();
    virtual f32 getSightCone();
    virtual int getUnitCategory();
    virtual void teleport(cUnit*, sVector3*, f32, int);
    virtual bool canTransferControl();
    virtual cUnitHolder* getUnitHolder();                                 // (returns mpUnitHolder; defined in cInteractionState)
    virtual void onModelSet();
    virtual void onTouchObject(cUnit* other, sVector4* hitSphere);
    virtual void onAddToWorld();
    virtual void onRemoveFromWorld();
    virtual void getSpawnPlacement(sVector4* matrix);
    virtual cUnitCarrierBase* getCarrierBase();
    virtual int isCatchingFire();
    virtual void releaseUnseatedPlayer();

    REFLECT_DECLARE(cBuildingImp)
    REFLECT_DECLARE_SUPER(cBuildingImp)

    static cTypeList sBaseTypes;

    // new virtuals
    virtual void* getPartB8();
    virtual cBuildingImpBase* getBase() const;                      // (cUnit)
    virtual cNodeHierarchy* getDeadModel();
    virtual cTequilaEffect* getTakingDamageEffect();
    virtual cTequilaEffect* getDrowningEffect();
    virtual cTequilaEffect* getTakingHealingEffect();
    virtual s8 getSurface();
    virtual const u32* getDamageTypes(int);
    virtual const f32* getDamageFactors(int);
    virtual f32 getDefaultDamageFactor(int);
    virtual u16 getMaxHealth();
    virtual f32 getMass();                                          // 0.0f: a building does not move
    virtual sVector4Copy* getCamPos();
    virtual sVector4Copy* getCamLookPos();
    virtual sVector4Copy* getCamPos2();
    virtual sVector4Copy* getCamLookPos2();
    virtual sVector4Copy* getCamFocusOffset() const;
    virtual sVector4Copy* getPivotOffset();
    virtual cUnit* getAimTargetUnit();

    void cleanup();
    void updateAnimation();
    void resetState();
    void probeColour();
    void applyChanges();
    int updateBuilding();

  // the cBuildingRig base
  u8 pad_5BC[4];
  cUnitHolder* mpUnitHolder;                               // getUnitHolder returns it
  u32 mLoopSoundHandle;                                        // a handle (soundPlay's result)
  cUnit* mPassenger[10];                              // registered "mPassenger"
  u8 mColour[4];
  u8 mbFireAnimPlaying;
  u8 pad_5F5[3];
  u32 mLockToSurface;                                 // eBoolean, registered "mLockToSurface"
#if BUILD_VERSION < BW2_EU   // the vector after it is 8-aligned: EU's bigger cUnit needs no pad here
  u8 pad_5FC[4];
#endif
  sVector4Copy mNavalGuardOffset;                     // registered "mNavalGuardOffset"
};

#endif
