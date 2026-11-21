// A spline through four control points.
#include "game/sVector4.h"
#include "game/collision_box_calls.h"
#include "game/kuju_ps.h"
#include "game/cDestroyableObject.h"
#include "game/cCutsceneSkip.h"
#include "game/cWeapon.h"

// a += b (vec3AddInPlace, out of line): the right side is a temporary
static inline void addVector(sVector4* a, const sVector4& b) {
    vec3AddInPlace(a, &b);
}

// the control points move down one, next becomes the last
extern "C" void splineShiftPoints(sVector4* points, const sVector4* next) {
    psShiftVec4Rows(points, next);
}

// the Catmull-Rom point at t of the four control points:
extern "C" void splineEvalCatmullRom(f32 t, const sVector4* points, sVector4* out) {
    assignVector(out, vec4Scale(points[1], 2.0f));
    addVector(out, vec4ScaleInto(vec3Add(vectorNegate3(points[0]), points[2]), t));
    addVector(out, vec4ScaleInto(vec3Sub(vec3Add(vec3Sub(vec4Scale(points[0], 2.0f), vec4Scale(points[1], 5.0f)),
                                                 vec4Scale(points[2], 4.0f)),
                                         points[3]),
                                 t * t));
    addVector(out, vec4ScaleInto(vec3Add(vec3Sub(vec3Add(vectorNegate3(points[0]), vec4Scale(points[1], 3.0f)),
                                                 vec4Scale(points[2], 3.0f)),
                                         points[3]),
                                 t * (t * t)));
    vec4ScaleInPlace(out, 0.5f);
}

// a spline's basis: four rows, each copied from a temporary built of four floats
struct sSplineBasis {
  sVector4 mRow[4];
};

// (the unit's static initialiser): the bases of the splines: two identities, Bezier, Catmull-Rom (times two)
sSplineBasis gSplineBases[4] = {
    {{sVector4(1.0f, 0.0f, 0.0f, 0.0f), sVector4(0.0f, 1.0f, 0.0f, 0.0f), sVector4(0.0f, 0.0f, 1.0f, 0.0f),
      sVector4(0.0f, 0.0f, 0.0f, 1.0f)}},
    {{sVector4(1.0f, 0.0f, 0.0f, 0.0f), sVector4(0.0f, 1.0f, 0.0f, 0.0f), sVector4(0.0f, 0.0f, 1.0f, 0.0f),
      sVector4(0.0f, 0.0f, 0.0f, 1.0f)}},
    {{sVector4(-1.0f, 3.0f, -3.0f, 1.0f), sVector4(3.0f, -6.0f, 3.0f, 0.0f), sVector4(-3.0f, 3.0f, 0.0f, 0.0f),
      sVector4(1.0f, 0.0f, 0.0f, 0.0f)}},
    {{sVector4(-0.5f, 1.5f, -1.5f, 0.5f), sVector4(1.0f, -2.5f, 2.0f, -0.5f), sVector4(-0.5f, 0.0f, 0.5f, 0.0f),
      sVector4(0.0f, 1.0f, 0.0f, 0.0f)}},
};
