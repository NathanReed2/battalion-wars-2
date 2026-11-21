// Functions that both the contact tests (collision_calls.h) and the vehicle physics
// (physics_calls.h) call. The one place that declares them.
#ifndef GAME_COLLISION_BOX_CALLS_H
#define GAME_COLLISION_BOX_CALLS_H

#include "game/sVector4.h"
#include "game/sBounds.h"
#include "game/sCapsule.h"

struct sMatrix;
struct sContactNode;
struct sContactInfo;
struct sCollisionShape;

extern "C" {
void vec4Copy(sVector4* dst, const sVector4* src);
}

// sVector4::operator= (vec4Copy): the right side is often a temporary
static inline void assignVector(sVector4* dst, const sVector4& src) {
    vec4Copy(dst, &src);
}

#endif
