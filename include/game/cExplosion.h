// A live explosion made from an sExplodeBase (a pool element of gExplosionPoolList).
    // Bases: the pool item, the world object and the damage source.
#ifndef GAME_CEXPLOSION_H
#define GAME_CEXPLOSION_H

#include "game/cIncidental.h"
#include "game/sDamageSource.h"
#include "game/sPointLight.h"
#include "game/cEffectHandle.h"
#include "game/cObjectId.h"

struct cModelNode;
struct cObjectId;
class cTaggedEffectBase;
class cWorldObject;
struct sTreeNode;
struct sU8Color;
struct sVector4;

class sExplodeBase;
class cAnimatedModel;
class cKeptDecal;

    // An object id that starts as gNoObject
struct sNoObjectId {
    sNoObjectId() {
        mValue = gNoObject[0];
    }
  u32 mValue;
};

struct sContactNode;
struct sMatrix;

extern cClassDescriptor sClass__10cExplosion;                   // cExplosion's descriptor

class cExplosion : public cPoolItem, public sIncidentalPoolWord, public cWorldObject, public sDamageSource {
public:
    // placed by a matrix
    cExplosion(const sExplodeBase* def, const sMatrix* matrix, cWorldObject* owner, u32 flags, const cObjectId* id, int extraIndex, int scale, f32 value);
    // placed at a position
    cExplosion(const sExplodeBase* def, const sVector4* position, cWorldObject* owner, u32 flags, const cObjectId* id, int extraIndex, int scale, f32 value);

    void removeJoints(cAnimatedModel* model, sContactNode* parent, bool all);
    void removeJointsBelow(cAnimatedModel* model, int depth);
    void shatterJoints(cAnimatedModel* model, sContactNode* parent, void* query);
    void setUp(const sExplodeBase* def, cWorldObject* owner, u32 flags, int extraIndex, int scale, f32 value);
    sExplodeBase* chooseNextExplosionType();

    virtual ~cExplosion();
    virtual void acceptVisitor(cPoolVisitor* visitor);          // accept(visitor) hands the visitor the world object
    virtual bool isKindOf(const cClassDescriptor* descriptor) const;    // descriptor, else cWorldObject's
    virtual sDamageSource* getDamageSource();                    // the damage source base, null-tested
    virtual u8 getLifeState();                                // mExplosionState
    virtual int isPersistent();                              // returns 0
    virtual int onUpdate();                               // the update
    virtual void draw();                              // empty
    virtual void getPosition(sVector4* out);            // copies mDamagePosition to *out
    virtual f32 getDamageFactor(int armed, const u32* damageTypes, const f32* damageFactors, int count, f32 defaultFactor);
    virtual u32 hasDamageType(int what);

  // sDamageSource base (vptr only)
  // sDamageSource::mSourceId: the constructors' id argument; compares the pool's elements by it
  const sExplodeBase* mpDef;                     // stores its argument; / scale mMaxBlastRadius / mMinBlastRadius by mScale and mRadiusFactor
  f32 mGroundHeight;                      // objectProbeTerrainHeight under the explosion, compared with mPosition.y less the min blast radius
  f32 mScale;                              // 1.0, then times gExplosionScale
  f32 mBlastRadius;
  f32 mFlashAlpha;
  f32 mFlashAlphaStep;
  f32 mWaveAlpha;
    u8 pad_B0[0x4];
    cKeptDecal* mpGroundGlowDecal;                          // when set and it belongs to this explosion, it is released and cleared
    sNoObjectId mOwnerId;                    // the owner's id
    sContactNode* mpDetachedJoint;                    // a joint of the owner's model that comes off as one piece
    sContactNode* mpDetachedJointParent;                    // 0; unlinked from its children
    f32 mExtraExplosionTimer;
    u8 mExtraExplosionIndex;                               // the constructors' sixth argument
    u8 mExplosionState;                               // 0; getLifeState returns it
    u8 pad_CA[0x6];
    f32 mNextExplosionTimer;                              // the constructors' float argument
    u8 pad_D4[0x4];
    sVector4 mNextPosition;               // the owner's matrix row 3, where the next and extra explosions start (explosionSpawnAtPosition)
    u8 pad_E8[0x4];
    f32 mDamageScale;                              // gExplosionScale
    u8 pad_F0[0xF8 - 0xF0];
    sPointLight mLight;                      // set up from the definition
  u32 mLightFramesLeft;                            // from the definition
  f32 mDamageFactor;                            // 1.0; getDamageFactor returns it
  f32 mRadiusFactor;                      // 1.0; times mScale and mpDef's blast radius
  u8 pad_164[0x4];
  sNoObjectId mHitObjects[16];
  u32 mHitObjectCount;
  cEffectHandle mHandle;                  // inline constructor / destructor
  f32 mDamageRatio;                           // the scale argument's second or third word, else 1
  u32 mpTarget;                            // 0; the shot's target object
  u32 mpWeapon;
  sVector4 mDamagePosition;               // the constructors' position (the matrix's position row); getPosition reads it
};

extern "C" cExplosion* __dt__10cExplosionFv(cExplosion* self, int deleteFlag);    // the destructor with the delete flag

extern "C" {
cExplosion* explosionSpawnAtPosition(const sExplodeBase* def, const sVector4* position, cWorldObject* owner, u32 flags, const cObjectId* id, int extraIndex, int scale, f32 value);
f32 explosionGetDamageFactor(cExplosion* self);
f32 explosionGetMaxBlastRadius(cExplosion* self);
f32 explosionGetMinBlastRadius(cExplosion* self);
void explosionAttachTaggedEffect(cExplosion*, cWorldObject*, cModelNode*, cTaggedEffectBase*);
void explosionCreateGroundGlow(cExplosion* self, const sU8Color* colour, f32 size);
void explosionSetBlastOwner(cExplosion* self, const sNoObjectId* owner);
void explosionSetDamagePosition(cExplosion* self, const sVector4* position);  // cExplosion
void explosionSetTarget(cExplosion* self, u32 value);  // cExplosion: value into +0x1B8
void explosionShakeCameras(cExplosion* self);
void jointDetachLeafAsDebris(sTreeNode* treeNode, sTreeNode* treeParent, void* data);
int explosionChainDamageDelay(cWorldObject* object, f32* delay);  // nonzero when it gives a time in *out
void explosionSetDiffuseColour(sU8Color* __restrict colour);  // takes the explosions' diffuse colour
cWorldObject* explosionSpawn(const sExplodeBase* def, const sMatrix* matrix, cWorldObject* owner, int flags, const cObjectId* id, int extraIndex, int scale, f32 value);
}

#endif
