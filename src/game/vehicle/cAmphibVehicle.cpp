// cAirVehicleSounds (the sounds of a cAirVehicle), cAmphibVehicleBase and cAmphibVehicle: reflection boilerplate, factories,
// constructors and the static property tables.
#include "game/cAirVehicleSounds.h"
#include "game/cAirVehicleSoundBase.h"
#include "game/cAirVehicleEngineSoundBase.h"
#include "game/cAmphibVehicleBase.h"
#include "game/cAmphibVehicle.h"
#include "game/cMovingUnit.h"
#include "game/cUnitCarrier.h"
#include "game/cSurfaceVehicleBase.h"
#include "game/cSurfaceVehiclePhysicsBase.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cSceneRenderer.h"
#include "game/cUnitBase.h"
#include "game/net/cMsgClassId.h"
#include "game/cAmphibVehicleNetState.h"
#include "game/ReflectObject.h"
#include "game/cSoundBase.h"
#include "game/net/cGame.h"
#include "game/net/game_globals.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cObjectPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#pragma sym on
#include "game/cSFloatPropertyDef.h"
#pragma sym off
#include "game/cMemTag.h"
#include "game/cWaterVehicleSounds.h"
#include "game/soundEngine.h"

#pragma sym on

void amphibKeepVehicleCalls(cAmphibVehicle* vehicle) {
    vehicle->onEmptied();
    vehicle->getMass();
    vehicle->updateFlightPhysics();
    vehicle->getPhysicsController();
}

cAirVehicleSounds::cAirVehicleSounds(cAirVehicleSoundBase* base) {
    mpBase = base;
    mHandle04 = 0;
    mHandle08 = 0;
    mExtraLoopHandle = 0;
    mCurveInput[0] = 0.0f;
    mCurveInput[1] = 0.0f;
    mIdleHandle = 0;
    mEngineLoop1Handle = 0;
    mEngineLoop2Handle = 0;
    mAirLoopHandle = 0;
    mLandingGearDownHandle = 0;
    mLandingGearUpHandle = 0;
    mLandingGearLoopHandle = 0;
    mpSourcePosition = 0;
}

cAirVehicleSounds::~cAirVehicleSounds() {
    release();
}

void cAirVehicleSounds::release() {
    soundHandleMuteLoopOrLetPlayOut(&mIdleHandle);
    soundHandleMuteLoopOrLetPlayOut(&mEngineLoop1Handle);
    soundHandleMuteLoopOrLetPlayOut(&mEngineLoop2Handle);
    soundHandleMuteLoopOrLetPlayOut(&mAirLoopHandle);
    soundHandleMuteLoopOrLetPlayOut(&mHandle04);
    soundHandleMuteLoopOrLetPlayOut(&mHandle08);
    soundHandleMuteLoopOrLetPlayOut(&mLandingGearUpHandle);
    soundHandleMuteLoopOrLetPlayOut(&mLandingGearDownHandle);
    soundHandleMuteLoopOrLetPlayOut(&mLandingGearLoopHandle);
}

void cAirVehicleSounds::playLandingGearDown(const sVector4* position) {
    if (mpBase) {
        if (!mLandingGearDownHandle && mpBase->mLandingGearDownSoundBase) {
            mLandingGearDownHandle = soundPlay(mpBase->mLandingGearDownSoundBase, 'AVE2', &mLandingGearDownHandle,
                                                 position, soundClearOwnerHandle, 0, 0, 0);
        }
        soundHandleMuteLoopOrLetPlayOut(&mLandingGearUpHandle);
        startLandingGearLoop(position);
    }
}

void cAirVehicleSounds::playLandingGearUp(const sVector4* position) {
    if (mpBase) {
        if (!mLandingGearUpHandle && mpBase->mLandingGearUpSoundBase) {
            mLandingGearUpHandle = soundPlay(mpBase->mLandingGearUpSoundBase, 'AVE3', &mLandingGearUpHandle, position,
                                               soundClearOwnerHandle, 0, 0, 0);
        }
        soundHandleMuteLoopOrLetPlayOut(&mLandingGearDownHandle);
        startLandingGearLoop(position);
    }
}

void cAirVehicleSounds::startLandingGearLoop(const sVector4* position) {
    if (mpBase) {
        if (!mLandingGearLoopHandle && mpBase->mLandingGearLoopSoundBase) {
            mLandingGearLoopHandle = soundPlay(mpBase->mLandingGearLoopSoundBase, 'AVE4', &mLandingGearLoopHandle,
                                                 position, soundClearOwnerHandle, 0, 0, 0);
        }
    }
}

void cAirVehicleSounds::stopLandingGearLoop() {
    soundHandleMuteLoopOrLetPlayOut(&mLandingGearLoopHandle);
}

void cAirVehicleSounds::updateEngine(const sVector4* position) {
    if (!mpBase) {
        return;
    }
    cAirVehicleEngineSoundBase* engine = mpBase->mAirVehicleEngineSoundBase;
    if (!engine) {
        return;
    }
    cSoundBase* idle = engine->mIdleLoopSoundBase;
    cSoundBase* loop1 = engine->mEngineLoop1SoundBase;
    cSoundBase* loop2 = engine->mEngineLoop2SoundBase;
    cSoundBase* air = engine->mAirLoopSoundBase;

    if (idle) {
        f32 volume = airEngineSoundGetIdleLoopVolume(engine, mCurveInput[0], mCurveInput[1]);
        f32 pitch = airEngineSoundGetIdleLoopPitch(engine, mCurveInput[0], mCurveInput[1]);
        if (volume > 0.0f && !mIdleHandle) {
            if (idle && idle->mHasLoop) {
                mIdleHandle = soundPlay(idle, 'AVE5', 0, position, 0, 0, 0, 0);
            }
        } else if (volume <= 0.0f && mIdleHandle) {
            soundHandleRelease(&mIdleHandle);
        }
        if (mIdleHandle) {
            soundSetVoiceVolume(mIdleHandle, volume);
            soundVoiceSetPitch(mIdleHandle, pitch);
        }
    }
    if (loop1) {
        f32 volume = airEngineSoundGetEngineLoop1Volume(engine, mCurveInput[0], mCurveInput[1]);
        f32 pitch = airEngineSoundGetEngineLoop1Pitch(engine, mCurveInput[0], mCurveInput[1]);
        if (volume > 0.0f && !mEngineLoop1Handle) {
            if (loop1 && loop1->mHasLoop) {
                mEngineLoop1Handle = soundPlay(loop1, 'AVE6', 0, position, 0, 0, 0, 0);
            }
        } else if (volume <= 0.0f && mEngineLoop1Handle) {
            soundHandleRelease(&mEngineLoop1Handle);
        }
        if (mEngineLoop1Handle) {
            soundSetVoiceVolume(mEngineLoop1Handle, volume);
            soundVoiceSetPitch(mEngineLoop1Handle, pitch);
        }
    }
    if (loop2) {
        f32 volume = airEngineSoundGetEngineLoop2Volume(engine, mCurveInput[0], mCurveInput[1]);
        f32 pitch = airEngineSoundGetEngineLoop2Pitch(engine, mCurveInput[0], mCurveInput[1]);
        if (volume > 0.0f && !mEngineLoop2Handle) {
            if (loop2 && loop2->mHasLoop) {
                mEngineLoop2Handle = soundPlay(loop2, 'AVE7', 0, position, 0, 0, 0, 0);
            }
        } else if (volume <= 0.0f && mEngineLoop2Handle) {
            soundHandleRelease(&mEngineLoop2Handle);
        }
        if (mEngineLoop2Handle) {
            soundSetVoiceVolume(mEngineLoop2Handle, volume);
            soundVoiceSetPitch(mEngineLoop2Handle, pitch);
        }
    }
    if (air) {
        f32 volume = airEngineSoundGetAirLoopVolume(engine, mCurveInput[0], mCurveInput[1]);
        f32 pitch = airEngineSoundGetAirLoopPitch(engine, mCurveInput[0], mCurveInput[1]);
        if (volume > 0.0f && !mAirLoopHandle) {
            if (air && air->mHasLoop) {
                mAirLoopHandle = soundPlay(air, 'AVE8', 0, position, 0, 0, 0, 0);
            }
        } else if (volume <= 0.0f && mAirLoopHandle) {
            soundHandleRelease(&mAirLoopHandle);
        }
        if (mAirLoopHandle) {
            soundSetVoiceVolume(mAirLoopHandle, volume);
            soundVoiceSetPitch(mAirLoopHandle, pitch);
        }
    }
}

void cAmphibVehicleBase::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cAmphibVehicleBase::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cAmphibVehicleBase::create(const cObjectCreateArgs* args) {
    cAmphibVehicleBase* object = new (gReflectedTag, getPool()) cAmphibVehicleBase;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cAmphibVehicleBase::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cSurfaceVehicleBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cAmphibVehicleBase, cSurfaceVehicleBase)

const cClassDescriptor* cAmphibVehicleBase::getClass() const {
    return &sClass;
}

const cFxString* cAmphibVehicleBase::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cAmphibVehicleBase, cSurfaceVehicleBase)

int cAmphibVehicleBase::getPool() {
    return 0;
}

void cAmphibVehicleBase::endCreate() {
}

void cAmphibVehicleBase::onLevelLoaded() {
    cSurfaceVehicleBase::onLevelLoaded();
}

cAmphibVehicleBase::cAmphibVehicleBase() {
}

void cAmphibVehicle::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cAmphibVehicle::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cAmphibVehicle::create(const cObjectCreateArgs* args) {
    cAmphibVehicle* object = new (gReflectedTag, getPool()) cAmphibVehicle;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cAmphibVehicle::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cSurfaceVehicle::isKindOf(descriptor);
}

REFLECT_RESOLVE(cAmphibVehicle, cSurfaceVehicle)

const cClassDescriptor* cAmphibVehicle::getClass() const {
    return &sClass;
}

const cFxString* cAmphibVehicle::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cAmphibVehicle, cSurfaceVehicle)

cAmphibVehicle::cAmphibVehicle() : mController((cMovingUnit*)this) {
    mBase = 0;
    if (gGame.mIsNetworkGame) {
        mpNetSender = new (gLevelTag, 0) cAmphibVehicleNetState(this);
    }
}

void cAmphibVehicle::onLevelLoaded() {
    mpTypeData = mBase;
    cSurfaceVehicle::onLevelLoaded();
}

int cAmphibVehicle::getTargetClassMask() {
    return 5;
}

// the shared inline functions, included before the statics
#include "game/cAmphibVehicleImpl_cUnitCarrier.h"
#include "game/cAmphibVehicleImpl_cSurfaceVehicle.h"
#include "game/cAmphibVehicleImpl_cUnit.h"
#include "game/cAmphibVehicleImpl_cAmphibVehicle.h"
#include "game/cAmphibVehicleImpl_dtor.h"

// ---- reflection statics and property tables ----
REFLECT_STATICS(cAmphibVehicleBase, cSurfaceVehicleBase, cAmphibVehicleBase::create,
                cTypeLink("cSurfaceVehicleBase") | cTypeLink("cGroundVehiclePhysicsBase") | cTypeLink("cGroundVehicleSoundBase")
                    | cTypeLink("cNodeHierarchy") | cTypeLink("cSimpleTequilaTaggedEffectBase")
                    | cTypeLink("cImpactTableTaggedEffectBase") | cTypeLink("cSeatBase") | cTypeLink("cSprite"))

REFLECT_REGISTRAR(cAmphibVehicleBaseRegistrar, sAmphibVehicleBaseProperties)

inline cAmphibVehicleBaseRegistrar::cAmphibVehicleBaseRegistrar() {
    static cPropertyGroup sNormal(cFxString("NormalControls"), cFxStringBuf("Normal Scroll Region Controls"),
                                  &cAmphibVehicleBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cAmphibVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegion, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAmphibVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionUp, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAmphibVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionDown, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cAmphibVehicleBase, "sFloat", mRevConCameraAngleUp, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cAmphibVehicleBase, "sFloat", mRevConCameraAngleDown, 1, 4);
    static cPropertyGroupEnd sNormalEnd;

    static cPropertyGroup sAdvanced(cFxString("AdvancedControls"), cFxStringBuf("Advanced Scroll Region Controls"),
                                    &cAmphibVehicleBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cAmphibVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionAdvanced, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAmphibVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionUpAdvanced, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAmphibVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionDownAdvanced, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cAmphibVehicleBase, "sFloat", mRevConCameraAngleUpAdvanced, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cAmphibVehicleBase, "sFloat", mRevConCameraAngleDownAdvanced, 1, 4);
    static cPropertyGroupEnd sAdvancedEnd;

    REFLECT_PROPERTY(cEnumPropertyDef, cAmphibVehicleBase, "eBoolean", mDisableStrafeWhenNotLocked, 1, 4);

    static cPropertyGroup sPathfinding(cFxString("PATHFINDING"), cFxStringBuf("Pathfinding parameters"),
                                       &cAmphibVehicleBase::sClass);
    REFLECT_PROPERTY(cEnumPropertyDef, cAmphibVehicleBase, "ePathingGradient", mPathFindingMaxGradient, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cAmphibVehicleBase, "ePathingWaterDepth", mPathFindingMinWaterDepth, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cAmphibVehicleBase, "ePathingWaterDepth", mPathFindingMaxWaterDepth, 1, 4);
    static cPropertyGroupEnd sPathfindingEnd;
}

REFLECT_STATICS(cAmphibVehicle, cSurfaceVehicle, cAmphibVehicle::create,
                cTypeLink("cAmphibVehicleBase") | cTypeLink("cTroop") | cTypeLink("cHorse"))

REFLECT_REGISTRAR(cAmphibVehicleRegistrar, sAmphibVehicleProperties)

inline cAmphibVehicleRegistrar::cAmphibVehicleRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cAmphibVehicle, "cAmphibVehicleBase", mBase, 1, 4);
}

// the this-adjusting thunks of the secondary tables
