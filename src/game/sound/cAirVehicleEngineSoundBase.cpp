// cAirVehicleEngineSoundBase and cAirVehicleSoundBase: the sound tables of an air vehicle (the reflected classes, the
// enum eAirVehicleCurveController and the curve readers), and the static initialiser.
#include "game/cAirVehicleEngineSoundBase.h"
#include "game/cAirVehicleSoundBase.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cEnumDescriptor.h"
#include "game/cMemTag.h"
#include "game/cSoundCurve.h"

void cAirVehicleEngineSoundBase::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cAirVehicleEngineSoundBase::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cAirVehicleEngineSoundBase::create(const cObjectCreateArgs* args) {
    cAirVehicleEngineSoundBase* object = new (gReflectedTag, getPool()) cAirVehicleEngineSoundBase;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cAirVehicleEngineSoundBase::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cAirVehicleEngineSoundBase, cBase)

const cClassDescriptor* cAirVehicleEngineSoundBase::getClass() const {
    return &sClass;
}

const cFxString* cAirVehicleEngineSoundBase::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cAirVehicleEngineSoundBase, cBase)

void cAirVehicleSoundBase::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cAirVehicleSoundBase::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cAirVehicleSoundBase::create(const cObjectCreateArgs* args) {
    cAirVehicleSoundBase* object = new (gReflectedTag, getPool()) cAirVehicleSoundBase;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cAirVehicleSoundBase::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cAirVehicleSoundBase, cBase)

const cClassDescriptor* cAirVehicleSoundBase::getClass() const {
    return &sClass;
}

const cFxString* cAirVehicleSoundBase::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cAirVehicleSoundBase, cBase)

cAirVehicleEngineSoundBase::cAirVehicleEngineSoundBase()
    : mIdleLoopSoundBase(0), mIdleLoopVolumeCurve(0), mIdleLoopVolumeCurveController(0), mIdleLoopPitchCurve(0),
      mIdleLoopPitchCurveController(0), mEngineLoop1SoundBase(0), mEngineLoop1VolumeCurve(0), mEngineLoop1PitchCurve(0),
      mEngineLoop2SoundBase(0), mEngineLoop2PitchCurve(0), mEngineLoop2VolumeCurve(0), mEngineLoopVolumeCurveController(0),
      mEngineLoopPitchCurveController(0), mAirLoopSoundBase(0), mAirLoopVolumeCurve(0), mAirLoopVolumeCurveController(1),
      mAirLoopPitchCurve(0), mAirLoopPitchCurveController(1) {
}

int cAirVehicleEngineSoundBase::getPool() {
    return 0;
}

void cAirVehicleEngineSoundBase::endCreate() {
}

void cAirVehicleEngineSoundBase::onLevelLoaded() {
}

extern "C" f32 airEngineSoundGetIdleLoopVolume(cAirVehicleEngineSoundBase* engine, f32 input0, f32 input1) {
    return airEngineSoundReadCurve(engine, engine->mIdleLoopVolumeCurve, engine->mIdleLoopVolumeCurveController, input0, input1);
}

extern "C" f32 airEngineSoundGetIdleLoopPitch(cAirVehicleEngineSoundBase* engine, f32 input0, f32 input1) {
    return airEngineSoundReadCurve(engine, engine->mIdleLoopPitchCurve, engine->mIdleLoopPitchCurveController, input0, input1);
}

extern "C" f32 airEngineSoundGetEngineLoop1Volume(cAirVehicleEngineSoundBase* engine, f32 input0, f32 input1) {
    return airEngineSoundReadCurve(engine, engine->mEngineLoop1VolumeCurve, engine->mEngineLoopVolumeCurveController, input0, input1);
}

extern "C" f32 airEngineSoundGetEngineLoop1Pitch(cAirVehicleEngineSoundBase* engine, f32 input0, f32 input1) {
    return airEngineSoundReadCurve(engine, engine->mEngineLoop1PitchCurve, engine->mEngineLoopPitchCurveController, input0, input1);
}

extern "C" f32 airEngineSoundGetEngineLoop2Volume(cAirVehicleEngineSoundBase* engine, f32 input0, f32 input1) {
    return airEngineSoundReadCurve(engine, engine->mEngineLoop2VolumeCurve, engine->mEngineLoopVolumeCurveController, input0, input1);
}

extern "C" f32 airEngineSoundGetEngineLoop2Pitch(cAirVehicleEngineSoundBase* engine, f32 input0, f32 input1) {
    return airEngineSoundReadCurve(engine, engine->mEngineLoop2PitchCurve, engine->mEngineLoopPitchCurveController, input0, input1);
}

extern "C" f32 airEngineSoundGetAirLoopVolume(cAirVehicleEngineSoundBase* engine, f32 input0, f32 input1) {
    return airEngineSoundReadCurve(engine, engine->mAirLoopVolumeCurve, engine->mAirLoopVolumeCurveController, input0, input1);
}

extern "C" f32 airEngineSoundGetAirLoopPitch(cAirVehicleEngineSoundBase* engine, f32 input0, f32 input1) {
    return airEngineSoundReadCurve(engine, engine->mAirLoopPitchCurve, engine->mAirLoopPitchCurveController, input0, input1);
}

// (the engine pointer is not read)
extern "C" f32 airEngineSoundReadCurve(cAirVehicleEngineSoundBase*, cSoundCurve* curve, u32 controller, f32 input0, f32 input1) {
    if (curve) {
        if (controller == 0) {
            return soundCurveEvaluate(curve, input0);
        }
        return soundCurveEvaluate(curve, input1);
    }
    return 1.0f;
}

cAirVehicleSoundBase::cAirVehicleSoundBase()
    : mBurningLoopSoundBase(0), mKilledSoundBase(0), mTakeOffSoundBase(0), mLandSoundBase(0), mLandingGearUpSoundBase(0),
      mLandingGearDownSoundBase(0), mLandingGearLoopSoundBase(0), mAirVehicleEngineSoundBase(0) {
}

int cAirVehicleSoundBase::getPool() {
    return 0;
}

void cAirVehicleSoundBase::endCreate() {
}

void cAirVehicleSoundBase::onLevelLoaded() {
}

// ---- reflection statics and property tables ----
// the enum type of the curve controllers, the first static of the unit
static cEnumDescriptor sAirVehicleCurveController("eAirVehicleCurveController",
    cEnumValue("EAVCC_ROTORSPEED", 0) | cEnumValue("EAVCC_SPEED", 1));

REFLECT_STATICS(cAirVehicleEngineSoundBase, cBase, cAirVehicleEngineSoundBase::create, cTypeLink(0))

REFLECT_REGISTRAR(cAirVehicleEngineSoundBaseRegistrar, sAirVehicleEngineSoundBaseProperties)

inline cAirVehicleEngineSoundBaseRegistrar::cAirVehicleEngineSoundBaseRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleEngineSoundBase, "cSoundBase", mIdleLoopSoundBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleEngineSoundBase, "cSoundBase", mEngineLoop1SoundBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleEngineSoundBase, "cSoundBase", mEngineLoop2SoundBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleEngineSoundBase, "cSoundBase", mAirLoopSoundBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleEngineSoundBase, "cSoundCurve", mIdleLoopVolumeCurve, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleEngineSoundBase, "cSoundCurve", mIdleLoopPitchCurve, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleEngineSoundBase, "cSoundCurve", mEngineLoop1VolumeCurve, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleEngineSoundBase, "cSoundCurve", mEngineLoop1PitchCurve, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleEngineSoundBase, "cSoundCurve", mEngineLoop2VolumeCurve, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleEngineSoundBase, "cSoundCurve", mEngineLoop2PitchCurve, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleEngineSoundBase, "cSoundCurve", mAirLoopVolumeCurve, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleEngineSoundBase, "cSoundCurve", mAirLoopPitchCurve, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cAirVehicleEngineSoundBase, "eAirVehicleCurveController", mIdleLoopVolumeCurveController, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cAirVehicleEngineSoundBase, "eAirVehicleCurveController", mIdleLoopPitchCurveController, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cAirVehicleEngineSoundBase, "eAirVehicleCurveController", mEngineLoopVolumeCurveController, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cAirVehicleEngineSoundBase, "eAirVehicleCurveController", mEngineLoopPitchCurveController, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cAirVehicleEngineSoundBase, "eAirVehicleCurveController", mAirLoopVolumeCurveController, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cAirVehicleEngineSoundBase, "eAirVehicleCurveController", mAirLoopPitchCurveController, 1, 4);
}

REFLECT_STATICS(cAirVehicleSoundBase, cBase, cAirVehicleSoundBase::create, cTypeLink(0))

REFLECT_REGISTRAR(cAirVehicleSoundBaseRegistrar, sAirVehicleSoundBaseProperties)

inline cAirVehicleSoundBaseRegistrar::cAirVehicleSoundBaseRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleSoundBase, "cSoundBase", mBurningLoopSoundBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleSoundBase, "cSoundBase", mKilledSoundBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleSoundBase, "cSoundBase", mTakeOffSoundBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleSoundBase, "cSoundBase", mLandSoundBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleSoundBase, "cSoundBase", mLandingGearUpSoundBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleSoundBase, "cSoundBase", mLandingGearDownSoundBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleSoundBase, "cSoundBase", mLandingGearLoopSoundBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehicleSoundBase, "cAirVehicleEngineSoundBase", mAirVehicleEngineSoundBase, 1, 4);
}
