// cScriptedEffectBase (a sound and a Tequila effect started by a script) and cScriptedEffect, the pool object that plays one
// instance of it.
#include "game/cScriptedEffectBase.h"
#include "game/cScriptedEffect.h"
#include "game/cLuaStateHolder.h"
#include "game/ReflectObject.h"
#include "game/cSoundBase.h"
#include "game/cTequilaEffect.h"
#include "game/cTequilaEffectResource.h"
#include "game/cEffectManager.h"
#include "game/cEffectDef.h"
#include "game/cAttachPoint.h"
#include "game/cMatrix4x4.h"
#include "game/cFixedPoolLists.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cEnumDescriptor.h"
#include "game/cEnumValue.h"
#include "game/kuju_ps.h"
#include "game/lua_api.h"
#include "game/cWaterVehicleSounds.h"

struct sVoice;

extern f32 gGameTime;                // game time (seconds)
extern cScriptedEffectPoolList gScriptedEffectPoolList;       // the pool the instances come from (cPoolListRegistry)

extern "C" {
void soundVoiceSetPositionPointer(sVoice* voice, sVector4* position);
// (sound, tag, owner, position, callback, user data, unscaled, force on tv): starts the sound, returns the voice handle
}

// ---- cScriptedEffectBase ----

void cScriptedEffectBase::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cScriptedEffectBase::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cScriptedEffectBase::create(const cObjectCreateArgs* args) {
    cScriptedEffectBase* object = new (gReflectedTag, getPool()) cScriptedEffectBase;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cScriptedEffectBase::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cObject::isKindOf(descriptor);
}

REFLECT_RESOLVE(cScriptedEffectBase, cObject)

const cClassDescriptor* cScriptedEffectBase::getClass() const {
    return &sClass;
}

const cFxString* cScriptedEffectBase::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cScriptedEffectBase, cObject)

cScriptedEffectBase::cScriptedEffectBase() {
    meScriptedEffectAnchorType = 0;
    mSoundEffect = 0;
    mTequilaEffect = 0;
    mTequilaTimeOut = 0.0f;
}

int cScriptedEffectBase::getPool() {
    return 0;
}

void cScriptedEffectBase::endCreate() {
}

void cScriptedEffectBase::onLevelLoaded() {
    if (mSoundEffect && mSoundEffect->mHasLoop) {
        mSoundEffect = 0;
    }
}

// ---- cScriptedEffect: one running instance ----

cScriptedEffect::cScriptedEffect(cScriptedEffectBase* def, const sVector4* offset, u32 flags, cWorldObject* owner)
    : mpDef(def), mSoundHandle(0), mpOwner(owner) {
    mEndTime = -1.0f;
    psCopyMtx44(&mRight, &gIdentityMatrix);
    psCopyVec4(&mPosition, offset);
    if (mpDef) {
        scriptedEffectGetWorldPosition(this, &mWorldPosition);
        if ((flags & 1) && mpDef->mSoundEffect) {
            scriptedEffectStartSound(this, &mWorldPosition);
        }
        if ((flags & 2) && mpDef->mTequilaEffect) {
            scriptedEffectStart(this, &mWorldPosition);
        }
        f32 timeOut = mpDef->mTequilaTimeOut;
        if (timeOut > 0.0f) {
            f32 now = scriptedEffectGetGameTime(this);
        mEndTime = now + timeOut;
        }
    } else {
        mEndTime = scriptedEffectGetGameTime(this);
    }
}

int cScriptedEffect::onUpdate() {
    scriptedEffectGetWorldPosition(this, &mWorldPosition);
    scriptedEffectMoveVoice(this, &mWorldPosition);
    scriptedEffectFollowPosition(this, &mWorldPosition);
    if (mEndTime < scriptedEffectGetGameTime(this) && mSoundHandle == 0 && mpDef->meScriptedEffectAnchorType == 0) {
        mHandle.stop(0);
        delete this;
    }
    return 0;
}

// scriptedEffectOnSoundEnded forgets the handle when the sound ends
extern "C" void scriptedEffectStartSound(cScriptedEffect* self, const sVector4* position) {
    self->mSoundHandle = soundPlay(self->mpDef->mSoundEffect, 0x53454630, 0, position, scriptedEffectOnSoundEnded, 0, 0, 0);
}

extern "C" void scriptedEffectStart(cScriptedEffect* self, sVector4* position) {
    cMatrix4x4 matrix(gIdentityMatrix);
    cEffectManager* manager = gEffectManager;
    psCopyVec4(&matrix.m[3], position);
    if (self->mpDef->meScriptedEffectAnchorType == 0) {
        manager->start(reinterpret_cast<const cEffectDef*>(self->mpDef->mTequilaEffect), &self->mHandle, 0, 0, 0);
        self->mHandle.setAttachPoint(reinterpret_cast<const cAttachPoint*>(&matrix));
    } else {
        manager->start(reinterpret_cast<const cEffectDef*>(self->mpDef->mTequilaEffect), &manager->mCameraHandle, 0, 0, 0);
        reinterpret_cast<cEffectDef*>(self->mpDef->mTequilaEffect)->mType = self->mpDef->meScriptedEffectAnchorType;
        manager->mpCameraEffect = reinterpret_cast<const cEffectDef*>(self->mpDef->mTequilaEffect);
    }
}

extern "C" void scriptedEffectMoveVoice(cScriptedEffect* self, sVector4* position) {
    if (self->mSoundHandle) {
        soundVoiceSetPositionPointer((sVoice*)self->mSoundHandle, position);
    }
}

extern "C" void scriptedEffectFollowPosition(cScriptedEffect* self, sVector4* position) {
    cScriptedEffectBase* def = self->mpDef;
    if (def->meScriptedEffectAnchorType == 0) {
        cMatrix4x4 matrix(gIdentityMatrix);
        psCopyVec4(&matrix.m[3], position);
        self->mHandle.setAttachPoint(reinterpret_cast<const cAttachPoint*>(&matrix));
    } else if (self->mSoundHandle == 0 &&
               gEffectManager->mpCameraEffect != reinterpret_cast<const cEffectDef*>(def->mTequilaEffect)) {
        delete self;
    }
}

extern "C" void scriptedEffectGetWorldPosition(cScriptedEffect* self, sVector4* position) {
    cWorldObject* owner = self->mpOwner;
    if (owner) {
        sVector4 rotated;
        psXformDirWAfterHigh(&rotated, &self->mPosition, &owner->mRight);
        sVector4 sum = psAdd3(owner->mPosition, rotated);
        psCopyVec4(position, &sum);
    } else {
        psCopyVec4(position, &self->mPosition);
    }
}

extern "C" void scriptedEffectOnSoundEnded(void* handle) {
    void* element = gScriptedEffectPoolList.mRing.mpBegin;
    while (element != gScriptedEffectPoolList.mRing.mpEnd) {
        cScriptedEffect* instance = static_cast<cScriptedEffect*>(element);
        if (instance->mSoundHandle == (u32)handle) {
            instance->mSoundHandle = 0;
        }
        element = sPoolRing::nodeOf(element)->mpNext + 1;
    }
}

extern "C" f32 scriptedEffectGetGameTime(cScriptedEffect* self) {
    return gGameTime;
}

// ---- the static reflection data and its initialiser ----

#define ENUM_VALUE(name, value) cEnumValue(name, value)

static cEnumDescriptor sAnchorTypeEnum("eEffectCameraAnchorType",
    ENUM_VALUE("eEFFECT_NO_ANCHOR_CAMERA", 0) | ENUM_VALUE("eEFFECT_ANCHOR_TO_CAMERA_POS", 1)
    | ENUM_VALUE("eEFFECT_ANCHOR_TO_CAMERA_POS_DIR", 2));

REFLECT_STATICS(cScriptedEffectBase, cObject, cScriptedEffectBase::create, cTypeLink(0))

REFLECT_REGISTRAR(cScriptedEffectBaseRegistrar, sScriptedEffectBaseRegistrar)

inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cScriptedEffectBaseRegistrar::cScriptedEffectBaseRegistrar() {
    static cTequilaEffectResource sTequilaEffect("cTequilaEffect", "mTequilaEffect", cScriptedEffectBase::registerProperty,
                                                 offsetof(cScriptedEffectBase, mTequilaEffect), 1, 4);
    static cObjectPropertyDef sSoundEffect("cSoundBase", "mSoundEffect", cScriptedEffectBase::registerProperty,
                                           offsetof(cScriptedEffectBase, mSoundEffect), 1, 4);
    static cSFloatPropertyDef sTequilaTimeOut("sFloat", "mTequilaTimeOut", cScriptedEffectBase::registerProperty,
                                              offsetof(cScriptedEffectBase, mTequilaTimeOut), 1, 4);
    static cEnumPropertyDef sAnchorType("eEffectCameraAnchorType", "meScriptedEffectAnchorType",
                                        cScriptedEffectBase::registerProperty,
                                        offsetof(cScriptedEffectBase, meScriptedEffectAnchorType), 1, 4);
}

// cScriptedEffect's onUpdate and destructor, called through its secondary bases

extern "C" {
int onUpdate__15cScriptedEffectFv(void* self);                   // cScriptedEffect::onUpdate
}

// the full object of one of its secondary bases
template <class T>
static inline T* outer(void* base, int offset) {
    return (T*)((char*)base - offset);
}

// ---- thunks of cScriptedEffect's vtable ----
