// NxMaterial: the material interface.
#ifndef PHYSX_NXMATERIAL_H
#define PHYSX_NXMATERIAL_H

#include "physx/Material.h"
#include "physx/px_types.h"

class NxVec3;
class NxScene;

// Methods that take or return a vector use the core material's own three-float blocks (Material.h).
class NxMaterial {
public:
    NxMaterial() : userData(0) {}
    virtual ~NxMaterial() {}
    virtual u16 getMaterialIndex() = 0;
    virtual void loadFromDesc(const NxMaterialDesc&) = 0;
    virtual void saveToDesc(NxMaterialDesc&) const = 0;
    virtual NxScene* getScene() = 0;
    virtual void setDynamicFriction(f32) = 0;
    virtual f32 getDynamicFriction() const = 0;
    virtual void setStaticFriction(f32) = 0;
    virtual f32 getStaticFriction() const = 0;
    virtual void setRestitution(f32) = 0;
    virtual f32 getRestitution() const = 0;
    virtual void setDynamicFrictionV(f32) = 0;
    virtual f32 getDynamicFrictionV() const = 0;
    virtual void setStaticFrictionV(f32) = 0;
    virtual f32 getStaticFrictionV() const = 0;
    virtual void setDirOfAnisotropy(NxVec3&) = 0;
    virtual NxVec3 getDirOfAnisotropy() const = 0;
    virtual void setFlags(int) = 0;
    virtual int getFlags() const = 0;
    virtual void setFrictionCombineMode(int) = 0;
    virtual int getFrictionCombineMode() = 0;
    virtual void setRestitutionCombineMode(int) = 0;
    virtual int getRestitutionCombineMode() = 0;
    virtual void setSpring(NvMaterialSpringDesc&) = 0;
    virtual NvMaterialSpringDesc getSpring() const = 0;

  u32 userData;    // zeroed by the inline constructor
};

#endif
