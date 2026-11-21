// The cutscene skip vote: which players asked to skip and the state the Lua
// bindings PrepareSkipCutscene / CheckSkipCutscene / CleanupSkipCutscene read (state 0: skipped).
#ifndef GAME_CCUTSCENESKIP_H
#define GAME_CCUTSCENESKIP_H

#include "game/gtypes.h"

struct sCapsule;

struct sBounds;

struct sMatrix;
struct sVector4;

class cCutsceneSkip {
public:
    cCutsceneSkip();
    void prepare();                     // PrepareSkipCutscene, nobody has asked yet (state 1)
    void cleanup();                     // CleanupSkipCutscene (state 0)
    void requestSkip(int);              // (player)
    void markSkipped(int);              // (player)
    void receiveState(int);             // (state)
    void updateHud();
    void setState(int);                 // (state)

  u8 mSkipped[4];           // per player
  int mState;               // 0: skipped, 1: nobody asked, 2: some players asked
};

extern cCutsceneSkip gCutsceneSkip;

extern "C" {
f32 vec3SquaredLength(const sVector4* v);
sVector4 vec3Add(const sVector4& a, const sVector4& b);
sVector4 vec3Sub(const sVector4& a, const sVector4& b);  // (by value, as cCutsceneSkip defines it)
sVector4* vec3Normalize(sVector4* v);
void matrixInverseTransformPoint(const sVector4* point, const sMatrix* m, sVector4* out);
void vec4Copy(sVector4* dst, const sVector4* src);
f32 floatAbs(f32 x);
f32 vec3Dot(const sVector4* a, const sVector4* b);
sVector4 vec4Scale(const sVector4& v, f32 s);
void vec3AddInPlace(sVector4* a, const sVector4* b);
sVector4 vector4Cross(const sVector4& a, const sVector4& b);
void vec3SubInPlace(sVector4* a, const sVector4* b);
bool boundsHasNoExtent(const sBounds* box);
bool spheresAreOverlapping(const sVector4* a, const sVector4* b, f32* distanceSquared);
void boundsFaceAxisInMatrix(sVector4* out, const sBounds* box, const sVector4* direction, const sMatrix* m);
void capsuleConstruct(sCapsule*);  // constructor of the capsule (empty)
void matrixTransformPoint(const sVector4* v, const sMatrix* m, sVector4* out);
}

#endif
