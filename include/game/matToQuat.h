#ifndef GAME_MATTOQUAT_H
#define GAME_MATTOQUAT_H
// Shoemake's quaternion from a matrix (the Gamasutra MatToQuat), for cRemoteAirVehicleOrder's precompiled prefix.
#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/fastSqrt.h"

// The quaternion (x, y, z, w) of the row-vector matrix rows, into out.
inline void matToQuat(f32* out, sVector4* rows) {
    // the trace from the rows, the rest through the const view m
    f32 trace = rows[0].x + rows[1].y + rows[2].z;
    const f32 (*m)[4] = reinterpret_cast<const f32 (*)[4]>(rows);
    f32 s;
    if (trace > 0.0f) {
        s = fastSqrt(1.0f + trace);
        out[3] = s / 2.0f;
        s = 0.5f / s;
        out[0] = s * (m[1][2] - m[2][1]);
        out[1] = s * (m[2][0] - m[0][2]);
        out[2] = s * (m[0][1] - m[1][0]);
    } else {
        int nxt[3] = {1, 2, 0};
        f32 q[4];
        int i = 0;
        if (m[1][1] > m[0][0]) {
            i = 1;
        }
        if (m[2][2] > m[i][i]) {
            i = 2;
        }
        int j = nxt[i];
        int k = nxt[j];
        s = fastSqrt(1.0f + (m[i][i] - (m[j][j] + m[k][k])));
        q[i] = 0.5f * s;
        if (s != 0.0f) {
            s = 0.5f / s;
        }
        q[3] = s * (m[j][k] - m[k][j]);
        q[j] = s * (m[i][j] + m[j][i]);
        q[k] = s * (m[i][k] + m[k][i]);
        out[0] = q[0];
        out[1] = q[1];
        out[2] = q[2];
        out[3] = q[3];
    }
}

#endif
