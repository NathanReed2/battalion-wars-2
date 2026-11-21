// The shape base and its pose entry
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

// constructor of the pose entry: identity pose
cShapePoseEntry::cShapePoseEntry() {
    mShapeKind = -1;
    mSize[0] = 1.0f;
    mSize[1] = 1.0f;
    mSize[2] = 1.0f;
    psSetIdentity44OneZero(mMatrix);
    mMass = 0.0f;
}

// destructor
cShapePoseEntry::~cShapePoseEntry() {
}

// constructor of cPhysicsShape
cPhysicsShape::cPhysicsShape(cAgeiaScene* owner) {
    mUserData = 0;
    mpOwner = owner;
}

// destructor
cPhysicsShape::~cPhysicsShape() {
    release();
}

// class operator delete of cPhysicsShape: back to the physics allocator
void cPhysicsShape::operator delete(void* object) {
    physicsFree(object, 0);
}

// sets the user data
void cPhysicsShape::setUserData(int value) {
    mUserData = value;
}

// empty
void cPhysicsShape::release() {
}
