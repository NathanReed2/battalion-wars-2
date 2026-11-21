// Controller slot masks (Wii Remote channels 1 to 4) and cHomeButtonSoundBlock, the reflected entity that plays the HOME
// Button Menu sounds.
#include "game/net/cControllerSlots.h"
#include "game/net/cHomeButtonSoundBlock.h"
#include "game/net/cCameraEntity.h"
#include "game/cWriter.h"
#include "game/cFxStringBuf.h"
#include "game/cMemTag.h"
#include "game/cObjectCreateArgs.h"
#include "game/cReflectionManager.h"
#include "game/cTypeLink.h"
#include "game/cPropertyGroup.h"
#include "game/cObjectPropertyDef.h"
#include "game/cResource.h"
#include "game/ReflectClass.h"
#include "game/wiimoteSpeaker.h"

extern "C" {
void homeButtonSetEventCallback(int (*callback)(int event));
int soundPlay(cSoundBase* sound, u32 tag, int arg0, const void* arg1, int arg2, int arg3, int arg4, int flag);
}

extern cObjectId gCurrentCameraIds;                                                      // id of the object whose events are played

typedef cHomeButtonSoundBlock cBlock;

// ---- controller slot masks ----

cWiiRemote** cControllerSlots::getControllers() {
    return gControllerTable.mpController;
}

static inline cWiiRemote* getController(cWiiRemote** controllers, u32 slot) {
    return controllers[slot];
}

int cControllerSlots::getReadyMask() const {
    cWiiRemote** controllers = getControllers();
    int mask = 0;
    u32 missing = 0;
    for (int slot = 0; slot < CONTROLLER_SLOTS; slot++) {
        int bit = 1 << slot;
        if (mMaskB & bit) {
            if (getController(controllers, slot)->mConnectionState == 0) {
                missing++;
            } else if (mMaskA & bit) {
                mask |= bit;
            }
        }
    }
    if (mask) {
        return mask;
    }
    return missing < mCount ? missing - mCount : 0;
}

int cControllerSlots::getMismatchMask(u32 value) const {
    cWiiRemote** controllers = getControllers();
    int mask = 0;
    for (int slot = 0; slot < CONTROLLER_SLOTS; slot++) {
        int bit = 1 << slot;
        if (mMaskB & bit) {
            int current = getController(controllers, slot)->mDeviceKind;
            if (mMaskA & bit) {
                if (value != current) {
                    mask |= bit;
                }
            } else {
                if (current != value && current != -1) {
                    mask |= bit;
                }
            }
        }
    }
    return mask;
}

// ---- cHomeButtonSoundBlock ----

void cBlock::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cBlock::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        write16(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cBlock::create(const cObjectCreateArgs* args) {
    cBlock* object = new (gReflectedTag, getPool()) cBlock;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cBlock::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cEntity::isKindOf(descriptor);
}

bool cBlock::resolve() {
    int own = sClass.resolveReferences(this);
    int base = this->resolveSuper();
    if (own || base) {
        return true;
    }
    return false;
}

const cClassDescriptor* cBlock::getClass() const {
    return &sClass;
}

const cFxString* cBlock::getClassName() const {
    return &sClassName;
}

cFxStringBuf cBlock::getProperty(const cFxString& name, int index) {
    cFxStringBuf value = sClass.getPropertyString(this, name, index);
    if (value != gNoValue) {
        return value;
    }
    return this->getPropertySuper(name, index);
}

bool cBlock::setProperty(const cFxString& name, const cFxString& value, int index) {
    cPropertyDef* property = sClass.findProperty(name);
    if (property) {
        property->setString(this, value, index);
        onPropertyChanged(name, index);
        return true;
    }
    return this->setPropertySuper(name, value, index);
}

bool cBlock::setPropertyInt(const cFxString& name, u32 value, int index) {
    cPropertyDef* property = sClass.findPropertyConst(name);
    if (property) {
        *static_cast<cObjectPropertyDef*>(property)->getAddress(this, index) = value;   // kind 2
        return true;
    }
    return this->setPropertyIntSuper(name, value, index);
}

bool cBlock::setPropertyHandle(const cFxString& name, u32 handle, int index) {
    cResource* property = static_cast<cResource*>(sClass.findProperty(name));
    if (property && (handle & 1)) {
        ((u32*)((char*)this + property->getOffset()))[index] = handle;
        return false;
    }
    if (property) {
        property->setHandle(this, reinterpret_cast<cResource*>(handle), index);
        return true;
    }
    return this->setPropertyHandleSuper(name, handle, index);
}

void cBlock::write16(cBlock* object, cWriter* writer) {
    object->writePropertiesSuper(writer);
    sClass.writeProperties(writer, object);
}

cBlock::cHomeButtonSoundBlock() {
    mHomeButton = 0;
    mReturnApp = 0;
    mGotoMenu = 0;
    mResetApp = 0;
    mFocus = 0;
    mSelect = 0;
    mCancel = 0;
    mOpenController = 0;
    mCloseController = 0;
    mVolumePlus = 0;
    mVolumeMinus = 0;
    mVolumePlusLimit = 0;
    mVolumeMinusLimit = 0;
    mNothingDone = 0;
    mVibeOn = 0;
    mVibeOff = 0;
    mStartConnectWindow = 0;
    mConnected = 0;
    mConnected2 = 0;
    mConnected3 = 0;
    mConnected4 = 0;
    mEndConnectWindow = 0;
    sInstance = this;
}

cBlock::~cHomeButtonSoundBlock() {
    homeButtonSetEventCallback(0);
    sInstance = 0;
}

int cBlock::getPool() {
    return 0;
}

void cBlock::endCreate() {
}

void cBlock::onLevelLoaded() {
    homeButtonSetEventCallback(onHomeButtonEvent);
}

// null-checked downcast
static inline cCameraEntity* asTarget(cReflect* object) {
    return object ? static_cast<cCameraEntity*>(object) : 0;
}

int cBlock::onHomeButtonEvent(int event) {
    cObjectId id = gCurrentCameraIds;
    cCameraEntity* target = asTarget(static_cast<cReflect*>(cReflectionManager::get().findObject(id)));
    if (target) {
        sInstance->play(event, &target->mPosition);
    }
    return 0;
}

void cBlock::play(int index, const void* param0) {
    playSound(index, param0, 0, 0);
}

int cBlock::playSound(int index, const void* param0, int param1, int param2) {
    if ((&mHomeButton)[index]) {
        return soundPlay((&mHomeButton)[index], 0x48424D30, param2, param0, param1, 0, 0, wiimoteSpeakerGetHomeMode() != 0);
    }
    return 0;
}

// (static initialiser)
cFxString cBlock::sClassName("cHomeButtonSoundBlock");
cTypeList cBlock::sBaseTypes((cTypeLink(0)));
cClassDescriptor cBlock::sClass(cFxString("cHomeButtonSoundBlock"), cFxString("cEntity"), cBlock::create,
                                &cBlock::sBaseTypes, 0);
static cPropertyGroup sBlockGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cBlock::sClass);

// One reflected cSoundBase reference per member, registered in declaration order.
#define SOUND_PROPERTY(member)                                                                          \
    {                                                                                                   \
        static cObjectPropertyDef def("cSoundBase", #member, cBlock::registerProperty, offsetof(cBlock, member), 1, 4); \
    }

REFLECT_REGISTRAR(cBlockPropertyRegistrar, sBlockPropertyRegistrar)

inline cBlockPropertyRegistrar::cBlockPropertyRegistrar() {
    SOUND_PROPERTY(mHomeButton)
    SOUND_PROPERTY(mReturnApp)
    SOUND_PROPERTY(mGotoMenu)
    SOUND_PROPERTY(mResetApp)
    SOUND_PROPERTY(mFocus)
    SOUND_PROPERTY(mSelect)
    SOUND_PROPERTY(mCancel)
    SOUND_PROPERTY(mOpenController)
    SOUND_PROPERTY(mCloseController)
    SOUND_PROPERTY(mVolumePlus)
    SOUND_PROPERTY(mVolumeMinus)
    SOUND_PROPERTY(mVolumePlusLimit)
    SOUND_PROPERTY(mVolumeMinusLimit)
    SOUND_PROPERTY(mNothingDone)
    SOUND_PROPERTY(mVibeOn)
    SOUND_PROPERTY(mVibeOff)
    SOUND_PROPERTY(mStartConnectWindow)
    SOUND_PROPERTY(mConnected)
    SOUND_PROPERTY(mConnected2)
    SOUND_PROPERTY(mConnected3)
    SOUND_PROPERTY(mConnected4)
    SOUND_PROPERTY(mEndConnectWindow)
}

cHomeButtonSoundBlock* cBlock::sInstance = 0;
