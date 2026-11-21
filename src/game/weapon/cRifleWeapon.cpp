// The power bar of the advanced weapons (cAdvancedWeaponPowerBar) and the advanced weapon cRifleWeapon derived from cAdvancedWeapon:
// constructors, destructors, the bar's fill and drain, and the weapon's state callback, target forward and idle test.
#include "game/cRifleWeapon.h"
#include "game/cAdvancedWeaponPowerBar.h"      // defined last: its vtable comes first
#include "game/cProbeHit.h"                     // gNoObject
#include "game/kuju_ps.h"
#include "game/vec_ops.h"

cAdvancedWeaponPowerBar::~cAdvancedWeaponPowerBar() {
}

cAdvancedWeaponPowerBar::cAdvancedWeaponPowerBar(cAdvancedWeaponBase* type) {
    mValue = 0.0f;
    mpType = type;
}

f32 cAdvancedWeaponPowerBar::getLimit() {
    return advancedWeaponTypeGetPowerBarMax(mpType);
}

f32 cAdvancedWeaponPowerBar::getValue() {
    return mValue;
}

void cAdvancedWeaponPowerBar::fill(f32 amount) {
    if (amount != 0.0f) {
        f32 rate = advancedWeaponTypeGetPowerUpTime(mpType);
        mValue += amount * advancedWeaponTypeGetPowerBarMax(mpType) / rate;
        if (mValue > advancedWeaponTypeGetPowerBarMax(mpType)) {
            mValue = advancedWeaponTypeGetPowerBarMax(mpType);
        } else if (mValue < 0.0f) {
            mValue = 0.0f;
        }
    }
}

void cAdvancedWeaponPowerBar::drain(f32 amount) {
    if (amount != 0.0f) {
        if (advancedWeaponTypeGetPowerDownTime(mpType) > 0.0f) {
            f32 rate = advancedWeaponTypeGetPowerDownTime(mpType);
            mValue -= amount * advancedWeaponTypeGetPowerBarMax(mpType) / rate;
        } else {
            mValue = 0.0f;
        }
        if (mValue > advancedWeaponTypeGetPowerBarMax(mpType)) {
            mValue = advancedWeaponTypeGetPowerBarMax(mpType);
        } else if (mValue < 0.0f) {
            mValue = 0.0f;
        }
    }
}

cRifleWeapon::cRifleWeapon(cAdvancedWeaponBase* type, cReflect* owner, sTreeNode* node, sTreeNode* parent)
    : cAdvancedWeapon(type, owner, node, parent) {
}

cRifleWeapon::~cRifleWeapon() {
}

static inline f32 maxByOd(f32 a, f32 b) { f32 d = a - b; return d >= 0.0f ? a : b; }

void cRifleWeapon::onState(int state, f32, f32) {
    switch (state) {
    case 0:
    case 1:
        if (mpPowerBar) {
            f32 power = mpPowerBar->getValue();
            if (power <= mpPowerBar->getLimit()) {
                f32 scale = maxByOd(1.0f, power);
                f32 gain = 1.0f + power;
                mDamageScale = scale;
                f32 angle = mpType->ScatterAngle / scale;
                mTimeToMaxScatterAngle = 0.0f;
                mScatterAngle = angle;
                assign(mLaunchVec, psScale4XyFirst(mpType->LaunchVec, gain));
                mMaxRange = mpType->MaxRange * gain;
            }
        }
        mbShotSpent = 0;
        mbAiming = 1;
        break;
    case 2:
        if (!mbShotSpent) {
            mbFireReady = 1;
        }
        break;
    }
}

cObjectIdRef cRifleWeapon::fireShot(cObjectIdRef target, const sVector3* position) {
    cObjectIdRef result;
    result.mValue = gNoObject[0];
    result = cAdvancedWeapon::fireShot(target, position);
    mbFireReady = 0;
    mbAiming = 0;
    mbShotSpent = 1;
    return result;
}

void cRifleWeapon::startCharge() {
    if (mpPowerBar) {
        if (mpPowerBar->getValue() < 0.01f) {
            cAdvancedWeapon::startCharge();
        }
    }
}
