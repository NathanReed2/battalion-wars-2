#ifndef GAME_COBJECTIVEMARKER_H
#define GAME_COBJECTIVEMARKER_H

#include "game/cWorldObject.h"
#include "game/cObjectCreateArgs.h"
#include "game/net/cEffectEmitter.h"

class cNetObject;
class cObjective;
class cObjectiveMarkerBase;
class cTequilaEffect;
class cTypeList;

// The marker's flag bits, the members of "eObjectiveMarkerFlags"; mFlags also carries the
// internal bits 0x10 (position set) and 0x20 (listed on the radar).
enum eObjectiveMarkerFlags {
    OBJECTIVE_MARKER_VISIBLE = 1,
    OBJECTIVE_MARKER_AUTOINVISIBLE = 2,
    OBJECTIVE_MARKER_START_EFFECT_MOVES = 4,
    OBJECTIVE_MARKER_END_EFFECT_MOVES = 8
};

class cObjectiveMarker : public cWorldObject {
public:
    REFLECT_DECLARE(cObjectiveMarker)

    cObjectiveMarker();
    virtual ~cObjectiveMarker();
    virtual void onLevelLoaded();                      // builds the model, shows the marker if it starts visible
    virtual int isRadarFlashing();                       // whether the marker may be drawn
    virtual void draw();                      // only while shown
    virtual int onUpdate();                       // per-frame update; always 1

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  cObjectiveMarkerBase* mBase;
  cNetObject* mAttachedTo;         // the object the marker is attached to
  u32 mFlags;                      // eObjectiveMarkerFlags
  f32 mHeightAboveTarget;          // added to the target's height
  u8 pad_94[4];
  cEffectEmitter mEmitter;         // plays the start, running and end effects
    cObjective* mParent;             // the objective that owns the marker
    u8 mbTriggered;                       // cleared by the constructor; unused
    u8 pad_BD[3];
    f32 mRunningEffectTime;          // game time the running effect starts (set by objectiveMarkerSetVisible)
    cTequilaEffect* mpEffect;        // the effect the emitter plays now
    cTequilaEffect* mpEffectOverride;    // replaces the base's three effects when set
    u8 mbCoopMarker;                       // set by the co-op marker set-up
    u8 pad_CD[3];
};

struct sVector4;

extern "C" {
void objectiveMarkerSetVisible(cObjectiveMarker*, int, int, int);  // SetObjectiveData 0
void objectiveMarkerSetPosition(cObjectiveMarker*, const sVector4*);  // SetObjectiveData 2
void coOpCapturePointMarkerUpdate(cObjectiveMarker* self);
void coOpEnemyMarkerUpdate(cObjectiveMarker* self);
void coOpMarkerUpdate(cObjectiveMarker* self);
void coOpMgnMarkerUpdate(cObjectiveMarker* self);
void objectiveMarkerAddToRadars(cObjectiveMarker* self);
void objectiveMarkerPlayEffect(cObjectiveMarker* self, cTequilaEffect* effect, int flag);
void objectiveMarkerReattachEffect(cObjectiveMarker* self, cTequilaEffect* effect, int attach);
void objectiveMarkerRemoveFromRadars(cObjectiveMarker* self);
void objectiveMarkerStopEffect(cObjectiveMarker* self, cTequilaEffect* effect);
}

#endif
