// An advanced weapon (cFlamethrowerWeapon) derived from cAdvancedWeapon: constructor, destructor, the state callback that applies the
// power bar to the launch vector and the range, and the target forward.
#include "game/cFlamethrowerWeapon.h"
#include "game/cAdvancedWeaponPowerBar.h"
#include "game/cSceneRenderer.h"                  // isSphereInFrustum
#include "game/cEffectManager.h"
#include "game/cEffectDef.h"
#include "game/cSoundBase.h"
#include "game/cProbeHit.h"                     // gNoObject
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/cWaterVehicleSounds.h"

cFlamethrowerWeapon::cFlamethrowerWeapon(cAdvancedWeaponBase* type, cReflect* owner, sTreeNode* node, sTreeNode* parent)
    : cAdvancedWeapon(type, owner, node, parent) {
}

cFlamethrowerWeapon::~cFlamethrowerWeapon() {
}

void cFlamethrowerWeapon::onState(int state, f32, f32) {
    switch (state) {
    case 0:
    case 1:
        if (!mOverheated) {
            if (mpPowerBar) {
                f32 power = mpPowerBar->getValue();
                f32 limit = mpPowerBar->getLimit();
                mMaxRange = mpType->MaxRange * power;
                f32 gain = 1.0f + power;
                assign(mLaunchVec, psScale4XyFirst(mpType->LaunchVec, gain));
                if (power >= limit) {
                    mState = 2;
                    mTime = 0.0f;
                    mOverheated = 1;
                    if (advancedWeaponTypeGetOverheatEffect(advancedWeaponGetType(this))) {
                        if (isSphereInFrustum(0, getPosition(), 0, 10.0f)) {
                            cEffectManager* effects = gEffectManager;
                            effects->start((const cEffectDef*)advancedWeaponTypeGetOverheatEffect(advancedWeaponGetType(this)), &mEffectHandle, 0, 0, 0);
                        }
                        mFlags |= 0x200;
                    }
                    cSoundBase* sound = advancedWeaponTypeGetOverheatSound(advancedWeaponGetType(this));
                    if (sound && !sound->mHasLoop) {
                        soundPlay(sound, 'FLM0', 0, getPosition(), 0, 0, 0, 0);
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

cObjectIdRef cFlamethrowerWeapon::fireShot(cObjectIdRef target, const sVector3* position) {
    cObjectIdRef result;
    result.mValue = gNoObject[0];
    result = cAdvancedWeapon::fireShot(target, position);
    return result;
}
