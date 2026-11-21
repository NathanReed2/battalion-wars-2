// The unit is cTequilaModel, a model of the effect engine made from a file name, and two calls of the vertex set-up of the
// renderer.
#include "game/cTequilaModel.h"
#include "game/cAnimatedModel.h"
#include "game/cNodeHierarchy.h"
#include "game/gamefile_calls.h"
#include "game/sTequilaAxes.h"
#include "game/cCompoundFileLoader.h"
#include "game/cGameFile.h"
#include "game/cModelInstance.h"

extern "C" {
unsigned long strlen(const char*);
void modelDrawJoints(cModelInstance* model, bool (*filter)(void*), int zero);
}

extern u8 gMaterialColour[4];                          // the colour the draw uses

inline void cTequilaModel::operator delete(void* block) {
    tequilaFree(block);
}

cTequilaModel::cTequilaModel(const char* path) {
    char name[0x100];
    char directory[0x100];
    splitGamePath(directory, name, path);
    // cut the extension
    for (int i = strlen(name) - 1; i >= 0; i--) {
        if (name[i] == '.') {
            name[i] = 0;
            break;
        }
    }
    mpResource = nodeHierarchyFindByName(name);
    if (mpResource == 0) {
        mpModel = 0;
    } else {
        mpModel = new cModelInstance(mpResource, 0, 0);
        if (mpModel) {
            mpModel->mVisibleFlags &= ~4;
        }
    }
    if (mpResource) {
        const f32* point = (const f32*)mpResource;      // the resource's first three floats
        mPoint.x = point[0];
        mPoint.y = point[1];
        mPoint.z = point[2];
        mPoint.w = 0.0f;
    } else {
        mPoint.x = 0.0f;
        mPoint.y = 0.0f;
        mPoint.z = 0.0f;
        mPoint.w = 0.0f;
    }
}

cTequilaModel::~cTequilaModel() {
    if (mpModel) {
        delete mpModel;
        mpModel = 0;
    }
}

const char* cTequilaModel::getName() {
    return mName;
}

f32 cTequilaModel::getSize() {
    if (mpResource) {
        return mpResource->mSize;
    }
    return 0.0f;
}

sVector4* cTequilaModel::getCenter() {
    return &mPoint;
}

extern "C" {

void tequilaBeginModelDraw() {
    modelBeginDrawState(0);
}

void tequilaEndModelDraw() {
    modelEndDrawState();
}

}

// places the model with a matrix of the rotation's columns and the position, and draws it in its colour
void cTequilaModel::draw(const sVector4* position, const sTequilaAxes* rotation, const void* source) {
    if (mpModel && mpResource) {
        sVector4 matrix[4];
        matrix[0].x = rotation->m[0][0];
        matrix[0].y = rotation->m[1][0];
        matrix[0].z = rotation->m[2][0];
        matrix[0].w = 0.0f;
        matrix[1].x = rotation->m[0][1];
        matrix[1].y = rotation->m[1][1];
        matrix[1].z = rotation->m[2][1];
        matrix[1].w = 0.0f;
        matrix[2].x = rotation->m[0][2];
        matrix[2].y = rotation->m[1][2];
        matrix[2].z = rotation->m[2][2];
        matrix[2].w = 0.0f;
        matrix[3].x = position->x;
        matrix[3].y = position->y;
        matrix[3].z = position->z;
        matrix[3].w = 1.0f;
        modelPlaceAtMatrix(mpModel, reinterpret_cast<const sMatrix*>(matrix));
        mpModel->placeJoints();
        u32 packed = *(const u32*)((const u8*)source + 0xF0);
        const u8* colour = (const u8*)&packed;
        gMaterialColour[0] = colour[0];
        gMaterialColour[1] = colour[1];
        gMaterialColour[2] = colour[2];
        gMaterialColour[3] = colour[3];
        modelDrawJoints(mpModel, 0, 0);
    }
}

static sVector4 sZero4(0.0f, 0.0f, 0.0f, 0.0f);     // set by the unit's static initialiser
