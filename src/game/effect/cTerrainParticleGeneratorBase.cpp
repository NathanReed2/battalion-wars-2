// cTerrainParticleGeneratorBase (layout in game/cTerrainParticleGeneratorBase.h): reflection, the hand-over of the
// parameters to the particle cells, and the unit's static initialiser (enum types, class statics, properties).
#include "game/cTerrainParticleGeneratorBase.h"
#include "game/cWriter.h"
#include "game/cFxStringBuf.h"
#include "game/cMemTag.h"
#include "game/cObjectCreateArgs.h"
#include "game/cReflectionManager.h"
#include "game/cClassDescriptor.h"
#include "game/ReflectClass.h"
#include "game/ReflectObject.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cTextureResource.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cPropertyGroup.h"
#include "game/cFlagsDescriptor.h"
#include "game/cEnumDescriptor.h"
#include "game/cFlagValue.h"
#include "game/cEnumValue.h"

void cTerrainParticleGeneratorBase::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cTerrainParticleGeneratorBase::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cTerrainParticleGeneratorBase::create(const cObjectCreateArgs* args) {
    cTerrainParticleGeneratorBase* object = new (gReflectedTag, getPool()) cTerrainParticleGeneratorBase;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cTerrainParticleGeneratorBase::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cTerrainParticleGeneratorBase, cBase)

const cClassDescriptor* cTerrainParticleGeneratorBase::getClass() const {
    return &sClass;
}

const cFxString* cTerrainParticleGeneratorBase::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cTerrainParticleGeneratorBase, cBase)

cTerrainParticleGeneratorBase::cTerrainParticleGeneratorBase() {
    mParamsSet = false;
}

// mCells' destructor runs as the member's
cTerrainParticleGeneratorBase::~cTerrainParticleGeneratorBase() {
}

int cTerrainParticleGeneratorBase::getPool() {
    return 0;
}

void cTerrainParticleGeneratorBase::endCreate() {
}

void cTerrainParticleGeneratorBase::onLevelLoaded() {
    mCells->setParams(*this);
    mParamsSet = true;
}

void cTerrainParticleGeneratorBase::onPropertyChanged(const cFxString& name, int index) {
    if (mParamsSet) {
        mCells->setParamsAndDeactivateCells(*this);
    }
}

// --- static initialiser: the enum types, then the class's name, type list, descriptor and "Default" group,
// then the properties (the registrar expanded in place) ---

#define ENUM_VALUE(value) cEnumValue(#value, value)
#define FLAG_VALUE(flag) cFlagValue(#flag, flag)

static cEnumDescriptor sTerrainParticleFrame("eTerrainParticleFrame",
    ENUM_VALUE(eTERRAIN_PARTICLE_FRAMES_1X1) | ENUM_VALUE(eTERRAIN_PARTICLE_FRAMES_2X2)
    | ENUM_VALUE(eTERRAIN_PARTICLE_FRAMES_4X4));

static cEnumDescriptor sAlphaMode("sAlphaMode",
    ENUM_VALUE(ALPHA_MODE_BLEND) | ENUM_VALUE(ALPHA_MODE_ADDITIVE) | ENUM_VALUE(ALPHA_MODE_SUBTRACTIVE));

static cFlagsDescriptor sTerrainParticleFlags("eTerrainParticleFlags",
    FLAG_VALUE(eTERRAIN_PARTICLE_FLAG_NO_UNDERWATER) | FLAG_VALUE(eTERRAIN_PARTICLE_FLAG_SIZE_BASED_ON_BLEND)
    | FLAG_VALUE(eTERRAIN_PARTICLE_FLAG_UV_FLIP_VARIATION) | FLAG_VALUE(eTERRAIN_PARTICLE_FLAG_SIZE_VARIATION_2X2)
    | FLAG_VALUE(eTERRAIN_PARTICLE_FLAG_SIZE_NO_SHRINK));

static cEnumDescriptor sTerrainParticleAnimation("eTerrainParticleAnimation",
    ENUM_VALUE(eTERRAIN_PARTICLE_NO_ANIMATION) | ENUM_VALUE(eTERRAIN_PARTICLE_SKEW_ANIMATION)
    | ENUM_VALUE(eTERRAIN_PARTICLE_TEXTURE_ANIMATION));

REFLECT_STATICS(cTerrainParticleGeneratorBase, cBase, cTerrainParticleGeneratorBase::create, cTypeLink(0))

REFLECT_REGISTRAR_DIRECT(cTerrainParticleGeneratorBaseRegistrar, sTerrainParticleGeneratorBaseRegistrar)

inline cTextureResource::cTextureResource(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                                          int offset, int count, int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

// A group's description is a string buffer where a cFxString is expected (same layout)
#define DESCRIPTION(text) cFxStringBuf(text)

#define GENERATOR_PROPERTY(DefClass, TypeName, Member, Count) \
    REFLECT_PROPERTY(DefClass, cTerrainParticleGeneratorBase, TypeName, Member, Count, 4)

// cTerrainParticleGeneratorBase's property definitions, called by its registrar's constructor
inline void registerTerrainParticleGeneratorBaseProperties() {
    GENERATOR_PROPERTY(cSFloatPropertyDef, "sFloat", mfSizeX, 1);
    GENERATOR_PROPERTY(cSFloatPropertyDef, "sFloat", mfSizeVariationX, 1);
    GENERATOR_PROPERTY(cSFloatPropertyDef, "sFloat", mfPosVariation, 1);
    GENERATOR_PROPERTY(cSFloatPropertyDef, "sFloat", mfSlopeAngleRangeBegin, 1);
    GENERATOR_PROPERTY(cSFloatPropertyDef, "sFloat", mfSlopeAngleRangeEnd, 1);
    GENERATOR_PROPERTY(cSFloatPropertyDef, "sFloat", mfDensity, 1);
    GENERATOR_PROPERTY(cTextureResource, "cTexture", mpTerrainTexture, 1);
    GENERATOR_PROPERTY(cTextureResource, "cTexture", mpParticleTexture, 1);
    GENERATOR_PROPERTY(cEnumPropertyDef, "eTerrainParticleFrame", meTextureFrameFormat, 1);
    GENERATOR_PROPERTY(cEnumPropertyDef, "sAlphaMode", meMaterialAlphaMode, 1);
    static cPropertyGroup sTextureFrameWeight(cFxString("TextureFrameWeight"), DESCRIPTION("TextureFrameWeight"),
        &cTerrainParticleGeneratorBase::sClass);
    GENERATOR_PROPERTY(cSFloatPropertyDef, "sFloat", mfTextureFrameWeights2X2, 4);
    GENERATOR_PROPERTY(cSFloatPropertyDef, "sFloat", mfTextureFrameSkewSize2X2, 4);
    GENERATOR_PROPERTY(cSFloatPropertyDef, "sFloat", mfTextureFrameSizeVariation2X2, 4);
    static cPropertyGroupEnd sTextureFrameWeightEnd;
    GENERATOR_PROPERTY(cSUInt32PropertyDef, "sUInt32", miBlendOverlapRange, 1);
    GENERATOR_PROPERTY(cSFloatPropertyDef, "sFloat", mfBlendSizeScaleMin, 1);
    GENERATOR_PROPERTY(cSUInt32PropertyDef, "sUInt32", miFlags, 1);
    static cPropertyGroup sAnimation(cFxString("Aniamtion"), DESCRIPTION("Animation"),     // "Aniamtion" [sic]
        &cTerrainParticleGeneratorBase::sClass);
    GENERATOR_PROPERTY(cEnumPropertyDef, "eTerrainParticleAnimation", meAnimationType, 1);
    GENERATOR_PROPERTY(cSFloatPropertyDef, "sFloat", mfAnimationStrength, 1);
    static cPropertyGroupEnd sAnimationEnd;
}

inline cTerrainParticleGeneratorBaseRegistrar::cTerrainParticleGeneratorBaseRegistrar() {
    registerTerrainParticleGeneratorBaseProperties();
}
