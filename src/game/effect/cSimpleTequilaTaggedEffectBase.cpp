// cSimpleTequilaTaggedEffectBase: tagged effect that plays a Tequila effect scaled by a binding reader, the effect object it
// creates, and the readers (eBindingReadType) an effect can follow.
#include "game/cBindingReader.h"
#include "game/cEffectManager.h"
#include "game/cWorld.h"
#include "game/cWorldObject.h"
#include "game/cLevelSettings.h"
#include "game/cSurfaceVehicle.h"
#include "game/cWaterVehicle.h"
#include "game/cAirVehicle.h"
#include "game/cCharacter.h"
#include "game/cTequilaEffect.h"
#include "game/cTequilaEffectResource.h"
#include "game/tequila.h"
#include "game/sProbeMaterial.h"
#include "game/sVector4.h"
#include "game/cAttachPoint.h"
#include "game/cEnumDescriptor.h"
#include "game/cWriter.h"
#include "game/cFxStringBuf.h"
#include "game/cMemTag.h"
#include "game/cObjectCreateArgs.h"
#include "game/cReflectionManager.h"
#include "game/cClassDescriptor.h"
#include "game/cTypeLink.h"
#include "game/cPropertyGroup.h"
#include "game/cEnumPropertyDef.h"
#include "game/ReflectClass.h"
#include "game/ReflectObject.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"

// The readers: file-local classes, named by their vtables, the value they follow in the comment.
// Bases: cBindingReader (bind: 0), readers that bind to vehicles, readers that bind to objects with a damage interface.
// Declared from the last reader to the first.
namespace {
class cDamageableBindingReader : public cBindingReader {
public:
    virtual int bind(void* source);
};

class cVehicleBindingReader : public cBindingReader {
public:
    virtual int bind(void* source);
};

class cAlwaysOnBindingReader : public cBindingReader {            // ALWAYS_ON
public:
    virtual f32 getValue(cObject* object);
    virtual int bind(void*);
};

class cUnitDamageBindingReader : public cDamageableBindingReader {              // UNIT_DAMAGE
public:
    virtual f32 getValue(cObject* object);
};

class cDamageableBurningBindingReader : public cDamageableBindingReader {              // DAMAGEABLE_BURNING
public:
    virtual f32 getValue(cObject* object);
};

class cVehicleBrakingBindingReader : public cVehicleBindingReader {              // VEHICLE_BRAKING
public:
    virtual f32 getValue(cObject* object);
};

class cVehicleHeadlightBindingReader : public cVehicleBindingReader {              // VEHICLE_HEADLIGHT
public:
    virtual f32 getValue(cObject* object);
};

class cVehicleHeadlightDecalBindingReader : public cVehicleBindingReader {              // VEHICLE_HEADLIGHT_DECAL
public:
    virtual f32 getValue(cObject* object);
};

class cVehicleThrottleBindingReader : public cVehicleBindingReader {              // VEHICLE_THROTTLE
public:
    virtual f32 getValue(cObject* object);
};

class cVehicleDirtBindingReader : public cVehicleBindingReader {              // VEHICLE_DIRT
public:
    virtual f32 getValue(cObject* object);
};

class cVehicleSpeedBindingReader : public cVehicleBindingReader {              // VEHICLE_SPEED
public:
    virtual f32 getValue(cObject* object);
};

class cAmmoPowerBindingReader : public cBindingReader {            // AMMO_POWER
public:
    virtual f32 getValue(cObject* object);
    virtual int bind(void*);
};

class cAirVehicleCloudBindingReader : public cBindingReader {            // AIR_VEHICLE_CLOUD
public:
    virtual f32 getValue(cObject* object);
    virtual int bind(void* source);
};

class cMeleeBlockBindingReader : public cBindingReader {            // MELEE_BLOCK
public:
    virtual f32 getValue(cObject* object);
    virtual int bind(void* source);
};

class cVehicleSprayLeftBindingReader : public cVehicleBindingReader {              // VEHICLE_SPRAY_LEFT
public:
    virtual f32 getValue(cObject* object);
};

class cVehicleSprayRightBindingReader : public cVehicleBindingReader {              // VEHICLE_SPRAY_RIGHT
public:
    virtual f32 getValue(cObject* object);
};

class cWaterVehicleSpeedBindingReader : public cVehicleBindingReader {              // WATER_VEHICLE_SPEED
public:
    virtual f32 getValue(cObject* object);
};

class cWaterVehicleThrottleBindingReader : public cVehicleBindingReader {              // WATER_VEHICLE_THROTTLE
public:
    virtual f32 getValue(cObject* object);
};

class cWaterVehicleSubmergedBindingReader : public cVehicleBindingReader {              // WATER_VEHICLE_SUBMERGED
public:
    virtual f32 getValue(cObject* object);
};

class cLevelDaylightBindingReader : public cBindingReader {            // LEVEL_DAYLIGHT
public:
    virtual f32 getValue(cObject* object);
    virtual int bind(void*);
};

class cLevelNightBindingReader : public cBindingReader {            // LEVEL_NIGHT
public:
    virtual f32 getValue(cObject* object);
    virtual int bind(void*);
};

}

#include "game/cSimpleTequilaTaggedEffectBase.h"
#include "game/cSimpleTequilaTaggedEffect.h"

typedef cSimpleTequilaTaggedEffectBase cTequilaEffectBase;
typedef cSimpleTequilaTaggedEffect cTequilaEffectObject;

extern "C" {

void matrixBuildRightUpForward(sVector4* matrix, const sVector4* direction);      // turns the matrix to face the direction
}

static inline f32 invert(f32 v) {
    return 1.0f - v;
}

void cTequilaEffectBase::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cTequilaEffectBase::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cTequilaEffectBase::create(const cObjectCreateArgs* args) {
    cTequilaEffectBase* object = new (gReflectedTag, getPool()) cTequilaEffectBase;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cTequilaEffectBase::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cTaggedEffectBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cSimpleTequilaTaggedEffectBase, cTaggedEffectBase)

const cClassDescriptor* cTequilaEffectBase::getClass() const {
    return &sClass;
}

const cFxString* cTequilaEffectBase::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cSimpleTequilaTaggedEffectBase, cTaggedEffectBase)

namespace {
extern cBindingReader* sBindingReaders[25];             // defined after the readers
}

cBindingReader* getBindingReader(unsigned char type) {
    if (type < 25) {
        return sBindingReaders[type];
    }
    return 0;
}

f32 cVehicleBrakingBindingReader::getValue(cObject* object) {
    if (object->isKindOf(&cSurfaceVehicle::sClass)) {
        return static_cast<cSurfaceVehicle*>(object)->getBrakingLevel();
    }
    return 0.0f;
}

f32 cVehicleHeadlightBindingReader::getValue(cObject* object) {
    if (object->isKindOf(&cSurfaceVehicle::sClass)) {
        f32 value = static_cast<cSurfaceVehicle*>(object)->getHeadlightLevel();
        if (cLevelSettings* level = gLevelSettings) {
            value = value * invert(level->mDayLight);
        }
        return value;
    }
    return 0.0f;
}

f32 cVehicleHeadlightDecalBindingReader::getValue(cObject*) {
    return 0.0f;
}

f32 cVehicleThrottleBindingReader::getValue(cObject* object) {
    if (object->isKindOf(&cSurfaceVehicle::sClass)) {
        return static_cast<cSurfaceVehicle*>(object)->getThrottleLevel();
    }
    if (object->isKindOf(&cAirVehicle::sClass)) {
        return static_cast<cAirVehicle*>(object)->getThrottleLevel();
    }
    return 0.0f;
}

f32 cVehicleDirtBindingReader::getValue(cObject* object) {
    if (object->isKindOf(&cSurfaceVehicle::sClass)) {
        return static_cast<cSurfaceVehicle*>(object)->getDirtLevel();
    }
    return 0.0f;
}

// the vehicle's speed
f32 cVehicleSpeedBindingReader::getValue(cObject* object) {
    if (object->isKindOf(&cWaterVehicle::sClass)) {
        bool submerged = static_cast<cWaterVehicle*>(object)->mSubmerged > 0.9f;
        if (!submerged) {
            return static_cast<cWaterVehicle*>(object)->getSpeedLevel();
        }
    } else if (object->isKindOf(&cSurfaceVehicle::sClass)) {
        return static_cast<cSurfaceVehicle*>(object)->getSpeedLevel();
    } else if (object->isKindOf(&cAirVehicle::sClass)) {
        return static_cast<cAirVehicle*>(object)->getSpeedLevel();
    }
    return 0.0f;
}

f32 cUnitDamageBindingReader::getValue(cObject* object) {
    if (object->getMaterial()) {
        return object->getMaterial()->getDamageFraction();
    }
    return 0.0f;
}

f32 cDamageableBurningBindingReader::getValue(cObject* object) {
    if (object->getMaterial()) {
        return object->getMaterial()->getFireLevel();
    }
    return 0.0f;
}

f32 cAlwaysOnBindingReader::getValue(cObject*) {
    return 1.0f;
}

f32 cAmmoPowerBindingReader::getValue(cObject*) {
    return 1.0f;
}

int cAirVehicleCloudBindingReader::bind(void* source) {
    cObject* object = static_cast<cObject*>(source);
    if (object->isKindOf(&cUnit::sClass)) {
        return static_cast<cUnit*>(object)->getUnitCategory() == 2;
    }
    return 0;
}

f32 cAirVehicleCloudBindingReader::getValue(cObject* object) {
    if (object->isKindOf(&cAirVehicle::sClass)) {
        return airVehicleUpdateCloudValue(static_cast<cAirVehicle*>(object));
    }
    return 0.0f;
}

int cMeleeBlockBindingReader::bind(void* source) {
    return static_cast<cObject*>(source)->isKindOf(&cCharacter::sClass);
}

f32 cMeleeBlockBindingReader::getValue(cObject* object) {
    if (object->isKindOf(&cCharacter::sClass)) {
        return static_cast<cCharacter*>(object)->mMeleeBlockAmount;
    }
    return 0.0f;
}

f32 cVehicleSprayLeftBindingReader::getValue(cObject* object) {
    if (object->isKindOf(&cWaterVehicle::sClass)) {
        return static_cast<cWaterVehicle*>(object)->mSprayLeft;
    }
    return 0.0f;
}

f32 cVehicleSprayRightBindingReader::getValue(cObject* object) {
    if (object->isKindOf(&cWaterVehicle::sClass)) {
        return static_cast<cWaterVehicle*>(object)->mSprayRight;
    }
    return 0.0f;
}

f32 cWaterVehicleSpeedBindingReader::getValue(cObject* object) {
    if (object->isKindOf(&cWaterVehicle::sClass)) {
        return waterVehicleGetWakeSpeed(static_cast<cWaterVehicle*>(object));
    }
    return 0.0f;
}

f32 cWaterVehicleThrottleBindingReader::getValue(cObject* object) {
    if (object->isKindOf(&cWaterVehicle::sClass)) {
        return waterVehicleGetWakeMotion(static_cast<cWaterVehicle*>(object));
    }
    return 0.0f;
}

f32 cWaterVehicleSubmergedBindingReader::getValue(cObject* object) {
    if (object->isKindOf(&cWaterVehicle::sClass)) {
        return clampByOd(invert(static_cast<cWaterVehicle*>(object)->mSubmerged), 0.0f, 1.0f);
    }
    return 0.0f;
}

f32 cLevelDaylightBindingReader::getValue(cObject*) {
    if (cLevelSettings* level = gLevelSettings) {
        return level->mDayLight;
    }
    return 1.0f;
}

f32 cLevelNightBindingReader::getValue(cObject*) {
    if (cLevelSettings* level = gLevelSettings) {
        return clampByOd(invert(level->mDayLight), 0.0f, 1.0f);
    }
    return 0.0f;
}

cTequilaEffectBase::cSimpleTequilaTaggedEffectBase() {
    mTequilaEffect = 0;
    mBindingReadType = 0;
    mExternalChannel = 0;
}

int cTequilaEffectBase::getPool() {
    return 0;
}

void cTequilaEffectBase::endCreate() {
}

cTaggedEffect* cTequilaEffectBase::createEffect(void* source, cModelNode*) const {
    cBindingReader* reader = getBindingReader(mBindingReadType);
    if (!reader) {
        return 0;
    }
    if (!reader->bind(source)) {
        return 0;
    }
    if (!mTequilaEffect) {
        return 0;
    }
    cTequilaEffectObject* effect = new (gEffectPool) cTequilaEffectObject(this);
    if (effect) {
        effect->mpReader = reader;
    }
    return effect;
}

cTequilaEffectObject::cSimpleTequilaTaggedEffect(const cTequilaEffectBase* owner)
    : mpOwner(owner), mpReader(0), mIntensity(0.0f) {
}

cTequilaEffectObject::~cSimpleTequilaTaggedEffect() {
    stop(0);
}

extern "C" void tequilaParticleSetLightIfKind11(sTequilaParticle* particle, sTequilaLight light) {
    if (particle->mpOwner->getType() == 11) {
        particle->mLight = light;
    }
}

// false (and the flag set) when the particle runs on; kinds tequilaNodeIsEmitterTimelineOrFrame accepts have no say
extern "C" bool tequilaParticleMarkRunning(sTequilaParticle* particle, bool* running) {
    if (!tequilaNodeIsEmitterTimelineOrFrame(particle->mpOwner) && particle->mTimeLeft >= 0.0f) {
        *running = true;
        return false;
    }
    return true;
}

#pragma sym on
#include "game/cSimpleTequilaTaggedEffectBaseImpl.h"

void tequilaParticleGiveLight(sTequilaParticle* particle, sTequilaLight light) {
    tequilaGiveLightToChildren(particle, light);
}

void cTequilaEffectObject::setIntensity(const void* channel, f32 value) {
    mHandle.setIntensity(channel, value);
}

void cTequilaEffectObject::update(cObject* object) {
    if (mpReader && mpAttach && mpOwner->mTequilaEffect) {
        f32 value = mpReader->getValue(object);
        if (value >= 0.01f) {
            if (mIntensity < 0.01f) {
                gEffectManager->start((const cEffectDef*)mpOwner->mTequilaEffect, &mHandle, 0, 0, 0);
            }
            if (mIntensity != value) {
                mHandle.setIntensity(mpOwner->mExternalChannel, value);
            }
            mIntensity = value;
        } else if (mIntensity > 0.0f) {
            mHandle.setIntensity(mpOwner->mExternalChannel, value);
            bool running = false;
            if (mHandle.mpEffect) {
                sTequilaParticle* root = mHandle.mpEffect->mpChild;
                if (root) {
                    tequilaAreChildrenFinished(root, &running);
                    if (!running && !root->mpChildList && root->mpOwner->getType() != 12 && root->mTimeLeft >= 0.0f) {
                        running = true;
                    }
                }
            }
            if (!running) {
                mHandle.stop(0);
                mIntensity = 0.0f;
            } else {
                mIntensity = 0.01f;
            }
        }

        if ((u32)(mpOwner->mBindingReadType - 0x15) <= 3) {
            sVector4 forward = mpAttach->mForward;
            forward.y = 0.0f;
            cAttachPoint attach;
            matrixBuildRightUpForward(&attach.mRight, &forward);
            attach.mPosition.x = mpAttach->mPosition.x;
            f32 waterLevel = gWorld->mWaterLevel;
            attach.mPosition.y = 0.15f + waterLevel;
            attach.mPosition.z = mpAttach->mPosition.z;
            mHandle.setAttachPoint(&attach);
        } else {
            mHandle.setAttachPoint(mpAttach);
        }
        effectHandleInterpolateRenderPosition(&mHandle);

        sTequilaParticle* particle = 0;
        for (sTequilaParticle* it = mpOwner->mTequilaEffect->mpRoot->mpHead; it; it = it->mpNext) {
            if (it->mpFrame == mHandle.mpEffect) {
                particle = it;
                break;
            }
        }
        if (particle) {
            sTequilaLight light = reinterpret_cast<const sTequilaLight&>(static_cast<cWorldObject*>(object)->mLightColour);
            tequilaGiveLightToChildren(particle, light);
        }
    }
}

void cTequilaEffectObject::stop(cObject*) {
    if (mIntensity) {
        mHandle.stop(0);
    }
    mIntensity = 0.0f;
}

cTequilaEffectBase::~cSimpleTequilaTaggedEffectBase() {
}

inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

// The static initialiser
#define ENUM_VALUE(name, value) cEnumValue(name, value)

static sVector4 sZeroVector(0.0f, 0.0f, 0.0f, 0.0f);

static cEnumDescriptor sBindingReadTypeEnum("eBindingReadType",
    ENUM_VALUE("BINDING_DEFAULT", 0) | ENUM_VALUE("ALWAYS_ON", 1) | ENUM_VALUE("VEHICLE_BRAKING", 2)
    | ENUM_VALUE("VEHICLE_THROTTLE", 4) | ENUM_VALUE("VEHICLE_HEADLIGHT", 5) | ENUM_VALUE("VEHICLE_HEADLIGHT_DECAL", 6)
    | ENUM_VALUE("VEHICLE_DIRT", 7) | ENUM_VALUE("UNIT_DAMAGE", 8) | ENUM_VALUE("AMMO_POWER", 9)
    | ENUM_VALUE("VEHICLE_SPEED", 10) | ENUM_VALUE("DAMAGEABLE_BURNING", 11) | ENUM_VALUE("AIR_VEHICLE_CLOUD", 12)
    | ENUM_VALUE("MELEE_BLOCK", 13) | ENUM_VALUE("VEHICLE_SPRAY_LEFT", 14) | ENUM_VALUE("VEHICLE_SPRAY_RIGHT", 15)
    | ENUM_VALUE("WATER_VEHICLE_SPEED", 16) | ENUM_VALUE("WATER_VEHICLE_THROTTLE", 17) | ENUM_VALUE("LEVEL_DAYLIGHT", 18)
    | ENUM_VALUE("LEVEL_NIGHT", 19) | ENUM_VALUE("WATER_VEHICLE_SUBMERGED", 20) | ENUM_VALUE("ALWAYS_ON_STICKTOWATER", 21)
    | ENUM_VALUE("WATER_VEHICLE_SPEED_STICKTOWATER", 22) | ENUM_VALUE("WATER_VEHICLE_THROTTLE_STICKTOWATER", 23)
    | ENUM_VALUE("WATER_VEHICLE_SUBMERGED_STICKTOWATER", 24));

static cEnumDescriptor sPSChannelEnum("EPSChannel",
    ENUM_VALUE("PSC_INTENSITY", 0) | ENUM_VALUE("PSC_SIZE", 1) | ENUM_VALUE("PSC_SPEED", 2) | ENUM_VALUE("PSC_COLOUR", 3));

REFLECT_STATICS(cSimpleTequilaTaggedEffectBase, cTaggedEffectBase, cSimpleTequilaTaggedEffectBase::create, cTypeLink(0))

REFLECT_REGISTRAR(cTequilaEffectRegistrar, sTequilaEffectRegistrar)

inline cTequilaEffectRegistrar::cTequilaEffectRegistrar() {
    static cTequilaEffectResource sTequilaEffect("cTequilaEffect", "mTequilaEffect",
                                                 cTequilaEffectBase::registerProperty,
                                                 offsetof(cTequilaEffectBase, mTequilaEffect), 1, 4);
    static cEnumPropertyDef sExternalChannel("EPSChannel", "mExternalChannel",
                                             cTequilaEffectBase::registerProperty,
                                             offsetof(cTequilaEffectBase, mExternalChannel), 1, 4);
    static cEnumPropertyDef sBindingReadType("eBindingReadType", "mBindingReadType",
                                             cTequilaEffectBase::registerProperty,
                                             offsetof(cTequilaEffectBase, mBindingReadType), 1, 4);
}

static cVehicleBrakingBindingReader sBrakingReader;
static cVehicleHeadlightBindingReader sHeadlightReader;
static cVehicleHeadlightDecalBindingReader sHeadlightDecalReader;
static cUnitDamageBindingReader sUnitDamageReader;
static cVehicleThrottleBindingReader sThrottleReader;
static cVehicleDirtBindingReader sDirtReader;
static cAlwaysOnBindingReader sAlwaysOnReader;
static cAmmoPowerBindingReader sAmmoPowerReader;
static cVehicleSpeedBindingReader sSpeedReader;
static cDamageableBurningBindingReader sBurningReader;
static cAirVehicleCloudBindingReader sCloudReader;
static cMeleeBlockBindingReader sMeleeBlockReader;
static cVehicleSprayLeftBindingReader sSprayLeftReader;
static cVehicleSprayRightBindingReader sSprayRightReader;
static cWaterVehicleSpeedBindingReader sWaterSpeedReader;
static cWaterVehicleThrottleBindingReader sWaterThrottleReader;
static cLevelDaylightBindingReader sDaylightReader;
static cLevelNightBindingReader sNightReader;
static cWaterVehicleSubmergedBindingReader sSubmergedReader;

// by eBindingReadType (the STICKTOWATER values share the readers of the plain ones)
namespace {
cBindingReader* sBindingReaders[25] = {
    0, &sAlwaysOnReader, &sBrakingReader, 0, &sThrottleReader, &sHeadlightReader, &sHeadlightDecalReader, &sDirtReader,
    &sUnitDamageReader, &sAmmoPowerReader, &sSpeedReader, &sBurningReader, &sCloudReader, &sMeleeBlockReader,
    &sSprayLeftReader, &sSprayRightReader, &sWaterSpeedReader, &sWaterThrottleReader, &sDaylightReader, &sNightReader,
    &sSubmergedReader, &sAlwaysOnReader, &sWaterSpeedReader, &sWaterThrottleReader, &sSubmergedReader
};
}

