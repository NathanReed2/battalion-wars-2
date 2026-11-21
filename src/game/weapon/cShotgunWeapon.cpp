// An advanced weapon (cShotgunWeapon) derived from cAdvancedWeapon: constructor, destructor, state callback, target forward and
// idle test.
#include "game/cShotgunWeapon.h"
#include "game/cAdvancedWeaponPowerBar.h"
#include "game/cProbeHit.h"                     // gNoObject

cShotgunWeapon::cShotgunWeapon(cAdvancedWeaponBase* type, cReflect* owner, sTreeNode* node, sTreeNode* parent)
    : cAdvancedWeapon(type, owner, node, parent) {
    mbFirePending = 0;
}

cShotgunWeapon::~cShotgunWeapon() {
}

void cShotgunWeapon::onState(int state, f32, f32) {
    switch (state) {
    case 0:
    case 1:
        if (mpPowerBar) {
            f32 power = mpPowerBar->getValue();
            f32 limit = mpPowerBar->getLimit();
            if (!mbShotSpent) {
                mbFirePending = 1;
                mbShotSpent = 1;
            } else if (power >= limit - 0.01f) {
                mbFirePending = 1;
                mState = 2;
                mTime = 0.0f;
            }
        }
        mbFireReady = 1;
        mbAiming = 1;
        break;
    case 2:
        mbShotSpent = 0;
        mbFireReady = 0;
        mbAiming = 0;
        break;
    }
}

cObjectIdRef cShotgunWeapon::fireShot(cObjectIdRef target, const sVector3* position) {
    cObjectIdRef result;
    result.mValue = gNoObject[0];
    if (mbFirePending) {
        result = cAdvancedWeapon::fireShot(target, position);
        mbFirePending = 0;
    }
    return result;
}

void cShotgunWeapon::startCharge() {
    if (mpPowerBar) {
        if (mpPowerBar->getValue() < 0.01f) {
            cAdvancedWeapon::startCharge();
        }
    }
}
