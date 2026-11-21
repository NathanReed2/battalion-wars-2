// Pickups: the destructor of sPickupBase and the static initialiser of the pickup code (the descriptors of
// sPickupBase, cPickupReflected and cPickup), with the pickup tables cPickup's code uses.
#include "game/sPickupBase.h"
#include "game/cPickupReflected.h"
#include "game/cPickup.h"
#include "game/ReflectClass.h"
#include "game/ReflectObject.h"
#include "game/cNodeHierarchyResource.h"
#include "game/cTequilaEffectResource.h"
#include "game/cObjectPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSInt32PropertyDef.h"
#include "game/cEnumDescriptor.h"
#include "game/cEnumValue.h"

sPickupBase::~sPickupBase() {
}

// ---- static initialiser: the two enums, then the three classes ----

// The resource members' definitions.
inline cNodeHierarchyResource::cNodeHierarchyResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

#define ENUM_VALUE(name, value) cEnumValue(name, value)

static cEnumDescriptor sPickupState("ePickupState",
    ENUM_VALUE("PICKUP_STATE_UNSPAWNED", 0) | ENUM_VALUE("PICKUP_STATE_ACTIVE", 1));

static cEnumDescriptor sPickupType("ePickupType",
    ENUM_VALUE("PICKUP_TYPE_SECONDARY_WPN_UPGRADE", 0) | ENUM_VALUE("PICKUP_TYPE_SECONDARY_WPN_AMMO", 1)
    | ENUM_VALUE("PICKUP_TYPE_TROOP_HEALTH", 2) | ENUM_VALUE("PICKUP_TYPE_VEHICLE_HEALTH", 3)
    | ENUM_VALUE("PICKUP_TYPE_UNPICKUPABLE", 4) | ENUM_VALUE("PICKUP_TYPE_GOLDCOIN", 5));

REFLECT_STATICS(sPickupBase, cBase, sPickupBase::create, cTypeLink(0))

REFLECT_REGISTRAR(sPickupBaseRegistrar, sSPickupBaseRegistrar)

inline sPickupBaseRegistrar::sPickupBaseRegistrar() {
    REFLECT_PROPERTY(cNodeHierarchyResource, sPickupBase, "cNodeHierarchy", mModel, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, sPickupBase, "cTequilaEffect", mSpawnEffect, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, sPickupBase, "cTequilaEffect", mActiveEffect, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, sPickupBase, "cTequilaEffect", mHitEffect, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, sPickupBase, "cTequilaEffect", mDespawnEffect, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sPickupBase, "cSoundBase", mHitSoundBase, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sPickupBase, "ePickupType", mType, 1, 4);
    REFLECT_PROPERTY(cSInt32PropertyDef, sPickupBase, "sInt32", mData, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sPickupBase, "sFloat", mRotationRate, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sPickupBase, "sFloat", mfGroundLightFactor, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sPickupBase, "sFloat", mfGroundLightColourSaturation, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sPickupBase, "sFloat", mDespawnTimeOut, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sPickupBase, "sFloat", mAutoRespawnTime, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sPickupBase, "sFloat", mActiveEffectStartTime, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sPickupBase, "sFloat", mAbsoluteHeight, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sPickupBase, "sFloat", mFallSpeed, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sPickupBase, "sFloat", mFallTime, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sPickupBase, "sFloat", mRiseSpeed, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sPickupBase, "sFloat", mRiseTime, 1, 4);
}

REFLECT_STATICS(cPickupReflected, cWorldObject, cPickupReflected::create, cTypeLink(0))

REFLECT_REGISTRAR(cPickupReflectedRegistrar, sPickupReflectedRegistrar)

inline cPickupReflectedRegistrar::cPickupReflectedRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cPickupReflected, "sPickupBase", mBase, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cPickupReflected, "ePickupState", mState, 1, 4);
}

// cPickup has no name object and no group; its type list is built after the descriptor (flag 1: not registered by name)
cClassDescriptor cPickup::sClass(cFxString("cPickup"), cFxString("cWorldObject"), cPickup::create,
                                 &cPickup::sBaseTypes, 1);
cTypeList cPickup::sBaseTypes(cTypeLink(0));

// The pickup tables
sPickupBase* gPickupBases[16];                  // the bases by sPickupBase::mTableIndex
cPickup* gPickupNetTable[250];                  // the pickups by net index
u8 gPickupBaseCount;                            // the number of bases in the table
u32 gPickupNextNetIndex;                        // the next net index of a pickup the host makes
u32 gPickupNetIndexCursor;                      // the net index search's start
u32 gPickupCoinCount;                           // the number of gold coins made
