// cImpactTableTaggedEffectBase: tagged effect whose effect comes from an impact table, and the effect object it creates.
#include "game/cBase.h"
#include "game/gtypes.h"
#pragma sym on
#include "game/cTaggedEffectBase.h"
#include "game/cBindingReader.h"
#pragma sym off
#include "game/cImpactTableTaggedEffectBase.h"
#include "game/kuju_ps.h"
#include "game/cImpactTableTaggedEffect.h"
#include "game/cImpactTableBase.h"
#include "game/cEffectManager.h"
#include "game/cBindingReader.h"
#include "game/cWorld.h"
#include "game/cGroundProbe.h"
#include "game/cWriter.h"
#include "game/cFxStringBuf.h"
#include "game/cMemTag.h"
#include "game/cObjectCreateArgs.h"
#include "game/cReflectionManager.h"
#include "game/cClassDescriptor.h"
#include "game/cTypeLink.h"
#include "game/cPropertyGroup.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cResource.h"
#include "game/ReflectClass.h"

#pragma sym on

typedef cImpactTableTaggedEffectBase cTableEffectBase;
typedef cImpactTableTaggedEffect cImpactEffect;

static f32 sWaterMargin = 1.0f;     // slack for snapping to the surface

void cTableEffectBase::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cTableEffectBase::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cTableEffectBase::create(const cObjectCreateArgs* args) {
    cTableEffectBase* object = new (gReflectedTag, getPool()) cTableEffectBase;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cTableEffectBase::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cTaggedEffectBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cImpactTableTaggedEffectBase, cTaggedEffectBase)

const cClassDescriptor* cTableEffectBase::getClass() const {
    return &sClass;
}

const cFxString* cTableEffectBase::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cImpactTableTaggedEffectBase, cTaggedEffectBase)

cTableEffectBase::cImpactTableTaggedEffectBase() {
    mBindingReadType = 0;
    mExternalChannel = 0;
    mImpactTable = 0;
    mResampleDistance = 0.5f;
}

int cTableEffectBase::getPool() {
    return 0;
}

void cTableEffectBase::endCreate() {
}

cTaggedEffect* cTableEffectBase::createEffect(void* source, cModelNode*) const {
    cBindingReader* reader = getBindingReader(mBindingReadType);
    if (!reader) {
        return 0;
    }
    if (!reader->bind(source)) {
        return 0;
    }
    if (!mImpactTable) {
        return 0;
    }
    cImpactEffect* effect = new (gEffectPool) cImpactEffect(this);
    if (effect) {
        effect->mpReader = reader;
    }
    return effect;
}

void cTableEffectBase::onLevelLoaded() {
    mResampleDistance = mResampleDistance * mResampleDistance;
}

cImpactEffect::cImpactTableTaggedEffect(const cTableEffectBase* owner)
    : mpOwner(owner), mpReader(0), mCurrent(0), mLastValue(0.0f), mSurface(-1), mPosition(0.0f, 0.0f, 0.0f, 0.0f) {
}

cImpactEffect::~cImpactTableTaggedEffect() {
    stop(0);
}

// the probe start is the position after the value read
void cImpactEffect::update(cObject* object) {
    if (mpAttach && mpReader) {
        f32 value = mpReader->getValue(object);
        sVector4* position = &mPosition;
        if (value) {
            sVector4 delta = psSub3AzPtr(*position, mpAttach->mPosition);
            if (psLengthSq3(&delta) > mpOwner->mResampleDistance) {
                psCopyVec4Pairs(*position, &mpAttach->mPosition);
                cGroundProbe probe;
                psCopyVec4HiSplit(&probe.mStart, position);
                probe.trace(0);

                s8 surface = -1;
                f32 height = probe.mHit.mPosition.y;
                bool hit = height > -1.0f;
                if (hit && !(probe.mHit.mFlags & 0x10)) {
                    f32 water = gWorld->mWaterLevel;
                    if (water > height && mpAttach->mPosition.y <= water + sWaterMargin) {
                        mpAttach->mPosition.y = water;
                        surface = 4;
                    } else if (probe.mObjectId != gNoObject[0] && probe.mEnd.y > probe.mHit.mPosition.y) {
                        if (mpAttach->mPosition.y <= probe.mEnd.y + sWaterMargin) {
                            surface = probe.mSurface;
                        }
                    } else if (mpAttach->mPosition.y <= sWaterMargin + probe.mHit.mPosition.y) {
                        surface = probe.mHit.getSurface();
                    }
                }

                if (surface != mSurface) {
                    mSurface = surface;
                    if (isValidSurface(surface)) {
                        mLastValue = 0.0f;
                    } else {
                        mHandles[0].stop(0);
                        mHandles[1].stop(0);
                        return;
                    }
                }
            }

            if (!mLastValue) {
                const cEffectDef* effect = mpOwner->mImpactTable->getEffect(mSurface);
                if (effect) {
                    mTimer = value;
                    mCurrent = (mCurrent == 0);
                    mHandles[mCurrent].stop(0);
                    gEffectManager->start(effect, &mHandles[mCurrent], 0, 0, 0);
                } else {
                    mHandles[0].stop(0);
                    mHandles[1].stop(0);
                    return;
                }
            }

            mHandles[mCurrent].setAttachPoint(mpAttach);
            if (mLastValue != value) {
                mHandles[mCurrent].setIntensity(mpOwner->mExternalChannel, value);
            }
            mHandles[mCurrent == 0].setIntensity(mpOwner->mExternalChannel, mTimer);
            mTimer -= 0.05f;
            if (mTimer < 0.0f) {
                mTimer = 0.0f;
                if (mHandles[mCurrent == 0].isActive()) {
                    mHandles[mCurrent == 0].stop(0);
                }
            } else {
                mHandles[mCurrent == 0].setAttachPoint(mpAttach);
            }
        } else if (mLastValue) {
            mHandles[0].stop(0);
            mHandles[1].stop(0);
        }
        mLastValue = value;
    }
}

void cImpactEffect::stop(cObject*) {
    if (mLastValue) {
        mHandles[0].stop(0);
        mHandles[1].stop(0);
    }
    mLastValue = 0.0f;
}

cTableEffectBase::~cImpactTableTaggedEffectBase() {
}

cFxString cTableEffectBase::sClassName("cImpactTableTaggedEffectBase");
cTypeList cTableEffectBase::sBaseTypes((cTypeLink(0)));
cClassDescriptor cTableEffectBase::sClass(cFxString("cImpactTableTaggedEffectBase"), cFxString("cTaggedEffectBase"),
                                     cTableEffectBase::create, &cTableEffectBase::sBaseTypes, 0);
static cPropertyGroup sImpactTableGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cTableEffectBase::sClass);

REFLECT_REGISTRAR(cImpactEffectRegistrar, sImpactEffectRegistrar)

inline cImpactEffectRegistrar::cImpactEffectRegistrar() {
    static cEnumPropertyDef sExternalChannel("EPSChannel", "mExternalChannel", cTableEffectBase::registerProperty,
                                             offsetof(cTableEffectBase, mExternalChannel), 1, 4);
    static cEnumPropertyDef sBindingReadType("eBindingReadType", "mBindingReadType", cTableEffectBase::registerProperty,
                                             offsetof(cTableEffectBase, mBindingReadType), 1, 4);
    static cObjectPropertyDef sImpactTable("cImpactTableBase", "mImpactTable", cTableEffectBase::registerProperty,
                                           offsetof(cTableEffectBase, mImpactTable), 1, 4);
    static cSFloatPropertyDef sResampleDistance("sFloat", "mResampleDistance", cTableEffectBase::registerProperty,
                                                offsetof(cTableEffectBase, mResampleDistance), 1, 4);
}
