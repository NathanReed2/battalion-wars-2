// The end of scriptBindings.cpp (included by it only).
// The math helpers, out of line (GlobeSelectCalcTargetOrientation calls them), three return-0
// virtuals and the dispatch of the six script messages.
#ifndef GAME_SCRIPTBINDINGSTAIL_H
#define GAME_SCRIPTBINDINGSTAIL_H

extern "C" {
f32 mathSqrt(f32 x) {
    return (f32)sqrt(x);
}

// another return-0 virtual
int cKNETSession::isConnectionLost() {
    return 0;
}

sNetServerEntry* cKNETSession::getServerList(u32*) {
    return 0;
}

int modelInstanceGetAnimatedModel() {
    return 0;
}

void matrixTranspose(cMatrix4x4* out, const cMatrix4x4* in) {
    f32 m33, m23, m13, m03, m32, m22, m12, m02, m31, m21, m11, m01, m30, m20, m10, m00;
    m00 = in->m[0][0];
    m10 = in->m[1][0];
    m20 = in->m[2][0];
    m30 = in->m[3][0];
    m01 = in->m[0][1];
    m11 = in->m[1][1];
    m21 = in->m[2][1];
    m31 = in->m[3][1];
    m02 = in->m[0][2];
    m12 = in->m[1][2];
    m22 = in->m[2][2];
    m32 = in->m[3][2];
    m03 = in->m[0][3];
    m13 = in->m[1][3];
    m23 = in->m[2][3];
    m33 = in->m[3][3];
    out->m[0][0] = m00;
    out->m[0][1] = m10;
    out->m[0][2] = m20;
    out->m[0][3] = m30;
    out->m[1][0] = m01;
    out->m[1][1] = m11;
    out->m[1][2] = m21;
    out->m[1][3] = m31;
    out->m[2][0] = m02;
    out->m[2][1] = m12;
    out->m[2][2] = m22;
    out->m[2][3] = m32;
    out->m[3][0] = m03;
    out->m[3][1] = m13;
    out->m[3][2] = m23;
    out->m[3][3] = m33;
}

f32 mathAbs(f32 x) {
    double a = __fabs(x);
    return (f32)a;
}
}

#endif
