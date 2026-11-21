// The damage interface with the tagged effects: sProbeMaterial plus the tagged effects and their functions.
// cDestroyableObject's material base. Its first three new functions work on mEffects, which sProbeMaterial's
// implementations never read.
#ifndef GAME_CDESTROYABLEMATERIAL_H
#define GAME_CDESTROYABLEMATERIAL_H

#include "game/sProbeMaterial.h"
#include "game/cTaggedEffectList.h"

struct cModelNode;
struct sVector4;
class cTaggedEffectBase;
class sDestroyBase;
class cTexture;
class cTequilaEffect;

class cDestroyableMaterial : public sProbeMaterial {
public:
    cDestroyableMaterial();                         // inline in the derived constructors

    // 1.0; the damage type
    virtual f32 getActionDamageScale(int type);
    // works on mEffects and on the object's flags
    virtual void updateTaggedEffects(cObject*, int);             // (object, in view)
    // hands them to mEffects with the count 20
    virtual void attachTaggedEffects(cObject*, cModelNode*, cTaggedEffectBase**, int);   // (owner, node, effects, mode)
    virtual void clearTaggedEffects();                          // calls mEffects' function on the owner's material part
    virtual cTequilaEffect* getTakingDamageEffect();
    virtual cTequilaEffect* getDrowningEffect();
    virtual cTequilaEffect* getTakingHealingEffect();
    virtual s8 getSurface();

  cTaggedEffectList mEffects;       // the tagged effects; mRadius is passed to isSphereInFrustum, a nonzero mpHead makes it do the
                                            // frustum test and tell the base (updateTaggedEffects)
};

// The material base's functions shared with cDamageableBase; the base is `base`
extern "C" {
void healthChangeStartEffect(cDestroyableMaterial*, f32, const sVector4*, int, int);
f32 burningUpdate(cDestroyableMaterial*, sDestroyBase*, f32);
void burningHeatByFlames(cDestroyableMaterial*, sDestroyBase*, f32);
void scorchTextureApplyForHealth(cDestroyableMaterial*, cTexture*);
}

#endif
