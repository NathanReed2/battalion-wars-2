// The shape wrapper and the box / sphere / capsule descriptions
#include "game/physics/cAgeiaShapeDescs.h"
#include "game/cAgeiaScene.h"
#include "game/physicsAllocator.h"

u32 sAgeiaShapeAllocSize;

// constructor of cAgeiaShape
cAgeiaShape::cAgeiaShape(cAgeiaScene* owner) : cPhysicsShape(owner) {
    mpShape = 0;
    mpDesc = 0;
    psCopyVec4(&mPose[0], &gAxisX);
    psCopyVec4(&mPose[4], &gAxisY);
    psCopyVec4(&mPose[8], &gAxisZ);
    psCopyVec4(&mPose[12], &gOrigin);
}

// destructor
cAgeiaShape::~cAgeiaShape() {
    release();
}

// class operator new of cAgeiaShape: from the physics allocator
void* cAgeiaShape::operator new(u32 size) {
    sAgeiaShapeAllocSize = size;
    return physicsAlloc(size);
}

// class operator delete of cAgeiaShape: back to the physics allocator
void cAgeiaShape::operator delete(void* object) {
    physicsFree(object, 0);
}

// gives the shape back to its actor and frees the description
void cAgeiaShape::release() {
    if (mpShape) {
        cEngineActor* actor = mpShape->getActor();
        if (actor->isDynamic() != 0 || actor->getNbShapes() > 1) {
            actor->releaseShape(mpShape);
        }
        mpShape = 0;
    }
    if (mpDesc) {
        mpDesc->~NxShapeDesc();
        physicsFree(mpDesc, 0);
        mpDesc = 0;
    }
}

extern "C" void physShapeInitBox(cAgeiaShape* self, f32 a, f32 b, f32 c, int material) {
    self->mDimensions.x = a;
    self->mDimensions.y = b;
    self->mDimensions.z = c;
    self->mKind = 0;
    NxBoxShapeDesc* desc = new NxBoxShapeDesc;
    desc->materialIndex = self->mpOwner->mpSlotMaterials[material]->getMaterialIndex();
    desc->dimensions.x = 0.5f * a;
    desc->dimensions.y = 0.5f * b;
    desc->dimensions.z = 0.5f * c;
    self->mpDesc = desc;
}

// sets the defaults
void NxShapeDesc::setToDefault() {
    initDefaults();
}

// sets the defaults
void NxBoxShapeDesc::setToDefault() {
    initDefaults();
    zero(dimensions);
}

extern "C" void physShapeInitSphereByIndex(cAgeiaShape* self, f32 a, int material) {
    self->mDimensions.x = a;
    self->mDimensions.y = 0.0f;
    self->mDimensions.z = 0.0f;
    self->mKind = 1;
    NxSphereShapeDesc* desc = new NxSphereShapeDesc;
    desc->materialIndex = self->mpOwner->mpSlotMaterials[material]->getMaterialIndex();
    desc->radius = a;
    self->mpDesc = desc;
}

// sets the defaults
void NxSphereShapeDesc::setToDefault() {
    initDefaults();
    radius = 1.0f;
}

extern "C" void physShapeInitSphereById(cAgeiaShape* self, f32 a, u16 material) {
    self->mDimensions.x = a;
    self->mDimensions.y = 0.0f;
    self->mDimensions.z = 0.0f;
    self->mKind = 1;
    NxSphereShapeDesc* desc = new NxSphereShapeDesc;
    desc->materialIndex = material;
    desc->radius = a;
    self->mpDesc = desc;
}

extern "C" void physShapeInitCapsule(cAgeiaShape* self, f32 a, f32 b, int material) {
    self->mDimensions.x = a;
    self->mDimensions.y = b;
    self->mDimensions.z = 0.0f;
    self->mKind = 2;
    NxCapsuleShapeDesc* desc = new NxCapsuleShapeDesc;
    desc->materialIndex = self->mpOwner->mpSlotMaterials[material]->getMaterialIndex();
    desc->height = a;
    desc->radius = b;
    self->mpDesc = desc;
}

// sets the defaults
void NxCapsuleShapeDesc::setToDefault() {
    initDefaults();
    radius = 1.0f;
    height = 1.0f;
    flags = 0;
}

// empty
void cAgeiaShape::updateShape() {
}

// setPosition from three floats and w = 1
void cAgeiaShape::setPositionXYZ(f32 x, f32 y, f32 z) {
    sVector4 v(x, y, z, 1.0f);
    setPosition(&v);
}

// passes the vector to the shape, or keeps it in the pose
void cAgeiaShape::setPosition(const sVector4* v) {
    if (mpShape) {
        sEngineVector3 copy(v->x, v->y, v->z);
        mpShape->setGlobalPosition(&copy);
    } else {
        psCopyVec4(&mPose[12], v);
    }
}

// setPosition from a three-float vector and w = 1
void cAgeiaShape::setPositionVec3(const sVector3* v) {
    sVector4 w(v->x, v->y, v->z, 1.0f);
    setPosition(&w);
}

// passes the rotation part of the matrix to the shape, or keeps the rows
void cAgeiaShape::setOrientation(const f32* m) {
    if (mpShape) {
        sMat33 rot;
        rot.m[0] = m[0];
        rot.m[1] = m[4];
        rot.m[2] = m[8];
        rot.m[3] = m[1];
        rot.m[4] = m[5];
        rot.m[5] = m[9];
        rot.m[6] = m[2];
        rot.m[7] = m[6];
        rot.m[8] = m[10];
        mpShape->setGlobalOrientation(&rot);
    } else {
        psCopyVec4(&mPose[8], &m[8]);
        psCopyVec4(&mPose[0], &m[0]);
        psCopyVec4(&mPose[4], &m[4]);
    }
}

// sets two flags of the shape from the argument
void cAgeiaShape::setCollisionEnabled(int on) {
    int off = (on == 0);
    if (mpShape) {
        mpShape->setFlag(0x10, off);
        mpShape->setFlag(0x1000, off);
    }
}

// keeps the value in the base and hands it to the shape or the description
void cAgeiaShape::setUserData(int value) {
    cPhysicsShape::setUserData(value);
    if (mpShape) {
        mpShape->setUserData(value);
    } else if (mpDesc) {
        mpDesc->userData = (void*)value;
    }
}

// the shape's vector with w = 1, or the pose's
void cAgeiaShape::getPosition(sVector4* out) const {
    if (mpShape) {
        const sVector3& v = mpShape->getGlobalPosition();
        out->x = v.x;
        out->y = v.y;
        out->z = v.z;
        out->w = 1.0f;
    } else {
        psCopyVec4(out, &mPose[12]);
    }
}

// the shape's rotation into a matrix, or the pose's rows
void cAgeiaShape::getOrientation(f32* out) const {
    if (mpShape) {
        const sMat33& rot = mpShape->getGlobalOrientation();
        out[0] = rot.m[0];
        out[4] = rot.m[1];
        out[8] = rot.m[2];
        out[1] = rot.m[3];
        out[5] = rot.m[4];
        out[9] = rot.m[5];
        out[2] = rot.m[6];
        out[6] = rot.m[7];
        out[10] = rot.m[8];
    } else {
        psCopyVec4(&out[8], &mPose[8]);
        psCopyVec4(&out[0], &mPose[0]);
        psCopyVec4(&out[4], &mPose[4]);
    }
}

// the whole pose matrix
void cAgeiaShape::getTransform(f32* out) const {
    if (mpShape) {
        getOrientation(out);
        getPosition((sVector4*)&out[12]);
    } else {
        psCopyMtx44(out, mPose);
    }
}

// sets the whole pose matrix
void cAgeiaShape::setTransform(const f32* m) {
    if (mpShape) {
        setOrientation(m);
        setPosition((const sVector4*)&m[12]);
    } else {
        psCopyMtx44(mPose, m);
    }
}

// empty
void cAgeiaShape::drawDebug() {
}

// the description record
NxShapeDesc* cAgeiaShape::getShapeDesc() {
    return mpDesc;
}

// pushes the pose and the value to the shape
void cAgeiaShape::applyPose() {
    setTransform(mPose);
    mpShape->setUserData(mUserData);
}

// sets the shape and pushes the pose to it
void cAgeiaShape::setShape(cEngineShape* shape) {
    mpShape = shape;
    applyPose();
}

// checks the description
bool NxShapeDesc::isValid() const {
    return baseValid();
}

// checks the description
bool NxSphereShapeDesc::isValid() const {
    if (radius <= 0.0f) {
        return 0;
    }
    return baseValid();
}

// checks the description
bool NxCapsuleShapeDesc::isValid() const {
    if (radius <= 0.0f) {
        return 0;
    }
    if (height <= 0.0f) {
        return 0;
    }
    return baseValid();
}

// checks the description
bool NxBoxShapeDesc::isValid() const {
    if (dimensions.x < 0.0f) {
        return 0;
    }
    if (dimensions.y < 0.0f) {
        return 0;
    }
    if (dimensions.z < 0.0f) {
        return 0;
    }
    return baseValid();
}
