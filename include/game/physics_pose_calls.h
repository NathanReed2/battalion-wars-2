// A physics-actor accessor, split out of physics_calls.h so files that cannot include that header
// share the one declaration.
#ifndef GAME_PHYSICS_POSE_CALLS_H
#define GAME_PHYSICS_POSE_CALLS_H

class cPhysHandle;
struct sMatrix;

extern "C" {
sMatrix* physicsHandleGetPoseMatrix(const cPhysHandle* handle, sMatrix* out);
}

#endif
