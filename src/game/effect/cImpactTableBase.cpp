// cImpactBase (what one surface type does when it is hit: sound, Tequila effect, explosion) and cImpactTableBase (the 27
// impacts by surface type), the surface type enum and the classes' static reflection data.
#include "game/cImpactBase.h"
#include "game/cImpactTableBase.h"
#include "game/cWorldObject.h"
#include "game/cProjectile.h"
#include "game/cPhysicsObject.h"
#include "game/cSoundBase.h"
#include "game/cTequilaEffect.h"
#include "game/cTequilaEffectResource.h"
#include "game/sExplodeBase.h"
#include "game/cEffectManager.h"
#include "game/cEffectHandle.h"
#include "game/cAttachPoint.h"
#include "game/cSceneRenderer.h"
#include "game/cEnumDescriptor.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cProbeHit.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/ReflectObject.h"
#include "game/cWaterVehicleSounds.h"
#include "game/cCubicCurve.h"
#include "game/cExplosion.h"

extern sVector4 gAxisZ;

extern "C" {
}

void cImpactBase::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cImpactBase::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cImpactBase::create(const cObjectCreateArgs* args) {
    cImpactBase* object = new (gReflectedTag, getPool()) cImpactBase;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cImpactBase::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cImpactBase, cBase)

const cClassDescriptor* cImpactBase::getClass() const {
    return &sClass;
}

const cFxString* cImpactBase::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cImpactBase, cBase)

void cImpactTableBase::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cImpactTableBase::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cImpactTableBase::create(const cObjectCreateArgs* args) {
    cImpactTableBase* object = new (gReflectedTag, getPool()) cImpactTableBase;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cImpactTableBase::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cImpactTableBase, cBase)

const cClassDescriptor* cImpactTableBase::getClass() const {
    return &sClass;
}

const cFxString* cImpactTableBase::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cImpactTableBase, cBase)

cImpactBase::cImpactBase() {
    mSoundBase = 0;
    mExplosionType = 0;
    mTequilaEffect = 0;
    mChanceOfSound = 1.0f;
}

int cImpactBase::getPool() {
    return 0;
}

void cImpactBase::endCreate() {
}

// the sound is pinned in place and no longer counts as a loop
void cImpactBase::onLevelLoaded() {
    if (mSoundBase) {
        if (!mSoundBase->isStationary()) {
            mSoundBase->mFlags |= PLAY_STATIONARY;
        }
        if (mSoundBase->mHasLoop) {
            mSoundBase->mHasLoop = 0;
        }
    }
}

// Plays the impact at the matrix's position row: the sound (by chance), the Tequila effect (when something can see it and
// the owner is not a projectile with its flag set) and the explosion, whose object it returns.
cWorldObject* cImpactBase::play(const sMatrix* matrix, cWorldObject* owner, const cObjectId* id, int flag, f32 intensity) {
    if (mSoundBase && !mSoundBase->mHasLoop && mSoundBase->isStationary()) {
        if (randomFloatBelow(1.0f) <= mChanceOfSound) {
            soundPlay(mSoundBase, 'IMP0', 0, &matrix->mRow[3], 0, 0, 0, 0);
        }
    }

    if (mTequilaEffect) {
        bool visible = true;
        if (owner && owner->isKindOf(&cProjectile::sClass)) {
            const cProjectile* projectile = static_cast<const cProjectile*>(owner);
            if (projectile->mbHitFriendlyCharacter) {
                visible = false;
            }
        }
        if (visible && isSphereInFrustum(0, &matrix->mRow[3], 1, mTequilaEffect->mRadius)) {
            cEffectHandle handle;
            gEffectManager->start(reinterpret_cast<const cEffectDef*>(mTequilaEffect), &handle, 0, 0, 0);
            handle.setIntensity(0, intensity);
            if (mExplosionType && (mExplosionType->mObjFlags & 0x8000)) {
                // the effect stands upright: the matrix with the world up, the forward row flattened to the ground plane
                // and the right row from the two
                sMatrix upright = *matrix;
                psCopyVec4(&upright.mRow[1], &gAxisY);
                sVector4& forward = upright.mRow[2];
                forward.y = 0.0f;
                if (psLengthSq3(&forward) < 1.0e-4f) {
                    psCopyVec4(&forward, &gAxisZ);
                } else {
                    f32 length = psSqrtNewton(psLengthSq3(&forward));
                    if (length > 1.0e-6f) {
                        f32 scale = 1.0f / length;
                        forward.x *= scale;
                        forward.y *= scale;
                        forward.z *= scale;
                    } else {
                        forward.z = 0.0f;
                        forward.y = 0.0f;
                        forward.x = 0.0f;
                    }
                }
                const sVector4& up = upright.mRow[1];
                sVector4 right;
                right.x = up.y * forward.z - up.z * forward.y;
                right.y = up.z * forward.x - up.x * forward.z;
                right.z = up.x * forward.y - up.y * forward.x;
                right.w = up.w;
                psCopyVec4Pairs(upright.mRow[0], &right);
                handle.setAttachPoint(reinterpret_cast<const cAttachPoint*>(&upright));
            } else {
                handle.setAttachPoint(reinterpret_cast<const cAttachPoint*>(matrix));
            }
        }
    }

    sExplodeBase* explosion = mExplosionType;
    if (explosion) {
        cObjectId idCopy = *id;
        return explosionSpawn(explosion, matrix, owner, 0, &idCopy, 0, flag, 0.0f);
    }
    return 0;
}

cImpactTableBase::cImpactTableBase() {
    for (int i = 0; i < 27; i++) {
        mpImpact[i] = &mImpact[i];
    }
}

cImpactBase::~cImpactBase() {
}

int cImpactTableBase::getPool() {
    return 0;
}

void cImpactTableBase::endCreate() {
}

// Plays the impact of a surface type (-1: none) at the matrix; the flag is passed on to the explosion
extern "C" cWorldObject* impactPlayAtMatrix(void* effects, s8 kind, const sMatrix* matrix, cOrderUnit* unit, cObjectId id, int flag, f32 scale) {
    if (kind == -1) {
        return 0;
    }
    cImpactBase* impact = static_cast<cImpactTableBase*>(effects)->mpImpact[kind];
    if (impact) {
        cObjectId idCopy;
        idCopy.mValue = id.mValue;
        return impact->play(matrix, reinterpret_cast<cWorldObject*>(unit), &idCopy, flag, scale);
    }
    return 0;
}

const cEffectDef* cImpactTableBase::getEffect(s8 surface) const {
    if (surface == -1) {
        return 0;
    }
    cImpactBase* impact = mpImpact[surface];
    if (impact) {
        return reinterpret_cast<const cEffectDef*>(impact->mTequilaEffect);
    }
    return 0;
}

cImpactBase* cImpactTableBase::getImpact(int surface) const {
    int index = surface < 27 ? surface : 27;
    index = index > 0 ? index : 0;
    return mpImpact[index];
}

void cImpactTableBase::onLevelLoaded() {
}

bool isValidSurface(s8 surface) {
    if (surface > -1 && surface < 27) {
        return true;
    }
    return false;
}

cImpactTableBase::~cImpactTableBase() {
}

// The static initialiser
#define ENUM_VALUE(name, value) cEnumValue(name, value)

static cEnumDescriptor sSurfaceTypeEnum("eSurfaceType",
    ENUM_VALUE("INVALID_SURFACE", -1) | ENUM_VALUE("STONE", 0) | ENUM_VALUE("WOOD", 1) | ENUM_VALUE("METAL", 2)
    | ENUM_VALUE("FLESH", 3) | ENUM_VALUE("WATER", 4) | ENUM_VALUE("GRAVEL", 5) | ENUM_VALUE("SAND", 6)
    | ENUM_VALUE("SNOW", 7) | ENUM_VALUE("MUD", 8) | ENUM_VALUE("GRASS", 9) | ENUM_VALUE("AIRBURST", 10)
    | ENUM_VALUE("ROAD", 11) | ENUM_VALUE("CLOTH", 12) | ENUM_VALUE("UNDERWATER", 13) | ENUM_VALUE("PATH", 14)
    | ENUM_VALUE("FOLIAGE", 15) | ENUM_VALUE("CORNFIELD", 16) | ENUM_VALUE("METAL_WOOD_HYBRID", 17)
    | ENUM_VALUE("ARMOUR", 18) | ENUM_VALUE("ST_SWORD", 19) | ENUM_VALUE("CHAINMAIL", 20)
    | ENUM_VALUE("SPECIALCASE3RDSTRIKE", 21) | ENUM_VALUE("SPECIALCASEBLOCKBREAKER", 22)
    | ENUM_VALUE("XYLVANIAN_STONE", 23) | ENUM_VALUE("ICE", 24) | ENUM_VALUE("CONCRETE", 25) | ENUM_VALUE("NEROCYTE", 26));

REFLECT_STATICS(cImpactBase, cBase, cImpactBase::create, cTypeLink("cSoundBase") | cTypeLink("sExplodeBase"))

REFLECT_REGISTRAR(cImpactBaseRegistrar, sImpactBaseRegistrar)

inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cImpactBaseRegistrar::cImpactBaseRegistrar() {
    static cObjectPropertyDef sSoundBase("cSoundBase", "mSoundBase", cImpactBase::registerProperty,
                                         offsetof(cImpactBase, mSoundBase), 1, 4);
    static cObjectPropertyDef sExplosionType("sExplodeBase", "mExplosionType", cImpactBase::registerProperty,
                                             offsetof(cImpactBase, mExplosionType), 1, 4);
    static cTequilaEffectResource sTequilaEffect("cTequilaEffect", "mTequilaEffect", cImpactBase::registerProperty,
                                                 offsetof(cImpactBase, mTequilaEffect), 1, 4);
    static cSFloatPropertyDef sChanceOfSound("sFloat32", "mChanceOfSound", cImpactBase::registerProperty,
                                             offsetof(cImpactBase, mChanceOfSound), 1, 4);
}

REFLECT_STATICS(cImpactTableBase, cBase, cImpactTableBase::create, cTypeLink("cImpactBase"))

REFLECT_REGISTRAR(cImpactTableRegistrar, sImpactTableRegistrar)

inline cImpactTableRegistrar::cImpactTableRegistrar() {
    static cObjectPropertyDef sImpactBase("cImpactBase", "mImpactBase", cImpactTableBase::registerProperty,
                                          offsetof(cImpactTableBase, mpImpact), 27, 4);
}
