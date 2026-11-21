// An advanced weapon (cMissileWeapon) derived from cAdvancedWeapon: constructor, destructor, the state callback that counts
// charges, the target forward and the idle tests.
#include "game/cMissileWeapon.h"
#include "game/cAdvancedWeaponPowerBar.h"
#include "game/cProbeHit.h"                     // gNoObject

cMissileWeapon::cMissileWeapon(cAdvancedWeaponBase* type, cReflect* owner, sTreeNode* node, sTreeNode* parent)
    : cAdvancedWeapon(type, owner, node, parent) {
    mCharges = 0;
    mbFirePending = 0;
    mbVolleyFiring = 0;
}

cMissileWeapon::~cMissileWeapon() {
}

void cMissileWeapon::onState(int state, f32, f32) {
    f32 value = 0.0f;
    f32 limit = 0.0f;
    if (mpPowerBar) {
        value = mpPowerBar->getValue();
        limit = mpPowerBar->getLimit();
    }
    switch (state) {
    case 0:
    case 1:
        if (value <= limit) {
            mCharges = (value < 1.0f) ? 1 : (u8)(0.1f + value);
        }
        if (mbShotSpent || mbFirePending) {
            mbShotSpent = 0;
            mbFirePending = 0;
        }
        mbFireReady = 1;
        mbAiming = 1;
        break;
    case 2:
        if (mCharges) {
            mbVolleyFiring = 1;
            if (value <= (f32)mCharges) {
                mbFirePending = 1;
                mbFireReady = 1;
                mCharges--;
            }
        } else if (mbAiming) {
            mbAiming = 0;
            mbVolleyFiring = 0;
        }
        break;
    }
}

cObjectIdRef cMissileWeapon::fireShot(cObjectIdRef target, const sVector3* position) {
    cObjectIdRef result;
    result.mValue = gNoObject[0];
    if (mbVolleyFiring && mbFirePending) {
        result = cAdvancedWeapon::fireShot(target, position);
        mbFirePending = 0;
        mbFireReady = 0;
        mbShotSpent = 1;
    }
    return result;
}

void cMissileWeapon::startCharge() {
    if (mpPowerBar) {
        if (mpPowerBar->getValue() < 0.01f) {
            cAdvancedWeapon::startCharge();
            mpPowerBar->mValue = 0.05f;
        }
    }
}

bool cMissileWeapon::hasCharge() {
    if (mpPowerBar) {
        if (mpPowerBar->getValue() > 0.01f) {
            return true;
        }
    }
    return false;
}
