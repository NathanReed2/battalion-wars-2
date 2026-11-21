// The physics body base
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

// constructor of cPhysicsBody
cPhysicsBody::cPhysicsBody(void* owner) {
    mpOwner = owner;
    mUserData = 0;
}

// destructor
cPhysicsBody::~cPhysicsBody() {
}

// class operator delete of cPhysicsBody: does nothing
void cPhysicsBody::operator delete(void* object) {
}
