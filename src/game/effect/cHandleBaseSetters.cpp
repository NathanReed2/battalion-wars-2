// Setters of the effect handle that take a position, a rotation or an attach point (cHandleBase, cHandleBase).
#include "game/cHandleBase.h"
#include "game/cAttachPoint.h"
#include "game/sVector4.h"

extern "C" {

void effectHandleSetPositionXyz(cHandleBase* handle, const sVector4* position) {
    sVector4 point;
    point.x = position->x;
    point.y = position->y;
    point.z = position->z;
    point.w = 0.0f;
    effectHandleSetPosition(handle, &point);
}

void effectHandleSetOrientation(cHandleBase* handle, const sVector4* rows) {
    effectHandleSetRotationRowsTransposed(handle, const_cast<sVector4*>(rows));
}

}

// the rotation and the position of the attach point
void cHandleBase::setAttachPoint(const cAttachPoint* attach) {
    effectHandleSetRotationRowsTransposed(this, const_cast<sVector4*>(&attach->mRight));
    effectHandleSetPosition(this, const_cast<sVector4*>(&attach->mPosition));
}

static sVector4 sZero4(0.0f, 0.0f, 0.0f, 0.0f);     // set by the unit's static initialiser
