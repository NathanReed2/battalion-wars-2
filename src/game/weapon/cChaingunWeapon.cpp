// An advanced weapon (cChaingunWeapon) derived from cAdvancedWeapon: its constructor, destructor and the callback that applies
// the power bar to the scatter angle (overheating at the limit); first, cBazookaWeapon's usesPowerBar.
#include "game/cChaingunWeapon.h"
#include "game/cBazookaWeapon.h"
#include "game/cAdvancedWeaponPowerBar.h"
#include "game/cEffectManager.h"
#include "game/cEffectDef.h"
#include "game/cSoundBase.h"
#include "game/cProbeHit.h"                     // gNoObject
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/cWaterVehicleSounds.h"

bool cBazookaWeapon::usesPowerBar() {
    return true;
}

cChaingunWeapon::cChaingunWeapon(cAdvancedWeaponBase* type, cReflect* owner, sTreeNode* node, sTreeNode* parent)
    : cAdvancedWeapon(type, owner, node, parent) {
}

cChaingunWeapon::~cChaingunWeapon() {
}

void cChaingunWeapon::onState(int state, f32, f32) {
    switch (state) {
    case 0:
    case 1:
        if (!mOverheated) {
            if (mpPowerBar) {
                f32 power = mpPowerBar->getValue();
                f32 limit = mpPowerBar->getLimit();
                f32 scale = (1.0f >= power) ? 1.0f : power;
                mScatterScale = scale;
                mScatterAngle = mpType->ScatterAngle * scale;
                mTimeToMaxScatterAngle = 0.0f;
                if (power >= limit) {
                    mState = 2;
                    mTime = 0.0f;
                    mOverheated = 1;
                    if (advancedWeaponTypeGetOverheatEffect(advancedWeaponGetType(this))) {
                        cEffectManager* effects = gEffectManager;
                        effects->start((const cEffectDef*)advancedWeaponTypeGetOverheatEffect(advancedWeaponGetType(this)), &mEffectHandle, 0, 0, 0);
                        mFlags |= 0x200;
                    }
                    cSoundBase* sound = advancedWeaponTypeGetOverheatSound(advancedWeaponGetType(this));
                    if (sound && !sound->mHasLoop) {
                        soundPlay(sound, 'CGU0', 0, getPosition(), 0, 0, 0, 0);
                    }
                }
            }
            mbFireReady = 1;
            mbAiming = 1;
        }
        break;
    case 2:
        mbFireReady = 0;
        mbAiming = 0;
        break;
    }
}

cObjectIdRef cChaingunWeapon::fireShot(cObjectIdRef target, const sVector3* position) {
    cObjectIdRef result;
    result.mValue = gNoObject[0];
    result = cAdvancedWeapon::fireShot(target, position);
    return result;
}
