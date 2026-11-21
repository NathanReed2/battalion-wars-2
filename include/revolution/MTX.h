#line 1
#ifndef RVL_SDK_PUBLIC_MTX_H
#define RVL_SDK_PUBLIC_MTX_H
#ifdef __cplusplus
extern "C" {
#endif

#include <revolution/MTX/mtx.h>
#include <revolution/MTX/mtx44.h>
#include <revolution/MTX/mtxtypes.h>
#include <revolution/MTX/mtxvec.h>
#include <revolution/MTX/quat.h>
#include <revolution/MTX/vec.h>

#define MTXDegToRad(a) ((a)*0.01745329252f)
#define MTXRadToDeg(a) ((a)*57.29577951f)

#define MTXRowCol(m, r, c) ((m)[(r)][(c)])

#ifdef __cplusplus
}
#endif
#endif
