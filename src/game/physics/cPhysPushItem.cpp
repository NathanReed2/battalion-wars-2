// The pushed physics items, their pool and the shape groups
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

u32 sPhysPushItemAllocSize;

#include "game/physics/physVecHelpers.h"

// constructor of cPhysPushItem
cPhysPushItem::cPhysPushItem()
    : mPoolIndex(0), mKey(0), mStartTime(0.0f), mpShape(0), mpBody(0), mMass(0.0f), mRefKind(0), mpRefItem(0), mContactTime(0.0f),
      mpPushFunc(0), mPushArgA(0), mPushArgB(0), mpContactRef(0), mPushScale(1.0f), mOwner(0) {
}

// class operator new of cPhysPushItem: from the physics allocator
void* cPhysPushItem::operator new(u32 size) {
    sPhysPushItemAllocSize = size;
    return physicsAlloc(size);
}

// deletes both children and resets the fields
void cPhysPushItem::reset() {
    if (mpShape) {
        delete mpShape;
        mpShape = 0;
    }
    if (mpBody) {
        delete mpBody;
        mpBody = 0;
    }
    mMass = 0.0f;
    mKey = 0;
    mStartTime = 0.0f;
    mRefKind = 0;
    mpRefItem = 0;
    mContactTime = 0.0f;
    mpPushFunc = 0;
    mPushArgA = 0;
    mPushArgB = 0;
    mpContactRef = 0;
    mPushScale = 1.0f;
    bodyTrackerClearVectors(&mTracker);
    bodyTrackerSetBody(&mTracker, 0);
}

// sets the push callback and its two arguments
void cPhysPushItem::setPushCallback(tPushFunc func, s32 b, s32 c) {
    mpPushFunc = func;
    mPushArgA = b;
    mPushArgB = c;
}

// delivers the contact push: the handle's velocity (no child body) or the item's velocity scaled by its mass over the
// handle's mass scale, times the push scale
extern "C" void physItemDeliverPush(cPhysPushItem* self) {
    sShapeRef* ref;
    if (self->mpPushFunc && (ref = self->mpContactRef) != 0) {
        if ((u32)(ref->mKind - 4) <= 2) {
            cPhysHandle* handle;
            if (ref->mKind == 5) {
                handle = ref->mpItem->getOwner();
            } else {
                handle = (cPhysHandle*)ref->mpItem;
            }
            f32 scale = handle->mPushScale;
            sVector4 push;
            f32 k;
            if (self->mpBody == 0) {
                k = -handle->mMass;
                scaleVec(&push, &handle->mTracker.mVecB, k);
                push.w = 1.0f;
            } else {
                k = self->mMass / physGetMassScale(handle);
                psScaleVec4(&push, &self->mTracker.mVecB, k);
                push.w = 1.0f;
            }
            scaleInPlace(push, scale);
            self->mpPushFunc(self->mPushArgA, self->mPushArgB, &push);
        }
    }
    self->mpContactRef = 0;
}

// forwards the argument to the first child
void cPhysPushItem::forwardToChild(const u8* colour) {
    if (mpShape) {
        mpShape->drawDebug(colour);
    }
}

extern "C" void physItemStepTracker(cPhysPushItem* self, f32 value) {
    bodyTrackerStep(&self->mTracker, value);
}

extern "C" cEngineBody* physWorldCreateBodyIfKind1(void*, cEngineHit* object, int kind) {
    if (object->mKind == 1) {
        return object->createBody(kind);
    }
    return 0;
}

// starts the object as a kind 4 push: a body (made through the world, or the existing
// one) pushed with the value and the position, a shape at the position, both tied to the object
void cPhysPushItem::startBox(f32 value, cEngineHit* world, const f32* position, int arg, u32 flags) {
    mMass = value;
    if (flags & 8) {
        if (mpBody == 0) {
            mpBody = world->createBody(4);
        }
        mpBody->setBoxMass(value, position[0], position[1], position[2]);
    } else {
        mpBody = physWorldCreateBodyIfKind1(this, world, 4);
    }
    if (mpShape == 0) {
        f32 x = position[0];
        f32 y = position[1];
        f32 z = position[2];
        mpShape = world->createBoxShape(x, y, z, (flags & 2) ? kShapeMode4 : kShapeMode0, 0);
    }
    if (mpShape) {
        mpShape->setTransform(gIdentityMatrix.m[0]);
        mpShape->setUserData(&mRefKind);
        if (flags & 1) {
            mRefKind = 2;
        } else {
            mRefKind = 3;
        }
        mpRefItem = this;
        mContactTime = 0.0f;
        if (mpBody) {
            mpBody->addShape(mpShape);
            bodyTrackerSetBody(&mTracker, mpBody);
            mpBody->setPose(arg);
        }
    }
}

// the same for kind 6 (three values)
void cPhysPushItem::startCapsule(f32 a, f32 b, f32 c, cEngineHit* world, int arg, u32 flags) {
    mMass = c;
    if (flags & 8) {
        if (mpBody == 0) {
            mpBody = world->createBody(6);
        }
        mpBody->setCapsuleMass(3, c, b, a);
    } else {
        mpBody = physWorldCreateBodyIfKind1(this, world, 6);
    }
    if (mpShape == 0) {
        mpShape = world->createCapsuleShape(b, a, (flags & 2) ? kShapeMode4 : kShapeMode0, 0);
    }
    if (mpShape) {
        mpShape->setTransform(gIdentityMatrix.m[0]);
        mpShape->setUserData(&mRefKind);
        if (flags & 1) {
            mRefKind = 2;
        } else {
            mRefKind = 3;
        }
        mpRefItem = this;
        mContactTime = 0.0f;
        if (mpBody) {
            mpBody->addShape(mpShape);
            bodyTrackerSetBody(&mTracker, mpBody);
            mpBody->setPose(arg);
        }
    }
}

// the same for kind 5 (two values)
void cPhysPushItem::startSphere(f32 a, f32 b, cEngineHit* world, int arg, u32 flags) {
    mMass = b;
    if (flags & 8) {
        if (mpBody == 0) {
            mpBody = world->createBody(5);
        }
        mpBody->setSphereMass(b, a);
    } else {
        mpBody = physWorldCreateBodyIfKind1(this, world, 5);
    }
    if (mpShape == 0) {
        mpShape = world->createSphereShape(a, (flags & 2) ? kShapeMode4 : kShapeMode0, 0);
    }
    if (mpShape) {
        mpShape->setTransform(gIdentityMatrix.m[0]);
        mpShape->setUserData(&mRefKind);
        if (flags & 1) {
            mRefKind = 2;
        } else {
            mRefKind = 3;
        }
        mpRefItem = this;
        mContactTime = 0.0f;
        if (mpBody) {
            mpBody->addShape(mpShape);
            bodyTrackerSetBody(&mTracker, mpBody);
            mpBody->setPose(arg);
        }
    }
}

// resets the object
void cPhysPushItem::release() {
    reset();
}

extern "C" sPhysObjectPool* physicsCreateObjectPool(sPhysObjectPool* self) {
    for (int i = 0; i < 200; i++) {
        self->mItems[i] = new cPhysPushItem();
    }
    self->mActiveCount = 0;
    return self;
}

// steps the active items, delivers the pushes of the ones whose contact time is this time and ends the ones older
// than a tenth
extern "C" void physPoolStepItems(sPhysObjectPool* self, f32 time, f32 step) {
    self->mActiveCount = 0;
    cPhysPushItem* item;
    for (u32 i = 0; i < 200; i++) {
        item = self->mItems[i];
        if (item && item->mpShape) {
            self->mActiveCount++;
            if (item->mpBody) {
                physItemStepTracker(item, step);
            }
            if (time == item->mContactTime) {
                physItemDeliverPush(item);
            }
            if (time - item->mStartTime >= 0.1f) {
                item->reset();
            }
        }
    }
}

extern "C" cPhysPushItem* physPoolFindByKey(sPhysObjectPool* self, u32 value) {
    cPhysPushItem* item;
    for (u32 i = 0; i < 200; i++) {
        item = self->mItems[i];
        u32 itemValue = item ? item->mKey : 0;
        if (value == itemValue) {
            return item;
        }
    }
    return 0;
}

extern "C" int physPoolEndItemsOfOwner(sPhysObjectPool* self, u32 value) {
    int count = 0;
    for (u32 i = 0; i < 200; i++) {
        cPhysPushItem* item = self->mItems[i];
        u32 itemValue = item ? item->mOwner : 0;
        if (value == itemValue) {
            item->release();
            count++;
        }
    }
    return count;
}

// the item of the key; else a free item or one older than a tenth, restarted for the key at the time; 0 when there is
// none
extern "C" cPhysPushItem* physPoolAcquireItem(sPhysObjectPool* self, u32 key, f32 time, int keepTime) {
    cPhysPushItem* found = physPoolFindByKey(self, key);
    if (found) {
        if (keepTime == 0) {
            found->mStartTime = time;
        }
        return found;
    }
    for (u32 i = 0; i < 200; i++) {
        cPhysPushItem* item = self->mItems[i];
        u32 itemKey = item ? item->mKey : 0;
        if (itemKey == 0) {
            item->reset();
            item->mKey = key;
            item->mStartTime = time;
            return item;
        }
    }
    for (u32 i = 0; i < 200; i++) {
        cPhysPushItem* item = self->mItems[i];
        if (item && time - item->mStartTime >= 0.1f) {
            item->reset();
            item->mKey = key;
            item->mStartTime = time;
            return item;
        }
    }
    return 0;
}

extern "C" void physPoolForwardColour(sPhysObjectPool* self, const u8* colour) {
    for (u32 i = 0; i < 200; i++) {
        cPhysPushItem* item = self->mItems[i];
        if (item->mKey) {
            item->forwardToChild(colour);
        }
    }
}

// class operator new of the slot container
void* sPhysShapeGroup::operator new(u32 size) {
    return physicsAlloc(size);
}

// constructor of the slot container
sPhysShapeGroup::sPhysShapeGroup() : mpBody(0) {
    mCount = 0;
    mpSlots[0] = 0;
    mpSlots[1] = 0;
    mpSlots[2] = 0;
    mpSlots[3] = 0;
    mpSlots[4] = 0;
    mpSlots[5] = 0;
    mpSlots[6] = 0;
    mpSlots[7] = 0;
}

// destructor of the slot container
sPhysShapeGroup::~sPhysShapeGroup() {
    releaseAll();
}

// class operator delete of the slot container: back to the physics allocator
void sPhysShapeGroup::operator delete(void* object) {
    physicsFree(object, 0);
}

// sets the number of slots in use
void sPhysShapeGroup::setCount(s32 count) {
    mCount = count;
}

// sets one entry unless its slot is taken
void sPhysShapeGroup::setEntry(int index, u8 flag, const sVector3* v, const f32* m, f32 value) {
    if (index < 0 || index >= mCount) {
        return;
    }
    cWrapChild* slot = mpSlots[index];
    if (!slot || !slot->getShapeDesc()) {
        cShapePoseEntry* entry = &mEntries[index];
        entry->mShapeKind = flag;
        entry->mMass = value;
        entry->mSize[0] = v->x;
        entry->mSize[1] = v->y;
        entry->mSize[2] = v->z;
        psCopyMtx44(entry->mMatrix, m);
    }
}

// passes the argument to every slot in use
void sPhysShapeGroup::broadcast(const void* arg) {
    for (int i = 0; i < mCount; i++) {
        mpSlots[i]->setUserData(arg);
    }
}

// deletes the finished slot objects and the first object
void sPhysShapeGroup::releaseAll() {
    for (u32 i = 0; i < 8; i++) {
        if (mpSlots[i]) {
            if (mpSlots[i]->getShapeDesc()) {
                delete mpSlots[i];
                mpSlots[i] = 0;
            }
        }
    }
    if (mpBody) {
        delete mpBody;
        mpBody = 0;
    }
    mCount = 0;
}

// makes the container's body (with the size of its first entry, or the size given), one shape per entry at the
// entry's matrix (moved by the position given), all tied to the body
extern "C" int physContainerBuildEngineObjects(sPhysShapeGroup* self, cEngineHit* world, const sVector3* size, const sVector3* position, int a) {
    self->mpBody = 0;
    self->mpSlots[0] = 0;
    self->mpSlots[1] = 0;
    self->mpSlots[2] = 0;
    self->mpSlots[3] = 0;
    self->mpSlots[4] = 0;
    self->mpSlots[5] = 0;
    self->mpSlots[6] = 0;
    self->mpSlots[7] = 0;
    self->mpBody = world->createBody(3);
    if (!self->mpBody) {
        return 0;
    }
    if (size) {
        self->mpBody->setBoxMass(self->mEntries[0].mMass, size->x, size->y, size->z);
    } else {
        switch (self->mEntries[0].mShapeKind) {
        case 0:
            self->mpBody->setBoxMass(self->mEntries[0].mMass, self->mEntries[0].mSize[0], self->mEntries[0].mSize[1], self->mEntries[0].mSize[2]);
            break;
        case 1:
            self->mpBody->setSphereMass(self->mEntries[0].mMass, self->mEntries[0].mSize[0]);
            break;
        case 2:
            self->mpBody->setCapsuleMass(3, self->mEntries[0].mMass, self->mEntries[0].mSize[0], self->mEntries[0].mSize[1]);
            break;
        }
    }
    for (u32 i = 0; i < self->mCount; i++) {
        switch (self->mEntries[i].mShapeKind) {
        case 0:
            self->mpSlots[i] = world->createBoxShape(self->mEntries[i].mSize[0], self->mEntries[i].mSize[1], self->mEntries[i].mSize[2], a, 1);
            break;
        case 1:
            self->mpSlots[i] = world->createSphereShape(self->mEntries[i].mSize[0], a, 1);
            break;
        case 2:
            self->mpSlots[i] = world->createCapsuleShape(self->mEntries[i].mSize[0], self->mEntries[i].mSize[1], a, 1);
            break;
        }
        if (!self->mpSlots[i]->getShapeDesc()) {
            return 0;
        }
        if (position) {
            sVector4 offset = psSub3(*(const sVector4*)&self->mEntries[i].mMatrix[12], sVector4(position->x, position->y, position->z, 1.0f));
            self->mpSlots[i]->setPosition(&offset);
        } else {
            self->mpSlots[i]->setPosition((const sVector4*)&self->mEntries[i].mMatrix[12]);
        }
        sVector3 zero = {0, 0, 0};
        self->mpSlots[i]->setOrientation(self->mEntries[i].mMatrix);
    }
    for (u32 i = 0; i < self->mCount; i++) {
        self->mpBody->addShape(self->mpSlots[i]);
    }
    return 1;
}

// switches the container's body and slots on
void sPhysShapeGroup::enable() {
    mpBody->setLinearVelocity(0.0f, 0.0f, 0.0f);
    mpBody->setAngularVelocity(0.0f, 0.0f, 0.0f);
    mpBody->setEnabled(1);
    mpBody->setCollisionEnabled(1);
    for (int i = 0; i < mCount; i++) {
        mpSlots[i]->setCollisionEnabled(1);
    }
}

// switches the container's body and slots off
void sPhysShapeGroup::disable() {
    mpBody->setEnabled(0);
    mpBody->setLinearVelocity(0.0f, 0.0f, 0.0f);
    mpBody->setAngularVelocity(0.0f, 0.0f, 0.0f);
    mpBody->setCollisionEnabled(0);
    for (int i = 0; i < mCount; i++) {
        mpSlots[i]->setCollisionEnabled(0);
    }
}

// forwards to the container's body
void sPhysShapeGroup::forwardToBody(int value) {
    if (mpBody) {
        mpBody->setSolverIterationCount(value);
    }
}
