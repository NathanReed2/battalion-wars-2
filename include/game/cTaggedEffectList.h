// The list of running tagged effects (cTaggedEffect) of an object (a member of cDestroyableObject).
// The destructor deletes every effect.
#ifndef GAME_CTAGGEDEFFECTLIST_H
#define GAME_CTAGGEDEFFECTLIST_H

#include "game/gtypes.h"

class cObject;
class cTaggedEffect;
class cTaggedEffectBase;
struct cModelNode;

class cTaggedEffectList {
public:
    cTaggedEffectList();
    virtual ~cTaggedEffectList();

    void clear();                                                   // deletes every effect
    void createEffects(u8, cObject*, cModelNode**, u8, cTaggedEffectBase*);   // (tag type, owner, nodes, count, effect base)
    void attach(cObject*, cModelNode*, cTaggedEffectBase**, u32, u32);   // (owner, model tree, effect bases, count, mode)
    void add(cTaggedEffect*);                                       // pushes the effect in front
    void update(cObject*);                                          // updates every effect
    cTaggedEffect* find(u8, cTaggedEffect*);                        // the first effect with the tag type, from `start` or the head
    cTaggedEffect* findSlot(u32, cTaggedEffect*);                   // the same for effect slot 0-19 (not for mode 1's tags)
    void stop(cObject*);                                            // stops every effect

  f32 mRadius;                 // the largest additional radius of the effect bases attached
  cTaggedEffect* mpHead;       // newest first, linked by cTaggedEffect::mpNext
};

#endif
