// cGroundVehicleEngineSoundBase and cSurfaceVehicleSoundBase: the reflected sound classes of the ground vehicles (their
// reflection functions, constructors and the curve readers) and their static initialiser.
#include "game/cGroundVehicleEngineSoundBase.h"
#include "game/cSurfaceVehicleSoundBase.h"
#include "game/cSoundBase.h"
#include "game/cSoundCurve.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cPropertyGroup.h"
#include "game/cEnumDescriptor.h"
#include "game/cPropertyGroupEnd.h"

REFLECT_REGISTER_PROPERTY(cGroundVehicleEngineSoundBase)

REFLECT_SAVE(cGroundVehicleEngineSoundBase)

REFLECT_CREATE(cGroundVehicleEngineSoundBase)

REFLECT_ISKINDOF(cGroundVehicleEngineSoundBase, cBase)

REFLECT_RESOLVE(cGroundVehicleEngineSoundBase, cBase)
REFLECT_GET_CLASS(cGroundVehicleEngineSoundBase)
REFLECT_PROPERTIES(cGroundVehicleEngineSoundBase, cBase)

REFLECT_SUPER_RESOLVE(cSurfaceVehicleSoundBase)
REFLECT_REGISTER_PROPERTY(cSurfaceVehicleSoundBase)
REFLECT_SUPER_PROPERTIES(cSurfaceVehicleSoundBase)

REFLECT_SAVE(cSurfaceVehicleSoundBase)

REFLECT_ISKINDOF(cSurfaceVehicleSoundBase, cBase)

REFLECT_RESOLVE(cSurfaceVehicleSoundBase, cBase)
REFLECT_GET_CLASS(cSurfaceVehicleSoundBase)
REFLECT_PROPERTIES(cSurfaceVehicleSoundBase, cBase)

cGroundVehicleEngineSoundBase::cGroundVehicleEngineSoundBase()
    : mIdleLoopSoundBase(0), mIdleLoopSoundBaseUnderwater(0), mIdleLoopVolumeCurve(0), mIdleLoopVolumeCurveController(0),
      mIdleLoopPitchCurve(0), mIdleLoopPitchCurveController(0), mEngineLoop1SoundBase(0), mEngineLoop1SoundBaseUnderwater(0),
      mEngineLoop1VolumeCurve(0), mEngineLoop1VolumeCurveController(0), mEngineLoop1PitchCurve(0),
      mEngineLoop1PitchCurveController(0), mEngineLoop1OffGroundPitchModifier(0.0f), mEngineLoop1OffGroundHeight(0.0f),
      mEngineLoop2SoundBase(0), mEngineLoop2SoundBaseUnderwater(0), mEngineLoop2PitchCurve(0),
      mEngineLoop2VolumeCurveController(0), mEngineLoop2VolumeCurve(0), mEngineLoop2PitchCurveController(0),
      mEngineLoop2OffGroundPitchModifier(0.0f), mEngineLoop2OffGroundHeight(0.0f), mRumbleLoopVolumeCurve(0),
      mRumbleLoopVolumeCurveController(0), mRumbleLoopPitchCurve(0), mRumbleLoopPitchCurveController(0), mGearChangeCount(0),
      mGearChangeSoundBase(0), mGearChangeController(0), mMaxPowerIncreasePerSecond(0.5f), mMaxPowerDecreasePerSecond(0.5f),
      mReversePowerMultiplier(0.5f), mWakeLoopSoundBase(0), mWakeDelayFactor(0.5f), mSpeedForMaxWake(10.0f),
      mUnderwaterFadeTime(1.0f) {
    for (int i = 0; i < 5; i++) {
        mGearChangeValues[i] = 0.0f;
    }
    for (int i = 0; i < 27; i++) {
        mRumbleLoopSoundBase[i] = 0;
    }
}

int cGroundVehicleEngineSoundBase::getPool() {
    return 0;
}

void cGroundVehicleEngineSoundBase::endCreate() {
}

inline void cGroundVehicleEngineSoundBase::countGearChanges() {
    mGearChangeCount = 0;
    for (int i = 0; i < 5; i++) {
        if (mGearChangeValues[i] > 0.0f) {
            mGearChangeCount++;
        }
    }
}

void cGroundVehicleEngineSoundBase::onLevelLoaded() {
    countGearChanges();
    // scans for duplicate rumble loops and keeps no result
    for (u32 i = 0; i < 27; i++) {
        for (int j = i; j >= 0; j--) {
            if (i != j && mRumbleLoopSoundBase[i] == mRumbleLoopSoundBase[j]) {
                break;
            }
        }
    }
}

void cGroundVehicleEngineSoundBase::onPropertyChanged(const cFxString& name, int index) {
    if (name.mpRep == cFxString("mGearChangeValues").mpRep) {
        countGearChanges();
    }
}

// The idle loop and the rumble loop read the pitch controller for both curves.
extern "C" f32 groundEngineSoundGetIdleLoopVolume(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1) {
    if (engine->mIdleLoopPitchCurveController == 0) {
        f32 volume = engine->mIdleLoopSoundBase->mVolume;
        f32 value = soundCurveEvaluate(engine->mIdleLoopVolumeCurve, input0);
        value *= volume;
        return value;
    }
    f32 volume = engine->mIdleLoopSoundBase->mVolume;
    f32 value = soundCurveEvaluate(engine->mIdleLoopVolumeCurve, input1);
    value *= volume;
    return value;
}

extern "C" f32 groundEngineSoundGetIdleLoopPitch(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1) {
    if (engine->mIdleLoopPitchCurveController == 0) {
        return soundCurveEvaluate(engine->mIdleLoopPitchCurve, input0);
    }
    return soundCurveEvaluate(engine->mIdleLoopPitchCurve, input1);
}

extern "C" f32 groundEngineSoundGetRumbleLoopVolume(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1) {
    if (engine->mRumbleLoopPitchCurveController == 0) {
        return soundCurveEvaluate(engine->mRumbleLoopVolumeCurve, input0);
    }
    return soundCurveEvaluate(engine->mRumbleLoopVolumeCurve, input1);
}

extern "C" f32 groundEngineSoundGetRumbleLoopPitch(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1) {
    if (engine->mRumbleLoopPitchCurveController == 0) {
        return soundCurveEvaluate(engine->mRumbleLoopPitchCurve, input0);
    }
    return soundCurveEvaluate(engine->mRumbleLoopPitchCurve, input1);
}

extern "C" f32 groundEngineSoundGetEngineLoop1Volume(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1) {
    if (engine->mEngineLoop1VolumeCurveController == 0) {
        f32 volume = engine->mEngineLoop1SoundBase->mVolume;
        f32 value = soundCurveEvaluate(engine->mEngineLoop1VolumeCurve, input0);
        value *= volume;
        return value;
    }
    f32 volume = engine->mEngineLoop1SoundBase->mVolume;
    f32 value = soundCurveEvaluate(engine->mEngineLoop1VolumeCurve, input1);
    value *= volume;
    return value;
}

extern "C" f32 groundEngineSoundGetEngineLoop1Pitch(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1) {
    if (engine->mEngineLoop1PitchCurveController == 0) {
        return soundCurveEvaluate(engine->mEngineLoop1PitchCurve, input0);
    }
    return soundCurveEvaluate(engine->mEngineLoop1PitchCurve, input1);
}

extern "C" f32 groundEngineSoundGetEngineLoop2Volume(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1) {
    if (engine->mEngineLoop2VolumeCurveController == 0) {
        f32 volume = engine->mEngineLoop2SoundBase->mVolume;
        f32 value = soundCurveEvaluate(engine->mEngineLoop2VolumeCurve, input0);
        value *= volume;
        return value;
    }
    f32 volume = engine->mEngineLoop2SoundBase->mVolume;
    f32 value = soundCurveEvaluate(engine->mEngineLoop2VolumeCurve, input1);
    value *= volume;
    return value;
}

extern "C" f32 groundEngineSoundGetEngineLoop2Pitch(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1) {
    if (engine->mEngineLoop2PitchCurveController == 0) {
        return soundCurveEvaluate(engine->mEngineLoop2PitchCurve, input0);
    }
    return soundCurveEvaluate(engine->mEngineLoop2PitchCurve, input1);
}

// The controller picks the pair: input0 and previous0, or input1 and previous1.
extern "C" bool groundEngineSoundHasCrossedGearChange(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1, f32 previous0, f32 previous1) {
    if (engine->mGearChangeSoundBase && engine->mGearChangeCount) {
        f32 current;
        f32 previous;
        if (engine->mGearChangeController == 0) {
            previous = previous0;
            current = input0;
        } else {
            previous = previous1;
            current = input1;
        }
        if (previous < current) {
            for (int i = 0; i < 5; i++) {
                f32 value = engine->mGearChangeValues[i];
                if (previous < value && current >= value) {
                    return true;
                }
            }
        } else if (previous > current) {
            for (int i = 0; i < 5; i++) {
                f32 value = engine->mGearChangeValues[i];
                if (previous >= value && current < value) {
                    return true;
                }
            }
        }
    }
    return false;
}

extern "C" cSoundBase* groundEngineSoundGetRumbleLoop(cGroundVehicleEngineSoundBase* engine, s8 index) {
    if (index > -1 && index < 27) {
        return engine->mRumbleLoopSoundBase[index];
    }
    return 0;
}

cSurfaceVehicleSoundBase::cSurfaceVehicleSoundBase()
    : mOnFireScreamSoundBase(0), mSkidSoundBase(0), mBurningLoopSoundBase(0), mKilledSoundBase(0), mTurretMovingSoundBase(0),
      mBarrelMovingSoundBase(0), mSkidFrequency(0.5f), mSuspensionSpringSoundBase(0), mSuspensionSpringVolumeCurve(0),
      mRattleSoundBase(0), mRattleVolumeCurve(0), mGroundVehicleEngineSoundBase(0) {
}

int cSurfaceVehicleSoundBase::getPool() {
    return 0;
}

void cSurfaceVehicleSoundBase::endCreate() {
}

void cSurfaceVehicleSoundBase::onLevelLoaded() {
}

extern "C" f32 surfaceVehicleSoundGetSpringVolume(cSurfaceVehicleSoundBase* sound, f32 input) {
    if (sound->mSuspensionSpringVolumeCurve) {
        return soundCurveEvaluate(sound->mSuspensionSpringVolumeCurve, input);
    }
    return 1.0f;
}

extern "C" f32 surfaceVehicleSoundGetRattleVolume(cSurfaceVehicleSoundBase* sound, f32 input) {
    if (sound->mRattleVolumeCurve) {
        return soundCurveEvaluate(sound->mRattleVolumeCurve, input);
    }
    return 1.0f;
}

cGroundVehicleEngineSoundBase::~cGroundVehicleEngineSoundBase() {
}

// The static initialiser: the enum type of the curve controllers, then each class's name, type list,
// descriptor, "Default" group and property definitions.
static cEnumDescriptor sCurveController("eCurveController", cEnumValue("ECC_POWER", 0) | cEnumValue("ECC_SPEED", 1));

REFLECT_STATICS(cGroundVehicleEngineSoundBase, cBase, cGroundVehicleEngineSoundBase::create, (cTypeLink(0)))

REFLECT_REGISTRAR(cGroundVehicleEngineSoundRegistrar, sGroundVehicleEngineSoundRegistrar)

#define ENGINE_PROPERTY(DefClass, TypeName, Member, Count) \
    REFLECT_PROPERTY(DefClass, cGroundVehicleEngineSoundBase, TypeName, Member, Count, 4)
#define ENGINE_FLOAT(Member, Count) ENGINE_PROPERTY(cSFloatPropertyDef, "sFloat", Member, Count)

inline cGroundVehicleEngineSoundRegistrar::cGroundVehicleEngineSoundRegistrar() {
    ENGINE_PROPERTY(cObjectPropertyDef, "cSoundBase", mIdleLoopSoundBase, 1);
    ENGINE_PROPERTY(cObjectPropertyDef, "cSoundBase", mEngineLoop1SoundBase, 1);
    ENGINE_PROPERTY(cObjectPropertyDef, "cSoundBase", mEngineLoop2SoundBase, 1);
    ENGINE_PROPERTY(cObjectPropertyDef, "cSoundBase", mIdleLoopSoundBaseUnderwater, 1);
    ENGINE_PROPERTY(cObjectPropertyDef, "cSoundBase", mEngineLoop1SoundBaseUnderwater, 1);
    ENGINE_PROPERTY(cObjectPropertyDef, "cSoundBase", mEngineLoop2SoundBaseUnderwater, 1);
    ENGINE_PROPERTY(cObjectPropertyDef, "cSoundCurve", mIdleLoopVolumeCurve, 1);
    ENGINE_PROPERTY(cObjectPropertyDef, "cSoundCurve", mIdleLoopPitchCurve, 1);
    ENGINE_PROPERTY(cObjectPropertyDef, "cSoundCurve", mEngineLoop1VolumeCurve, 1);
    ENGINE_PROPERTY(cObjectPropertyDef, "cSoundCurve", mEngineLoop1PitchCurve, 1);
    ENGINE_PROPERTY(cObjectPropertyDef, "cSoundCurve", mEngineLoop2VolumeCurve, 1);
    ENGINE_PROPERTY(cObjectPropertyDef, "cSoundCurve", mEngineLoop2PitchCurve, 1);
    ENGINE_PROPERTY(cEnumPropertyDef, "eCurveController", mIdleLoopVolumeCurveController, 1);
    ENGINE_PROPERTY(cEnumPropertyDef, "eCurveController", mIdleLoopPitchCurveController, 1);
    ENGINE_PROPERTY(cEnumPropertyDef, "eCurveController", mEngineLoop1VolumeCurveController, 1);
    ENGINE_PROPERTY(cEnumPropertyDef, "eCurveController", mEngineLoop1PitchCurveController, 1);
    ENGINE_PROPERTY(cEnumPropertyDef, "eCurveController", mEngineLoop2VolumeCurveController, 1);
    ENGINE_PROPERTY(cEnumPropertyDef, "eCurveController", mEngineLoop2PitchCurveController, 1);
    ENGINE_FLOAT(mEngineLoop1OffGroundPitchModifier, 1);
    ENGINE_FLOAT(mEngineLoop1OffGroundHeight, 1);
    ENGINE_FLOAT(mEngineLoop2OffGroundPitchModifier, 1);
    ENGINE_FLOAT(mEngineLoop2OffGroundHeight, 1);
    ENGINE_PROPERTY(cEnumPropertyDef, "eCurveController", mGearChangeController, 1);
    ENGINE_PROPERTY(cObjectPropertyDef, "cSoundBase", mGearChangeSoundBase, 1);
    ENGINE_FLOAT(mGearChangeValues, 5);
    ENGINE_PROPERTY(cObjectPropertyDef, "cSoundBase", mWakeLoopSoundBase, 1);
    ENGINE_FLOAT(mWakeDelayFactor, 1);
    ENGINE_FLOAT(mSpeedForMaxWake, 1);
    ENGINE_FLOAT(mUnderwaterFadeTime, 1);

    static cPropertyGroup sRumbleGroup(cFxString("rumbleData"), cFxStringBuf("Data describing ground rumble"),
                                       &cGroundVehicleEngineSoundBase::sClass);
    ENGINE_PROPERTY(cObjectPropertyDef, "cSoundBase", mRumbleLoopSoundBase, 27);
    ENGINE_PROPERTY(cObjectPropertyDef, "cSoundCurve", mRumbleLoopVolumeCurve, 1);
    ENGINE_PROPERTY(cObjectPropertyDef, "cSoundCurve", mRumbleLoopPitchCurve, 1);
    ENGINE_PROPERTY(cEnumPropertyDef, "eCurveController", mRumbleLoopVolumeCurveController, 1);
    ENGINE_PROPERTY(cEnumPropertyDef, "eCurveController", mRumbleLoopPitchCurveController, 1);
    static cPropertyGroupEnd sRumbleEnd;

    ENGINE_PROPERTY(cSFloatPropertyDef, "sFloat32", mMaxPowerIncreasePerSecond, 1);
    ENGINE_PROPERTY(cSFloatPropertyDef, "sFloat32", mMaxPowerDecreasePerSecond, 1);
    ENGINE_PROPERTY(cSFloatPropertyDef, "sFloat32", mReversePowerMultiplier, 1);
}

REFLECT_STATICS(cSurfaceVehicleSoundBase, cBase, 0, (cTypeLink(0)))

REFLECT_REGISTRAR(cSurfaceVehicleSoundRegistrar, sSurfaceVehicleSoundRegistrar)

#define SURFACE_PROPERTY(DefClass, TypeName, Member) \
    REFLECT_PROPERTY(DefClass, cSurfaceVehicleSoundBase, TypeName, Member, 1, 4)

inline cSurfaceVehicleSoundRegistrar::cSurfaceVehicleSoundRegistrar() {
    SURFACE_PROPERTY(cObjectPropertyDef, "cSoundBase", mKilledSoundBase);
    SURFACE_PROPERTY(cObjectPropertyDef, "cSoundBase", mOnFireScreamSoundBase);
    SURFACE_PROPERTY(cObjectPropertyDef, "cSoundBase", mSkidSoundBase);
    SURFACE_PROPERTY(cObjectPropertyDef, "cSoundBase", mBurningLoopSoundBase);
    SURFACE_PROPERTY(cObjectPropertyDef, "cSoundBase", mTurretMovingSoundBase);
    SURFACE_PROPERTY(cObjectPropertyDef, "cSoundBase", mBarrelMovingSoundBase);
    SURFACE_PROPERTY(cObjectPropertyDef, "cSoundBase", mRattleSoundBase);
    SURFACE_PROPERTY(cObjectPropertyDef, "cSoundCurve", mRattleVolumeCurve);
    SURFACE_PROPERTY(cObjectPropertyDef, "cSoundBase", mSuspensionSpringSoundBase);
    SURFACE_PROPERTY(cObjectPropertyDef, "cSoundCurve", mSuspensionSpringVolumeCurve);
    SURFACE_PROPERTY(cSFloatPropertyDef, "sFloat", mSkidFrequency);
    SURFACE_PROPERTY(cObjectPropertyDef, "cGroundVehicleEngineSoundBase", mGroundVehicleEngineSoundBase);
}
