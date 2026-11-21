// The height field tile wrapper and its description
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

u32 sAgeiaHeightTileAllocSize;

#include "game/physics/physVecHelpers.h"
#include "game/cPhysicsHeightTile.h"

// creates the 40 wrappers of a pool and returns the pool
extern "C" sHeightTilePool* physicsCreateItemPool(sHeightTilePool* self, cPhysicsStepper* stepper) {
    heightGridPoolInit(self, stepper, 0);
    for (int i = 0; i < 40; i++) {
        cAgeiaHeightTile* item = new cAgeiaHeightTile();
        self->mItems[(u32)i] = item;
        item->setOwner((int)stepper);
    }
    return self;
}

// class operator new of cPhysicsHeightTile: from the physics allocator
void* cPhysicsHeightTile::operator new(u32 size) {
    return physicsAlloc(size);
}

// constructor of cAgeiaHeightTile
cAgeiaHeightTile::cAgeiaHeightTile() {
    mpActor = 0;
    mpShape = 0;
    mpHeightField = 0;
}

// destructor
cAgeiaHeightTile::~cAgeiaHeightTile() {
    reset();
}

// class operator new of cAgeiaHeightTile: from the physics allocator
void* cAgeiaHeightTile::operator new(u32 size) {
    sAgeiaHeightTileAllocSize = size;
    return physicsAlloc(size);
}

// class operator delete of cAgeiaHeightTile: back to the physics allocator
void cAgeiaHeightTile::operator delete(void* object) {
    physicsFree(object, 0);
}

struct sShapeDesc;

// lowest and highest height of the grid -> centre of the range and the step 0.05; stores each sample in 1/20 units
// from the centre with the material numbers of its kind
extern int gHeightGridKindMaterialSlot[4];

inline int materialSlot(int kind) {
    if (kind >= 0 && kind < 4) {
        return gHeightGridKindMaterialSlot[kind];
    }
    return gHeightGridKindMaterialSlot[0];
}

extern "C" void heightGridFillSamples(cAgeiaHeightTile* self, f32* centre, f32* step) {
    f32 lowest = 3.402823466e+38f;
    f32 highest = -3.402823466e+38f;
    cAgeiaScene* owner = (cAgeiaScene*)self->mOwner;
    int i;
    for (i = 0; i < 16; i++) {
        lowest = minByDifference(self->mfHeights[i], lowest);
        highest = maxByDifference(self->mfHeights[i], highest);
    }
    *step = 0.05f;
    *centre = 0.5f * (lowest + highest);
    for (i = 0; i < 16; i++) {
        self->mSamples[i].mHeight = (s16)(20.0f * (self->mfHeights[i] - *centre));
        self->mSamples[i].mMaterialA = owner->mpSlotMaterials[materialSlot(self->mMaterials[i])]->getMaterialIndex();
        self->mSamples[i].mMaterialB = owner->mpSlotMaterials[materialSlot(self->mMaterials[i])]->getMaterialIndex();
    }
}

// samples the world around the position and makes the height field and its actor
int cAgeiaHeightTile::buildFromWorld(cWorld* world, f32* position) {
    mbValid = heightGridSampleWorld(this, world, position);
    f32 centre;
    f32 step;
    heightGridFillSamples(this, &centre, &step);
    release();
    if (mbValid) {
        sHeightFieldDesc fieldDesc;
        fieldDesc.mFormat = 1;
        fieldDesc.mFlags = 0;
        fieldDesc.mColumns = 4;
        fieldDesc.mRows = 4;
        fieldDesc.mVerticalExtent = -1000.0f;
        fieldDesc.mConvexEdgeThreshold = 0.0f;
        fieldDesc.mpSamples = mSamples;
        fieldDesc.mStride = 4;
        mpHeightField = gAgeiaEngine->mpEngine->createHeightField(&fieldDesc);
        NxHeightFieldShapeDesc shape;
        shape.heightField = mpHeightField;
        shape.heightScale = step;
        shape.rowScale = kHeightGridCellSize / 3.0f;
        shape.columnScale = kHeightGridCellSize / 3.0f;
        shape.holeMaterial = 32;
        shape.meshFlags = 1;
        cAgeiaScene* owner = (cAgeiaScene*)mOwner;
        sNewActorDesc desc;
        desc.flags |= 0x80;
        sVector3 corner;
        f32 z = position[1];
        corner.y = centre;
        corner.x = position[0];
        corner.z = z;
        desc.mPose.m[9] = corner.x;
        desc.mPose.m[10] = corner.y;
        desc.mPose.m[11] = corner.z;
        desc.mShapes.pushBack(&shape);
        mpActor = owner->getWorld()->createActor(&desc);
        mpActor->setGroup(2);
        mpShape = *mpActor->getShapes();
        mpShape->setUserData((int)&mRecord);
    }
    return mbValid;
}

// sets the defaults
void NxHeightFieldShapeDesc::setToDefault() {
    initDefaults();
    heightField = 0;
    heightScale = 1.0f;
    rowScale = 1.0f;
    columnScale = 1.0f;
    materialIndexHighBits = 0;
    holeMaterial = 0;
    meshFlags = 0;
}

// destructor
inline NxHeightFieldShapeDesc::~NxHeightFieldShapeDesc() {}

// a flat height field over the box, at the matrix's height
int cAgeiaHeightTile::buildFlatForBox(const f32* matrix, const f32* box) {
    f32 height = matrix[13] + box[5];
    for (int i = 0; i < 16; i++) {
        mfHeights[i] = height;
        mMaterials[i] = 1;
    }
    f32 extent[2];
    extent[0] = box[4] - box[0];
    extent[1] = box[6] - box[2];
    mbValid = 1;
    f32 centre;
    f32 step;
    heightGridFillSamples(this, &centre, &step);
    release();
    if (mbValid) {
        sHeightFieldDesc fieldDesc;
        fieldDesc.mFlags = 0;
        fieldDesc.mColumns = 4;
        fieldDesc.mRows = 4;
        fieldDesc.mVerticalExtent = -0.25f;
        fieldDesc.mConvexEdgeThreshold = 0.0f;
        fieldDesc.mpSamples = mSamples;
        fieldDesc.mStride = 4;
        mpHeightField = gAgeiaEngine->mpEngine->createHeightField(&fieldDesc);
        NxHeightFieldShapeDesc shape;
        shape.heightField = mpHeightField;
        shape.heightScale = step;
        shape.rowScale = extent[0] / 3.0f;
        shape.columnScale = extent[1] / 3.0f;
        shape.holeMaterial = 32;
        shape.meshFlags = 1;
        cAgeiaScene* owner = (cAgeiaScene*)mOwner;
        sNewActorDesc desc;
        desc.flags |= 0x80;
        desc.mShapes.pushBack(&shape);
        mpActor = owner->getWorld()->createActor(&desc);
        sActorMat34 pose;
        pose.m[0] = matrix[0];
        pose.m[1] = matrix[4];
        pose.m[2] = matrix[8];
        pose.m[3] = matrix[1];
        pose.m[4] = matrix[5];
        pose.m[5] = matrix[9];
        pose.m[6] = matrix[2];
        pose.m[7] = matrix[6];
        pose.m[8] = matrix[10];
        pose.m[9] = matrix[12];
        pose.m[10] = matrix[13];
        pose.m[11] = matrix[14];
        sVector4 moved;
        psXformDirWAfterHigh(&moved, box, matrix);
        sVector3 position;                  // the pose's own translation moved, at the samples' centre height
        set3(position, pose.m[9] + moved.x, centre, pose.m[11] + moved.z);
        pose.m[9] = position.x;
        pose.m[10] = position.y;
        pose.m[11] = position.z;
        mpActor->setGlobalPose(&pose);
        mpActor->setGroup(2);
        mpShape = *mpActor->getShapes();
        mpShape->setUserData((int)&mRecord);
    }
    return 0;
}

// sets the argument and the self link
void cAgeiaHeightTile::setOwner(int arg) {
    mOwner = arg;
    mRecord.mKind = 1;
    mRecord.mpOwner = this;
}

// releases and clears the flags
void cAgeiaHeightTile::reset() {
    release();
    mbValid = 0;
    mbInUse = 0;
}

inline cEngineLinkA* linkOf(const cAgeiaHeightTile* object) { return object->mpActor; }

// releases the linked object and the sink entry
void cAgeiaHeightTile::release() {
    cEngineLinkA* link = mpActor;
    if (link && mpShape) {
        link->getScene()->releaseActor(linkOf(this));
        mpActor = 0;
        mpShape = 0;
    }
    cEngineHeightField* entry = mpHeightField;
    if (entry) {
        gAgeiaEngine->mpEngine->releaseHeightField(entry);
        mpHeightField = 0;
    }
}

// checks the description
bool NxHeightFieldShapeDesc::isValid() const {
    if (heightField == 0) {
        return 0;
    }
    if (heightScale <= 1.1920929e-7f) {
        return 0;
    }
    if (std::fabs(rowScale) <= 1.1920929e-7f) {
        return 0;
    }
    if (std::fabs(columnScale) <= 1.1920929e-7f) {
        return 0;
    }
    switch (heightField->getFormat()) {
    case 1:
        if (materialIndexHighBits & 0x7F) {
            return 0;
        }
        if (holeMaterial != (holeMaterial & 0x7F)) {
            return 0;
        }
        break;
    default:
        return 0;
    }
    if (meshFlags & ~1) {
        return 0;
    }
    return baseValid();
}
