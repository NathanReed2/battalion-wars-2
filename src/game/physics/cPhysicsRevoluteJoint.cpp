// The revolute joint base
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

// constructor of cPhysicsRevoluteJoint
cPhysicsRevoluteJoint::cPhysicsRevoluteJoint(cAgeiaScene* owner) {
    mpOwner = owner;
}

// destructor
cPhysicsRevoluteJoint::~cPhysicsRevoluteJoint() {
}

// class operator delete of cPhysicsRevoluteJoint: does nothing
void cPhysicsRevoluteJoint::operator delete(void* object) {
}

// empty
void cPhysicsRevoluteJoint::release() {
}
