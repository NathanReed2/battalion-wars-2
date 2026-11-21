// The engine scene wrapper (the factory of bodies, joints and shapes)
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"
#include "game/cAgeiaScene.h"

u32 sAgeiaSceneAllocSize;
int gHeightGridKindMaterialSlot[4] = {7, 4, 5, 6};

// constructor of cAgeiaScene: makes the world with the downward gravity and the materials from the settings
cAgeiaScene::cAgeiaScene(const f32* settings)
    : mpContactReport(0), mbContactReports(1), mvGravity(0.0f, -settings[0], 0.0f), mTimeAccumulator(0.0f) {
    mMaterialCount = 0;
    mEnabled = 1;
    sWorldDesc worldDesc;
    sEngineVector3 gravity(mvGravity.x, mvGravity.y, mvGravity.z);
    worldDesc.mGravity = gravity;
    worldDesc.mMaxTimestep = settings[2];
    worldDesc.mMaxIter = 8;
    worldDesc.mTimeStepMethod = 0;
    mpWorld = gAgeiaEngine->mpEngine->createScene(&worldDesc);
    for (int i = 0; i < 8; i++) {
        mpSlotMaterials[i] = 0;
    }
    for (int i = 0; i < 64; i++) {
        mpMaterials[i] = 0;
    }
    physSetMaterialsFromSettings(this, settings);
    physSetupCollisionGroups(this);
}

extern "C" void physSetupCollisionGroups(cAgeiaScene* self) {
    cAgeiaContactReport* object = new cAgeiaContactReport;
    self->mpContactReport = object;
    self->mpWorld->setUserContactReport(object);
    self->mpWorld->setActorGroupPairFlags(2, 1, 8);
    self->mpWorld->setActorGroupPairFlags(3, 6, 8);
    self->mpWorld->setActorGroupPairFlags(3, 5, 8);
    self->mpWorld->setActorGroupPairFlags(3, 4, 8);
    self->mpWorld->setActorGroupPairFlags(3, 3, 2);
    self->mpWorld->setActorGroupPairFlags(3, 1, 2);
    self->mpWorld->setActorGroupPairFlags(1, 6, 2);
    self->mpWorld->setActorGroupPairFlags(1, 5, 2);
    self->mpWorld->setActorGroupPairFlags(1, 4, 2);
}

// class operator new of cAgeiaScene: from the physics allocator
void* cAgeiaScene::operator new(u32 size) {
    sAgeiaSceneAllocSize = size;
    return physicsAlloc(size);
}

// creates an object of 0x38 bytes owned by this factory
void* cAgeiaScene::createBody(int arg) {
    return new cAgeiaBody((int)this, arg);
}

// empty
void cAgeiaScene::releaseBody() {
}

// creates a cAgeiaRevoluteJoint
cAgeiaRevoluteJoint* cAgeiaScene::createRevoluteJoint() {
    return new cAgeiaRevoluteJoint(this);
}

// empty
void cAgeiaScene::releaseRevoluteJoint() {
}

// creates a cAgeiaD6Joint
cAgeiaD6Joint* cAgeiaScene::createD6Joint(u8 flag) {
    return new cAgeiaD6Joint(this, flag);
}

// empty
void cAgeiaScene::releaseD6Joint() {
}

// creates a shape wrapper from three values
cAgeiaShape* cAgeiaScene::createBoxShape(u16 material, f32 a, f32 b, f32 c) {
    cAgeiaShape* shape = new cAgeiaShape(this);
    physShapeInitBox(shape, a, b, c, material);
    return shape;
}

// creates a shape wrapper from one value
cAgeiaShape* cAgeiaScene::createSphereShape(u16 material, f32 a) {
    cAgeiaShape* shape = new cAgeiaShape(this);
    physShapeInitSphereByIndex(shape, a, material);
    return shape;
}

// creates a shape wrapper from one value and the material of the given index
cAgeiaShape* cAgeiaScene::createShape(int index, f32 a, int) {
    int material = mpMaterials[index]->getMaterialIndex();
    cAgeiaShape* shape = new cAgeiaShape(this);
    physShapeInitSphereById(shape, a, material);
    return shape;
}

// creates a shape wrapper from two values
cAgeiaShape* cAgeiaScene::createCapsuleShape(u16 material, f32 a, f32 b) {
    cAgeiaShape* shape = new cAgeiaShape(this);
    physShapeInitCapsule(shape, a, b, material);
    return shape;
}

// empty
void cAgeiaScene::releaseShape() {
}

extern "C" void physSetMaterialsFromSettings(cAgeiaScene* self, const f32* settings) {
    self->mDescs[0].mValue[1] = settings[4];
    self->mDescs[0].mValue[0] = settings[5];
    self->mDescs[0].mValue[2] = settings[3];
    self->mDescs[1].mValue[2] = settings[6];
    self->mDescs[1].mValue[1] = settings[7];
    self->mDescs[1].mValue[0] = settings[8];
    self->mDescs[2].mValue[2] = settings[9];
    self->mDescs[2].mValue[1] = settings[10];
    self->mDescs[2].mValue[0] = settings[11];
    self->mDescs[3].mValue[2] = settings[12];
    self->mDescs[3].mValue[1] = settings[13];
    self->mDescs[3].mValue[0] = settings[14];
    self->mDescs[4].mValue[2] = settings[15];
    self->mDescs[4].mValue[1] = settings[16];
    self->mDescs[4].mValue[0] = settings[17];
    self->mDescs[5].mValue[2] = settings[18];
    self->mDescs[5].mValue[1] = settings[19];
    self->mDescs[5].mValue[0] = settings[20];
    self->mDescs[6].mValue[2] = settings[21];
    self->mDescs[6].mValue[1] = settings[22];
    self->mDescs[6].mValue[0] = settings[23];
    self->mDescs[7].mValue[2] = settings[24];
    self->mDescs[7].mValue[1] = settings[25];
    self->mDescs[7].mValue[0] = settings[26];
    self->mDescs[1].mFrictionCombineMode = 1;
    self->mDescs[6].mValue[0] = 0.0f;
    self->mDescs[6].mValue[1] = 0.0f;
    self->mDescs[6].mFrictionCombineMode = 1;
    self->mDescs[6].mFlags = 16;
    self->mDescs[0].mValue[0] = 0.0f;
    self->mDescs[0].mValue[1] = 0.0f;
    self->mDescs[0].mFrictionCombineMode = 1;
    self->mDescs[0].mFlags = 16;
    int i;
    cEngineMaterial* material = self->mpWorld->getMaterialFromIndex(0);
    material->loadFromDesc(&self->mDescs[0]);
    self->mpSlotMaterials[0] = material;
    for (i = 1; i < 8; i++) {
        if (self->mpSlotMaterials[i] == 0) {
            self->mpSlotMaterials[i] = self->mpWorld->createMaterial(&self->mDescs[i]);
        } else {
            self->mpSlotMaterials[i]->loadFromDesc(&self->mDescs[i]);
        }
    }
}

// passes the gravity to the world and steps it by the value
void cAgeiaScene::stepSimulation(f32 value) {
    sEngineVector3 copy(mvGravity.x, mvGravity.y, mvGravity.z);
    mpWorld->setGravity(&copy);
    mpWorld->simulate(value);
    mpWorld->flushStream();
    mpWorld->fetchResults(1, 1, 0);
}

// empty
extern "C" void physicsStepperDrawDebug() {
}

// the engine's world object
cEngineWorld* cAgeiaScene::getWorld() {
    return mpWorld;
}

// adds a material with the five values; returns its index (-1 when full)
extern "C" int physAddMaterial(cAgeiaScene* self, const f32* v, f32 value) {
    u32 index = self->mMaterialCount;
    if (index < 64) {
        sMaterialDesc desc;
        desc.mValue[0] = 0.0f;
        desc.mValue[1] = 0.0f;
        desc.mValue[2] = 0.0f;
        desc.mValue[3] = 0.0f;
        desc.mValue[4] = 0.0f;
        desc.mFlags = 0;
        desc.mFrictionCombineMode = 0;
        desc.mRestitutionCombineMode = 0;
        desc.mpSpring = 0;
        sEngineVector3 axis(1.0f, 0.0f, 0.0f);
        desc.mAxis[0] = axis.x;
        desc.mAxis[1] = axis.y;
        desc.mAxis[2] = axis.z;
        desc.mValue[2] = value;
        desc.mValue[1] = 0.1f;
        desc.mValue[0] = 0.1f;
        desc.mValue[4] = 0.1f;
        desc.mValue[3] = 0.1f;
        desc.mFlags |= 1;
        cEngineMaterial* material = self->mpWorld->createMaterial(&desc);
        if (material) {
            self->mpMaterials[index] = material;
            self->mMaterialCount++;
            self->setMaterial(index, v, value);
            return index;
        }
        return -1;
    }
    return -1;
}

// sets the five values of the material of the given index
void cAgeiaScene::setMaterial(int index, const f32* v, f32) {
    cEngineMaterial* material = mpMaterials[index];
    if (material) {
        material->setRestitution();
        material->setStaticFriction(v[0]);
        material->setDynamicFriction(v[1]);
        material->setStaticFrictionV(v[2]);
        material->setDynamicFrictionV(v[3]);
    }
}
