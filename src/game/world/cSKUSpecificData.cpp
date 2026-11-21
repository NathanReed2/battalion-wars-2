// cSKUSpecificData (the level's SKU-specific switches, a reflected entity) and its static initialiser.
#include "game/cSKUSpecificData.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cObjectPropertyDef.h"

REFLECT_REGISTER_PROPERTY(cSKUSpecificData)

REFLECT_SAVE(cSKUSpecificData)

REFLECT_CREATE(cSKUSpecificData)

REFLECT_ISKINDOF(cSKUSpecificData, cEntity)

REFLECT_RESOLVE(cSKUSpecificData, cEntity)
REFLECT_GET_CLASS(cSKUSpecificData)
REFLECT_PROPERTIES(cSKUSpecificData, cEntity)

cSKUSpecificData::cSKUSpecificData() {
    mbFullPauseMenu = 1;
    mpKWTargetEvaluationBase = 0;
    mbUseKWRevconsetup = 0;
}

int cSKUSpecificData::getPool() {
    return 0;
}

void cSKUSpecificData::endCreate() {
}

// static initialiser
REFLECT_STATICS(cSKUSpecificData, cEntity, cSKUSpecificData::create, cTypeLink(0))

// A group's description is a string buffer where a cFxString is expected (same layout)
#define DESCRIPTION(text) cFxStringBuf(text)

REFLECT_REGISTRAR(cSKUSpecificDataRegistrar, sSKUSpecificDataRegistrar)

inline cSKUSpecificDataRegistrar::cSKUSpecificDataRegistrar() {
    static cPropertyGroup sFrontEnd(cFxString("FrontEnd"), DESCRIPTION("GUI / HUD / Front End"),
                                    &cSKUSpecificData::sClass);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cSKUSpecificData, "sUInt8", mbFullPauseMenu, 1, 1);
    static cPropertyGroupEnd sFrontEndEnd;

    static cPropertyGroup sTarget(cFxString("TargetEvaluation"), DESCRIPTION("KW Target Evaluation"),
                                  &cSKUSpecificData::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cSKUSpecificData, "cKWTargetEvaluationBase", mpKWTargetEvaluationBase, 1, 4);
    static cPropertyGroupEnd sTargetEnd;

    static cPropertyGroup sPlayer(cFxString("PlayerControl"), DESCRIPTION("Player control"),
                                  &cSKUSpecificData::sClass);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cSKUSpecificData, "sUInt8", mbUseKWRevconsetup, 1, 1);
    static cPropertyGroupEnd sPlayerEnd;
}
