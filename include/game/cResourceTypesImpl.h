// Small functions included by cResourceTypes.cpp: the resource classes' skipsSave, cResource's kind / write,
// the string property definition's destructor.
#ifndef GAME_CRESOURCETYPESIMPL_H
#define GAME_CRESOURCETYPESIMPL_H

// 1 (cReflect's is 0): save() skips the six resource classes
int cNodeHierarchyResource::skipsSave() {
    return 1;
}

int cTextureResource::skipsSave() {
    return 1;
}

int cAnimationResource::skipsSave() {
    return 1;
}

int sSampleResource::skipsSave() {
    return 1;
}

int cGameScriptResource::skipsSave() {
    return 1;
}

int cTequilaEffectResource::skipsSave() {
    return 1;
}

int cResource::kind() {
    return 1;
}

void cResource::write(cWriter*, void*) {
}

// the function-local cFxString8PropertyDef definitions of cResourceTypes
cFxString8PropertyDef::~cFxString8PropertyDef() {
}

#endif
