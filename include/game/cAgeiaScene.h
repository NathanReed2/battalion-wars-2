// The factory the wrappers are created by.
#ifndef GAME_CAGEIASCENE_H
#define GAME_CAGEIASCENE_H

#include "game/gtypes.h"
#include "game/sVector3.h"

class cAgeiaD6Joint; class cAgeiaRevoluteJoint; class cAgeiaShape; class cEngineWorld; class cEngineMaterial; class cAgeiaContactReport;

// a vector made from three floats for the engine objects (the PhysX NxVec3 constructor's form: its arguments are loaded
// z, y, x, then stored)
struct sEngineVector3 : sVector3 {
    sEngineVector3(f32 ax, f32 ay, f32 az) {
        x = ax;
        y = ay;
        z = az;
    }
};

// A material description in the form the engine's material functions take: five values, an axis, four words
struct sMaterialDesc {
  f32 mValue[5];
  f32 mAxis[3];
  s32 mFlags;
  s32 mFrictionCombineMode;
  s32 mRestitutionCombineMode;
  s32 mpSpring;
    sMaterialDesc() {
        mValue[0] = 0.0f;
        mValue[1] = 0.0f;
        mValue[2] = 0.0f;
        mValue[3] = 0.0f;
        mValue[4] = 0.0f;
        mAxis[0] = 1.0f;
        mAxis[1] = 0.0f;
        mAxis[2] = 0.0f;
        mFlags = 0;
        mFrictionCombineMode = 0;
        mRestitutionCombineMode = 0;
        mpSpring = 0;
    }
};

// The factory that creates the wrappers
class cAgeiaScene {
public:
    cAgeiaScene(const f32* settings);          // (the gravity, then eight value triples)
    static void* operator new(u32 size);

    virtual void* createBody(int arg);
    virtual void releaseBody();
    virtual cAgeiaRevoluteJoint* createRevoluteJoint();
    virtual void releaseRevoluteJoint();
    virtual cAgeiaD6Joint* createD6Joint(u8 flag);
    virtual void releaseD6Joint();
    virtual cAgeiaShape* createBoxShape(u16 material, f32 a, f32 b, f32 c);
    virtual cAgeiaShape* createSphereShape(u16 material, f32 a);
    virtual cAgeiaShape* createCapsuleShape(u16 material, f32 a, f32 b);
    virtual void releaseShape();
    virtual void stepSimulation(f32 value);

    cAgeiaShape* createShape(int index, f32 a, int);    // (cPhysWheel::build passes 0 as the third, the callee does not read it)
    cEngineWorld* getWorld();
    void setMaterial(int index, const f32* v, f32);

  s32 mEnabled;
  cEngineWorld* mpWorld;
  cAgeiaContactReport* mpContactReport;
  u8 mbContactReports;
  u8 pad_11[7];
  sEngineVector3 mvGravity;
  f32 mTimeAccumulator;
  sMaterialDesc mDescs[8];             // material 0 .. 7
  cEngineMaterial* mpSlotMaterials[8];        // gives the material number (physShapeInitBox, physShapeInitSphereByIndex, physShapeInitCapsule)
  cEngineMaterial* mpMaterials[64];
  u32 mMaterialCount;
  u8 pad_2CC[4];
};

extern "C" {
void physSetMaterialsFromSettings(cAgeiaScene* self, const f32* settings);
void physSetupCollisionGroups(cAgeiaScene* self);
}

#endif
