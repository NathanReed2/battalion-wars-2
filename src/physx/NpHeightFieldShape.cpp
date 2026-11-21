// NpHeightFieldShape: the height-field shape implementation: constructor, destructor,
// the methods, the description load and save and the mass contribution.

#include "physx/NxBounds3.h"
#include "physx/NxBox.h"
#include "physx/NxCapsule.h"
#include "physx/NxMat33.h"
#include "physx/NxMat34.h"
#include "physx/NxRay.h"
#include "physx/NxSphere.h"
#include "physx/NxUserAllocator.h"
#include "physx/NxVec3.h"
#include "physx/NxMatInline.h"
#include "physx/NxMath.h"
#include "physx/NpShapeDesc.h"
#include "physx/NpHeightFieldShape.h"
#include "physx/NpHeightField.h"
#include "physx/px_libc.h"
#include "physx/Shape.h"
#include "physx/px_types.h"

extern "C" bool trylock__7NxMutexFv(u32 lock); // FPU, returns true
extern "C" bool unlock__7NxMutexFv(u32 lock); // FPU
#include "physx/NxMutexTryLock.h"

extern "C" char* getName(void* key);            // NpPhysicsSDK.cpp
extern "C" void setName__12NpPhysicsSDKFPCvPCc(void* key, char* name); // NpPhysicsSDK.cpp

// NpScene: the shape methods of the secondary base
extern "C" void setLocalPose__7NpShapeFRC7NxMat34(NpShape& shape, NxMat34* matrix);
extern "C" void setLocalPosition__7NpShapeFRC6NxVec3(NpShape& shape, NxVec3* vector);
extern "C" void setLocalOrientation__7NpShapeFRC7NxMat33(NpShape& shape, NxMat33* matrix3);
extern "C" void setGlobalPose__7NpShapeFRC7NxMat34(NpShape& shape, NxMat34* matrix);
extern "C" void setGlobalPosition__7NpShapeFRC6NxVec3(NpShape& shape, const NxVec3* vector);
extern "C" void setGlobalOrientation__7NpShapeFRC7NxMat33(NpShape& shape, const NxMat33* matrix3);
extern "C" NxMat34 getLocalPose__7NpShapeCFv(const NpShape& shape);
extern "C" NxVec3 getLocalPosition__7NpShapeCFv(const NpShape& shape);
extern "C" NxMat33 getLocalOrientation__7NpShapeCFv(const NpShape& shape);
extern "C" NxMat34 getGlobalPose__7NpShapeCFv(const NpShape& shape);
extern "C" NxVec3 getGlobalPosition__7NpShapeCFv(const NpShape& shape);
extern "C" NxMat33 getGlobalOrientation__7NpShapeCFv(const NpShape& shape);
extern "C" void setCCDSkeleton(NpShape& shape, NxCCDSkeleton* other);
extern "C" void saveToDesc__7NpShapeCFR11NxShapeDescPv(const NpShape&, NpShapeDesc&, u32 id);          // the common fields into a description
extern "C" void loadFromDesc__7NpShapeFRC11NxShapeDescPPv(NpShape&, const NpShapeDesc*, u32* id);    // the common fields from a description
extern "C" void PxBoxMassPropertiesAtPose(void* record, NxVec3* halfSides, NxMat34* pose); // Actor.cpp

// The height-field shape's description: the fields after the base's are its own
// (the height field, the height / row / column scales, the material index high bits, the hole material, the flags)
class NpHeightFieldShapeDesc : public NpShapeDesc {
};

inline void NpHeightFieldShape::operator delete(void* block)
{
    gPxAllocator->free(block);
}

void NpHeightFieldShape::setNvShape(Shape* shape)
{
    mCoreShape = shape;
    NxShapeInterface::mNvShape = shape;
}

NxActor* NpHeightFieldShape::getActor()
{
    return mActor;
}

int NpHeightFieldShape::getType()
{
    return mCoreShape->getShapeType();
}

void NpHeightFieldShape::setGroup(u16 id)
{
    API_LOCK(lock, *this);
    mCoreShape->setGroup(id);
}

u16 NpHeightFieldShape::getGroup()
{
    return mCoreShape->getGroup();
}

void NpHeightFieldShape::getWorldBounds(NxBounds3& out)
{
    mCoreShape->getWorldBounds(&out);
}

// sets (on) or clears the flag bits in the core shape's flags. The trigger bits (7) are tested first; that
// test reads the flags without using them
void NpHeightFieldShape::setFlag(int flag, int on)
{
    API_LOCK(lock, *this);
    if ((flag & 7) && (!on || (mCoreShape->getFlags() & 7)) && !on) {
        mCoreShape->getFlags();
    }
    if (on) {
        mCoreShape->setFlags(flag | mCoreShape->getFlags());
    } else {
        mCoreShape->setFlags(~flag & mCoreShape->getFlags());
    }
}

bool NpHeightFieldShape::getFlag(int query) const
{
    return (mCoreShape->getFlags() & query) != 0;
}

void NpHeightFieldShape::setLocalPose(NxMat34& matrix)
{
    API_LOCK(lock, *this);
    setLocalPose__7NpShapeFRC7NxMat34(*this, &matrix);
}

void NpHeightFieldShape::setLocalPosition(NxVec3& vector)
{
    API_LOCK(lock, *this);
    setLocalPosition__7NpShapeFRC6NxVec3(*this, &vector);
}

void NpHeightFieldShape::setLocalOrientation(NxMat33& matrix3)
{
    API_LOCK(lock, *this);
    setLocalOrientation__7NpShapeFRC7NxMat33(*this, &matrix3);
}

void NpHeightFieldShape::setGlobalPose(NxMat34& matrix)
{
    API_LOCK(lock, *this);
    setGlobalPose__7NpShapeFRC7NxMat34(*this, &matrix);
}

void NpHeightFieldShape::setGlobalPosition(const NxVec3& vector)
{
    API_LOCK(lock, *this);
    setGlobalPosition__7NpShapeFRC6NxVec3(*this, &vector);
}

void NpHeightFieldShape::setGlobalOrientation(const NxMat33& matrix3)
{
    API_LOCK(lock, *this);
    setGlobalOrientation__7NpShapeFRC7NxMat33(*this, &matrix3);
}

void NpHeightFieldShape::setMaterial(u16 index)
{
    API_LOCK(lock, *this);
    mCoreShape->setMaterial(index);
}

u16 NpHeightFieldShape::getMaterial()
{
    return mCoreShape->getMaterial();
}

void NpHeightFieldShape::setSkinWidth(f32 amount)
{
    API_LOCK(lock, *this);
    mCoreShape->setSkinWidth(amount);
}

f32 NpHeightFieldShape::getSkinWidth()
{
    return mCoreShape->getSkinWidth();
}

void NpHeightFieldShape::setCCDSkeleton(NxCCDSkeleton* other)
{
    API_LOCK(lock, *this);
    ::setCCDSkeleton(*this, other);
}

// the CCD skeleton (the core's), none without one
NxCCDSkeleton* NpHeightFieldShape::getCCDSkeleton()
{
    if (mCoreShape->getCCDSkeleton()) {
        return ((NxCCDSkeleton*)mCoreShape->getCCDSkeleton())->getNxCCDSkeleton();
    }
    return 0;
}

char* NpHeightFieldShape::getName()
{
    return ::getName(this);
}

void NpHeightFieldShape::setName(char* name)
{
    API_LOCK(lock, *this);
    setName__12NpPhysicsSDKFPCvPCc(this, name);
}

NxMat34 NpHeightFieldShape::getLocalPose() const
{
    return getLocalPose__7NpShapeCFv(*this);
}

NxVec3 NpHeightFieldShape::getLocalPosition()
{
    return getLocalPosition__7NpShapeCFv(*this);
}

NxMat33 NpHeightFieldShape::getLocalOrientation()
{
    return getLocalOrientation__7NpShapeCFv(*this);
}

NxMat34 NpHeightFieldShape::getGlobalPose()
{
    return getGlobalPose__7NpShapeCFv(*this);
}

NxVec3 NpHeightFieldShape::getGlobalPosition() const
{
    return getGlobalPosition__7NpShapeCFv(*this);
}

NxMat33 NpHeightFieldShape::getGlobalOrientation() const
{
    return getGlobalOrientation__7NpShapeCFv(*this);
}

bool NpHeightFieldShape::raycast(NxRay& ray, int flags, NxRaycastHit& dest, int mask, f32 limit)
{
    return mCoreShape->raycast(&ray, limit, flags, &dest, mask);
}

bool NpHeightFieldShape::checkOverlapSphere(NxSphere& sphere)
{
    return mCoreShape->checkOverlapSphere(&sphere);
}

bool NpHeightFieldShape::checkOverlapOBB(NxBox& box)
{
    return mCoreShape->checkOverlapOBB(&box);
}

bool NpHeightFieldShape::checkOverlapAABB(NxBounds3& area)
{
    return mCoreShape->checkOverlapAABB(&area);
}

bool NpHeightFieldShape::checkOverlapCapsule(NxCapsule& capsule)
{
    return mCoreShape->checkOverlapCapsule(&capsule);
}

void NpHeightFieldShape::setGroupsMask(NxGroupsMask& groups)
{
    API_LOCK(lock, *this);
    mCoreShape->setGroupsMask(&groups);
}

NxGroupsMask NpHeightFieldShape::getGroupsMask()
{
    return mCoreShape->getGroupsMask();
}

NpHeightFieldShape::NpHeightFieldShape()
{
}

NpHeightFieldShape::~NpHeightFieldShape()
{
    if (mCoreShape) {
        ((NpHeightField*)mCoreShape->getHeightField())->mInstanceCount -= 1;
    }
}

NpHeightField* NpHeightFieldShape::getHeightField() const
{
    return (NpHeightField*)mCoreShape->getHeightField();
}

f32 NpHeightFieldShape::getHeightScale() const
{
    return mCoreShape->getHeightScale();
}

f32 NpHeightFieldShape::getRowScale() const
{
    return mCoreShape->getRowScale();
}

f32 NpHeightFieldShape::getColumnScale() const
{
    return mCoreShape->getColumnScale();
}

u16 NpHeightFieldShape::getMaterialIndexHighBits() const
{
    return mCoreShape->getMaterialIndexHighBits();
}

u16 NpHeightFieldShape::getHoleMaterial() const
{
    return mCoreShape->getHoleMaterial();
}

int NpHeightFieldShape::getMeshFlags() const
{
    return mCoreShape->getMeshFlags();
}

void NpHeightFieldShape::setHeightScale(f32 scale)
{
    API_LOCK(lock, *this);
    mCoreShape->setHeightScale(scale);
}

void NpHeightFieldShape::setRowScale(f32 scale)
{
    API_LOCK(lock, *this);
    mCoreShape->setRowScale(scale);
}

void NpHeightFieldShape::setColumnScale(f32 scale)
{
    API_LOCK(lock, *this);
    mCoreShape->setColumnScale(scale);
}

void NpHeightFieldShape::setMaterialIndexHighBits(u16 bits)
{
    API_LOCK(lock, *this);
    mCoreShape->setMaterialIndexHighBits(bits);
}

void NpHeightFieldShape::setHoleMaterial(u16 index)
{
    API_LOCK(lock, *this);
    mCoreShape->setHoleMaterial(index);
}

void NpHeightFieldShape::setMeshFlags(u32 flags)
{
    API_LOCK(lock, *this);
    mCoreShape->setMeshFlags(flags);
}

// the description save: the height field, its scales, the material bits and the flags, then the common
// fields
void NpHeightFieldShape::saveToDesc(NpHeightFieldShapeDesc& desc) const
{
    API_LOCK(lock, *this);
    desc.heightField = (NpHeightField*)mCoreShape->getHeightField();
    desc.paramY = mCoreShape->getHeightScale();
    desc.paramW = mCoreShape->getColumnScale();
    desc.paramZ = mCoreShape->getRowScale();
    desc.materialIndexHighBits = mCoreShape->getMaterialIndexHighBits();
    desc.holeMaterial = mCoreShape->getHoleMaterial();
    desc.meshFlags = mCoreShape->getMeshFlags();
    saveToDesc__7NpShapeCFR11NxShapeDescPv(*this, desc, NxShapeInterface::userData);
}

// the shape's common fields from the description, then its name
bool NpHeightFieldShape::loadDesc(const NpShapeDesc* desc)
{
    u8 scratch[0x8000];
    loadFromDesc__7NpShapeFRC11NxShapeDescPPv(*this, desc, &this->NxShapeInterface::userData);
    setName__12NpPhysicsSDKFPCvPCc(this, (char*)desc->userDataAndName[1]);
    return true;
}

// the mass contribution: a box over the field (half its row and column extents; the height range 32767.5
// times the height scale) at the local pose moved by the half extents
bool NpHeightFieldShape::addTensorContribution(void* record) const
{
    NxVec3 halfExtents;
    f32 rowScale = mCoreShape->getRowScale();
    f32 halfRows = 0.5f * (f32)((NpHeightField*)mCoreShape->getHeightField())->getNbRows();
    halfExtents.x = halfRows * rowScale;
    halfExtents.y = 0.0f;
    f32 columnScale = mCoreShape->getColumnScale();
    f32 halfColumns = 0.5f * (f32)((NpHeightField*)mCoreShape->getHeightField())->getNbColumns();
    halfExtents.z = halfColumns * columnScale;
    NxMat34 pose(true);
    pose.rotation = getLocalPose().rotation;
    const NxVec3& local = getLocalPose().translation;
    pose.translation = nxVecPlus(local, nxMat34Times(getLocalPose(), halfExtents));
    NxVec3 dims;
    dims.x = NxMath::abs(halfExtents.x);
    dims.y = 32767.5f * mCoreShape->getHeightScale();
    dims.z = NxMath::abs(halfExtents.z);
    PxBoxMassPropertiesAtPose(record, &dims, &pose);
    return true;
}

int NpHeightFieldShape::getTriangle(NxVec3* vertices, NxVec3* edgeVertices, u32* flags, u32 index, int edge)
{
    return mCoreShape->getTriangle(vertices, edgeVertices, flags, index, edge);
}

// overlapAABBTriangles (the bounds by value, forwarded by value)
int NpHeightFieldShape::overlapAABBTriangles(NxBounds3 bounds, u32 flags, u32& count, const u32*& list) const
{
    return mCoreShape->overlapAABBTriangles(bounds, flags, count, list);
}

// NxBounds3's deleting destructor (NxBounds3.h)

int NpHeightFieldShape::isShapePointOnHeightField(f32 x, f32 z)
{
    return mCoreShape->isShapePointOnHeightField(x, z);
}

f32 NpHeightFieldShape::getHeightAtShapePoint(f32 x, f32 z)
{
    return mCoreShape->getHeightAtShapePoint(x, z);
}

int NpHeightFieldShape::getMaterialAtShapePoint(f32 x, f32 z)
{
    return mCoreShape->getMaterialAtShapePoint(x, z);
}

NxVec3 NpHeightFieldShape::getNormalAtShapePoint(f32 x, f32 z) const
{
    NxVec3 n = mCoreShape->getNormalAtShapePoint(x, z);
    f32 length = PxFastSqrt(n.x * n.x + n.y * n.y + n.z * n.z);
    if (length) {
        f32 scale = 1.0f / length;
        n.x = n.x * scale;
        n.y = n.y * scale;
        n.z = n.z * scale;
    }
    return n;
}

NxVec3 NpHeightFieldShape::getSmoothNormalAtShapePoint(f32 x, f32 z) const
{
    NxVec3 n = mCoreShape->getSmoothNormalAtShapePoint(x, z);
    f32 length = PxFastSqrt(n.x * n.x + n.y * n.y + n.z * n.z);
    if (length) {
        f32 scale = 1.0f / length;
        n.x = n.x * scale;
        n.y = n.y * scale;
        n.z = n.z * scale;
    }
    return n;
}
