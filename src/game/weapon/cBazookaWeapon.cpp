// An advanced weapon (cBazookaWeapon) derived from cAdvancedWeapon: its constructor, destructor and the callback that applies
// the power bar to the weapon's launch vector and range.
#include "game/cBazookaWeapon.h"
#include "game/cAdvancedWeaponPowerBar.h"
#include "game/cEffectManager.h"
#include "game/cEffectDef.h"
#include "game/cSoundBase.h"
#include "game/cProbeHit.h"                     // gNoObject
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/cWaterVehicleSounds.h"

cBazookaWeapon::cBazookaWeapon(cAdvancedWeaponBase* type, cReflect* owner, sTreeNode* node, sTreeNode* parent)
    : cAdvancedWeapon(type, owner, node, parent) {
}

cBazookaWeapon::~cBazookaWeapon() {
}

static inline f32 maxByOd(f32 a, f32 b) { f32 d = a - b; return d >= 0.0f ? a : b; }

void cBazookaWeapon::onState(int state, f32, f32) {
    switch (state) {
    case 0:
    case 1:
        if (mpPowerBar) {
            f32 power = mpPowerBar->getValue();
            if (power <= mpPowerBar->getLimit()) {
                f32 gain = 1.0f + power;
                assign(mLaunchVec, psScale4XyFirst(mpType->LaunchVec, gain));
                mMaxRange = mpType->MaxRange * gain;
                mDamageScale = maxByOd(1.0f, power);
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

cObjectIdRef cBazookaWeapon::fireShot(cObjectIdRef target, const sVector3* position) {
    cObjectIdRef result;
    result.mValue = gNoObject[0];
    result = cAdvancedWeapon::fireShot(target, position);
    mbShotSpent = 1;
    mbFireReady = 0;
    mbAiming = 0;
    return result;
}

void cBazookaWeapon::startCharge() {
    if (mpPowerBar && mpPowerBar->getValue() < 0.01f) {
        cAdvancedWeapon::startCharge();
    }
}
