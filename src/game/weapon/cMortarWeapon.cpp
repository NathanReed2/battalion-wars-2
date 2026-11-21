// An advanced weapon (cMortarWeapon) derived from cAdvancedWeapon: constructor, destructor, the state callback that scales
// the power bar, the target forward and the idle test; also cMissileWeapon's usesPowerBar.
#include "game/cMortarWeapon.h"
#include "game/cMissileWeapon.h"
#include "game/cAdvancedWeaponPowerBar.h"
#include "game/cProbeHit.h"                     // gNoObject

bool cMissileWeapon::usesPowerBar() {
    return true;
}

cMortarWeapon::cMortarWeapon(cAdvancedWeaponBase* type, cReflect* owner, sTreeNode* node, sTreeNode* parent)
    : cAdvancedWeapon(type, owner, node, parent) {
}

cMortarWeapon::~cMortarWeapon() {
}

void cMortarWeapon::onState(int state, f32, f32) {
    switch (state) {
    case 0:
    case 1:
        if (mpPowerBar) {
            f32 power = mpPowerBar->getValue();
            if (power <= mpPowerBar->getLimit()) {
                f32 belowOne = 1.0f - power;
                f32 scale = (belowOne >= 0.0f) ? 1.0f : power;
                mDamageScale = scale;
                mChargeScale = scale;
            }
        }
        mbShotSpent = 0;
        mbAiming = 1;
        break;
    case 2:
        if (!mbShotSpent) {
            mbFireReady = 1;
        }
        mbAiming = 0;
        break;
    }
}

cObjectIdRef cMortarWeapon::fireShot(cObjectIdRef target, const sVector3* position) {
    cObjectIdRef result;
    result.mValue = gNoObject[0];
    result = cAdvancedWeapon::fireShot(target, position);
    mbFireReady = 0;
    mbShotSpent = 1;
    return result;
}

void cMortarWeapon::startCharge() {
    if (mpPowerBar) {
        if (mpPowerBar->getValue() < 0.01f) {
            cAdvancedWeapon::startCharge();
        }
    }
}
