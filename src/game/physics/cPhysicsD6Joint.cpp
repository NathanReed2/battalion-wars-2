// The D6 joint base
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

// constructor of cPhysicsD6Joint
cPhysicsD6Joint::cPhysicsD6Joint(cAgeiaScene* owner) {
    mpOwner = owner;
}

// destructor
cPhysicsD6Joint::~cPhysicsD6Joint() {
}

// class operator delete of cPhysicsD6Joint: does nothing
void cPhysicsD6Joint::operator delete(void* object) {
}

// empty
void cPhysicsD6Joint::release() {
}
