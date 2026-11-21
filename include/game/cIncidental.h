// A live piece of debris made from a cIncidentalBase definition.
    // It falls under gravity, tumbles, bounces / shatters on the ground, fades out and trails or starts effects.
#ifndef GAME_CINCIDENTAL_H
#define GAME_CINCIDENTAL_H

#include "game/cPoolItem.h"
#include "game/cWorldObject.h"
#include "game/cVelocityInterface.h"
#include "game/cIncidentalBase.h"
#include "game/net/cEffectEmitter.h"
#include "game/sVector4.h"
#include "game/sVector3.h"

class cNodeHierarchy;
struct cModelNode;

    // The word after the pool item's vptr.
struct sIncidentalPoolWord {
    u32 mWord;
};

    // Bases: the pool item, a word, the world object and the
    // velocity interface.
class cIncidental : public cPoolItem, public sIncidentalPoolWord, public cWorldObject, public cVelocityInterface {
public:
    // a piece placed by a matrix
    cIncidental(const cIncidentalBase* def, const sVector4* matrix, u32 flags, u8 trail);
    // a piece taken from a node of another model
    cIncidental(const cIncidentalBase* def, const cModelNode* node, u32 flags, u8 trail);
    // a piece around a model that already exists
    cIncidental(const cIncidentalBase* def, cAnimatedModel* model, const sVector4* matrix, u32 flags, u8 trail);

    virtual ~cIncidental();
    virtual void acceptVisitor(cPoolVisitor* visitor);  // (cFixedPoolLists)
    virtual void* getVelocityInterface();                     // the velocity interface
    virtual u8 getLifeState();                        // the state
    virtual int onUpdate();                       // the per-frame update; 0 once the piece is gone
    virtual void draw();                      // draws the model
    virtual const sVector4* getVelocity();

    void pickRandomModel();
    void init(const cIncidentalBase* def, u32 flags);

    // out-of-line accessors, called only by onUpdate
    const cIncidentalBase* getBase();
    bool isFlagsB8Bit2();                       // bit 2 of mFlagsB8
    u8 getFlagsB8();
    void addFlagsB8(int flags);                 // |= flags

  // cVelocityInterface base
  const cIncidentalBase* mpDef;
  u8 pad_94[0x4];
  sVector4 mVelocity;              // zero at first; y gets the gravity step each frame, the move is v * dt
  sVector3 mSpin;                  // angles added to the matrix each frame
  cNodeHierarchy* mpNewModel;      // gives it to the world object when bit 0 of mFlagsB8 is set
    u8 mFlagsB8;                     // bit 0: swap the model (then bit 1 is set); bit 2: delete at the next update
    u8 pad_B9[0x3];
    f32 mLife;                       // seconds left: 15 at init, counted down once landed; 0 or below: gone
    u8 mTrail;                       // the constructors' last argument: init() starts the trail emitter
    u8 pad_C1[0x7];
    cEffectEmitter mTrailEmitter;
    u32 mSoundHandle;                // soundPlay's handle; destroyed by (soundHandleLetPlayOut)
    u8 mState;                       // 0 new, 1 landed, 2 in the air, 3 done
    u8 mAlpha;                       // 0xFF opaque; the last 5 s of state 1 fade it out
    u8 pad_EE[0x2];
};

#endif
