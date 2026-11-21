// cTerrainParticleAnimationBase: the reflected parameters of the terrain particle animation.
#include "game/cTerrainParticleAnimationBase.h"
#include "game/ReflectClass.h"
#include "game/cMemTag.h"
#include "game/cReflectionManager.h"
#include "game/cTypeLink.h"
#include "game/cPropertyGroup.h"
#include "game/cSFloatPropertyDef.h"
#include "game/terrainParticleCell.h"

typedef cTerrainParticleAnimationBase cTerrain;

void cTerrain::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cTerrain::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cTerrain::create(const cObjectCreateArgs* args) {
    cTerrain* object = new (gReflectedTag, getPool()) cTerrain;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cTerrain::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cTerrainParticleAnimationBase, cBase)

const cClassDescriptor* cTerrain::getClass() const {
    return &sClass;
}

const cFxString* cTerrain::getClassName() const {
    return &sClassName;
}

// cTerrainParticleAnimationBase's property table
REFLECT_PROPERTIES(cTerrainParticleAnimationBase, cBase)

cTerrain::cTerrainParticleAnimationBase() {
    mReady = 0;
}

cTerrain::~cTerrainParticleAnimationBase() {
}

int cTerrain::getPool() {
    return 0;
}

void cTerrain::endCreate() {
}

// starts the particle object with the parameters
void cTerrain::onLevelLoaded() {
    mParticles.setParameters(&params());
    particleParamsCopyToGlobal(&mParticles);
    mReady = 1;
}

// once started, the particle object follows the parameters
void cTerrain::onPropertyChanged(const cFxString& name, int index) {
    if (mReady) {
        mParticles.updateParameters(&params());
        particleParamsCopyToGlobal(&mParticles);
    }
}

cFxString cTerrain::sClassName("cTerrainParticleAnimationBase");
cTypeList cTerrain::sBaseTypes((cTypeLink(0)));
cClassDescriptor cTerrain::sClass(cFxString("cTerrainParticleAnimationBase"), cFxString("cBase"), cTerrain::create,
                                  &cTerrain::sBaseTypes, 0);
static cPropertyGroup sTerrainGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cTerrain::sClass);

// The offset of parameter i of the block (f[0..15], then the two scales)
#define PARAM_OFFSET(i) (0x18 + (i) * sizeof(f32))

REFLECT_REGISTRAR(cTerrainRegistrar, sTerrainRegistrar)

inline cTerrainRegistrar::cTerrainRegistrar() {
    static cSFloatPropertyDef sAngleSpeed1("sFloat", "mfAngleSpeed1", cTerrain::registerProperty, PARAM_OFFSET(4), 1, 4);
    static cSFloatPropertyDef sAngleSpeed2("sFloat", "mfAngleSpeed2", cTerrain::registerProperty, PARAM_OFFSET(5), 1, 4);
    static cSFloatPropertyDef sAngleSpeed3("sFloat", "mfAngleSpeed3", cTerrain::registerProperty, PARAM_OFFSET(6), 1, 4);
    static cSFloatPropertyDef sAngleSpeed4("sFloat", "mfAngleSpeed4", cTerrain::registerProperty, PARAM_OFFSET(7), 1, 4);
    static cSFloatPropertyDef sAngleSpeedScale("sFloat", "mfAngleSpeedScale", cTerrain::registerProperty, PARAM_OFFSET(16), 1, 4);
    static cSFloatPropertyDef sAngleMovmement1("sFloat", "mfAngleMovmement1", cTerrain::registerProperty, PARAM_OFFSET(8), 1, 4);
    static cSFloatPropertyDef sAngleMovmement2("sFloat", "mfAngleMovmement2", cTerrain::registerProperty, PARAM_OFFSET(9), 1, 4);
    static cSFloatPropertyDef sAngleMovmement3("sFloat", "mfAngleMovmement3", cTerrain::registerProperty, PARAM_OFFSET(10), 1, 4);
    static cSFloatPropertyDef sAngleMovmement4("sFloat", "mfAngleMovmement4", cTerrain::registerProperty, PARAM_OFFSET(11), 1, 4);
    static cSFloatPropertyDef sAngleMovementScale("sFloat", "mfAngleMovementScale", cTerrain::registerProperty, PARAM_OFFSET(17), 1, 4);
    static cSFloatPropertyDef sScale1("sFloat", "mfScale1", cTerrain::registerProperty, PARAM_OFFSET(12), 1, 4);
    static cSFloatPropertyDef sScale2("sFloat", "mfScale2", cTerrain::registerProperty, PARAM_OFFSET(13), 1, 4);
    static cSFloatPropertyDef sScale3("sFloat", "mfScale3", cTerrain::registerProperty, PARAM_OFFSET(14), 1, 4);
    static cSFloatPropertyDef sScale4("sFloat", "mfScale4", cTerrain::registerProperty, PARAM_OFFSET(15), 1, 4);
}
