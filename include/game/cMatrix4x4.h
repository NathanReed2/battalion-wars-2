// A 4x4 float matrix.
#ifndef GAME_CMATRIX4X4_H
#define GAME_CMATRIX4X4_H

#include "game/gtypes.h"
#include "game/kuju_ps.h"

class cMatrix4x4 {
public:
    cMatrix4x4() {}
    // copied float by float
    cMatrix4x4(const cMatrix4x4& other) {
        m[0][0] = other.m[0][0]; m[0][1] = other.m[0][1]; m[0][2] = other.m[0][2]; m[0][3] = other.m[0][3];
        m[1][0] = other.m[1][0]; m[1][1] = other.m[1][1]; m[1][2] = other.m[1][2]; m[1][3] = other.m[1][3];
        m[2][0] = other.m[2][0]; m[2][1] = other.m[2][1]; m[2][2] = other.m[2][2]; m[2][3] = other.m[2][3];
        m[3][0] = other.m[3][0]; m[3][1] = other.m[3][1]; m[3][2] = other.m[3][2]; m[3][3] = other.m[3][3];
    }

    // four row copies
    cMatrix4x4& operator=(const cMatrix4x4& other) {
        psCopyVec4(m[0], other.m[0]);
        psCopyVec4(m[1], other.m[1]);
        psCopyVec4(m[2], other.m[2]);
        psCopyVec4(m[3], other.m[3]);
        return *this;
    }

  f32 m[4][4];
};

// The constructor as a function: soundEngine's static initialisation passes it to __construct_array.
extern "C" void __ct__10cMatrix4x4Fv(void* m);

extern cMatrix4x4 gIdentityMatrix;         // the identity the GUI matrix types start from

#endif
