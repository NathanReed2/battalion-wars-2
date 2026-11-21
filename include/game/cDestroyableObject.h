// Reflected class: a placed object with shared data
// (sDestroyBase) that can be damaged, linked to a neighbour and used as cover.
#ifndef GAME_CDESTROYABLEOBJECT_H
#define GAME_CDESTROYABLEOBJECT_H

#include "game/cScriptable.h"
#include "game/sGroundColour.h"
#include "game/cDistanceFade.h"
#include "game/cMassInterface.h"
#include "game/cDestroyableMaterial.h"
#include "game/sCoverSlot.h"
#include "game/sUnitBox.h"
#include "game/cEffectHandle.h"

struct sVector4;

class cMatrix4x4;

class sDestroyBase;
struct cObjectCreateArgs;
class cNetObject;
class cKeptDecal;
class cPathObjectPoolEntry;
template <class T> class cPoolPartEntry;
class cNodeHierarchy;
class cTequilaEffect;
class cPhysicsObject;
class cTypeList;

// The bases after cScriptable: cDestroyableMaterial (the damage interface sProbeMaterial) and
// cMassInterface (getMass).
class cDestroyableObject : public cScriptable, public cDestroyableMaterial, public cMassInterface {
public:
    REFLECT_DECLARE(cDestroyableObject)

    cDestroyableObject();
    virtual ~cDestroyableObject();

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;                    // sDestroyBase

    // Overrides of the primary chain, in vtable order
    virtual void onPropertyChanged(const cFxString&, int);
    virtual void onLevelLoaded();
    virtual void onLevelStart();
    virtual sProbeMaterial* getMaterial();                          // also sProbeMaterial's getMaterial
    virtual int decaysWhenDead();
    virtual bool isCrushableBy(cPhysicsObject*);
    virtual void draw();
    virtual int onUpdate();
    virtual int getDrawKey();
    virtual int getUpdateKey();
    virtual void vanish();
    virtual u8* getGroundLightColour();
    virtual int blocksPathfinding();
    virtual void refreshPathBlocking();

    // New virtuals, in vtable order. An override of a function that only a secondary base declares is one too.
    virtual bool isIndestructible();                                          // cRenderableInterface's
    virtual bool isLowObstacle();
    virtual cMassInterface* getMassBase();
    virtual int takeDamage(f32, cObject*, int, int, f32*);          // sProbeMaterial's
    virtual void updateFade();
    virtual f32 getMass();                                          // cMassInterface's
    virtual const u32* getDamageTypes(int);                         // sProbeMaterial's
    virtual const f32* getDamageFactors(int);
    virtual f32 getDefaultDamageFactor(int);
    virtual u16 getMaxHealth();
    virtual u32 getNumLeftBehindCollisionNodes();
    virtual cNodeHierarchy* getDeadModel();
    virtual cTequilaEffect* getTakingDamageEffect();                // cDestroyableMaterial's
    virtual cTequilaEffect* getDrowningEffect();
    virtual cTequilaEffect* getTakingHealingEffect();
    virtual s8 getSurface();                                        // cDestroyableMaterial's

    void updateLinkedObjects();
    void initFromShape();
    s8 buildCoverSlots(bool);                                       // (detachNodes)
    bool isCoverUsedBy(const cNetObject*);                          // (unit)
    bool findCoverFacing(f32, const sVector4*, const sVector4*, u8*, f32*);    // (range, position, target, slotOut, distance)
    bool findCoverBehind(const sVector4*, u8*, f32*);               // (position, slotOut, value)
    bool isCoverSlotReserved(u8);                                   // (slot)
    bool reserveCoverSlot(u8, void*);                               // (slot, by)
    void releaseCoverSlot(u8, void*);                               // (slot, by)
    bool isCoverSlotTaken(u8);                                      // (slot)
    bool isCoverSlotOccupiedBy(u8, const cNetObject*);              // (slot, unit)

    // the non-virtual members
    bool alignToLinkObject(cDestroyableObject*);                    // (other): snaps this next to its link neighbour
    void setFadeDistances(f32, f32);                                // (bias, maximum)
    void addBlockedSides(u8);
    int computeChainBounds();                                       // 1 if an object of the chain is in state 3, 2 if one has no ground object, else 0
    f32 probeGround();                                              // sets mGroundHeight / mpGroundObject from a ray down through the model's box

    void copyGroundLight(cDestroyableObject*);                      // (the linked object)
    void setGroundLight(f32, f32, const u8*);                       // (factor, saturation, colour)
    void updateLinkChain();                                         // (state 3)
    void updateDying();                                             // (state 1)
    void updateDead();                                              // (state 2)
    void updateDecal(u8);                                           // (100: drop the decal)
    bool placeOnGround();

    cDestroyableObject* mpChainHead;     // stores the first object of the link chain in every object of the chain
    sUnitBounds mBounds;              // (-1, -1, -1)..(1, 1, 1) from the inline constructor; stores the chain's ground box through sUnitBox::operator=
    sDestroyBase* mpShape;               // reflected as mBase; the shape record destroyableGetShape returns
    cKeptDecal* mpDecal;                       // a decal that fades with the camera distance; released by the destructor
    sGroundColour mColour;               // kColourByteGrey at first; sets the colour of the ground under the object
    u8 pad_E4[0x4];
    cDistanceFade mDistanceFade;                // embedded object: constructor, destructor
  f32 mInitialY;                      // copy of the y position
  s16 mDamagedThreshold;              // half of mHealth
  s16 mHealth;
  s32 mStickToFloor;                  // reflected, eBoolean; 1
  cDestroyableObject* NextLinkObject; // reflected; sets its mpPrevLink to this
  cDestroyableObject* mpPrevLink;
  u8 pad_114[0x4];
  sVector4 LinkOffset;                // reflected; gOrigin in the constructor
  u8 mBlockedSides;                   // bits 1, 2, 4, 8
  u32 mPickFlags;                     // reflected as mInstanceFlags; bit 0: can be picked, bit 0x80000: invulnerable
  u8 mState;                          // 0 alive, 1 dying, 2 dead, 3 waits for its link chain, 4 needs initFromShape (the constructor's), 5 builds its cover slots, 6 waits
  f32 mGroundHeight;                  // -1.0; set from the ground probe
  void* mpGroundObject;               // the probe's hit (gContactHitNode)
  u16 mIndex;                         // slot in the object table gDestroyableObjectsById; the network id
  u32 mLoopSoundHandle;                        // handle made by soundPlay
  u8 pad_144[0x4];
  sCoverSlot mCoverSlots[4];
  u8 mNumCoverSlots;                  // set from sDestroyBase::mCoverPointBase
  f32 mCameraDistance;                        // 1.0; the larger of 1.0 and the camera distance (while the object has cover slots)
  cPathObjectPoolEntry* mpPathObject;             // 8-byte object (vptr, this)
  cPoolPartEntry<cDestroyableObject>* mpPoolEntry;             // 8-byte object made by the constructor
  cEffectHandle mArmyEffect;                // started by destroyableStartArmyEffect, stopped by destroyableStopArmyEffect
  u8 mbSkipUpdate;
  u8 pad_221[0x7];
};

// Free functions of cDestroyableObject that other units call; destroyableObjectOccupyCoverSlot /
// destroyableObjectVacateCoverSlot are declared in net/cCoverObject.h
extern "C" {
void destroyableResetIndexTable();
sDestroyBase* destroyableGetShape(cDestroyableObject*);     // (returns mpShape; the physics code reaches it through a cPhysicsObject*)
u32 destroyableGetPickFlags(cDestroyableObject*);           // (returns mPickFlags)
void destroyableKillByIndex(u16);                           // (net id)
void destroyableKill(cDestroyableObject*, int);             // (object, tell the other machines)
void destroyableSetInvulnerable(cDestroyableObject*, bool);
void destroyableStartArmyEffect(cDestroyableObject*, int);  // (object, army)
void destroyableStopArmyEffect(cDestroyableObject*);
void matrixCopyByFloats(cMatrix4x4* copy, const cMatrix4x4* source);
sVector4 vectorNegate3(const sVector4& v);
f32 mathMax(f32 a, f32 b);
int modelInstanceStartAnimation();  // slot 8 of the base (cDestroyableObject)
}

#endif
