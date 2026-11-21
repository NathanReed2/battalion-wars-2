// NpMaterial: the material implementation of NxMaterial: the interface, a ReadWriteMutex and the members.
#ifndef PHYSX_NPMATERIAL_H
#define PHYSX_NPMATERIAL_H

#include "physx/NxMaterial.h"
#include "physx/ReadWriteMutex.h"

class Material;   // core material (Material.h)
class NpScene;   // scene implementation

class NpMaterial : public NxMaterial, public ReadWriteMutex {
public:
    static void* operator new(unsigned long, int);   // defined inline in NpScene.cpp
    static void operator delete(void*);   // defined inline in NpMaterial.cpp
    NpMaterial(Material*, u16, NpScene*);   // the core material, its index, the scene
    virtual ~NpMaterial();
    virtual u16 getMaterialIndex();
    virtual void loadFromDesc(const NxMaterialDesc&);
    virtual void saveToDesc(NxMaterialDesc&) const;
    virtual NxScene* getScene();
    virtual void setDynamicFriction(f32);
    virtual f32 getDynamicFriction() const;
    virtual void setStaticFriction(f32);
    virtual f32 getStaticFriction() const;
    virtual void setRestitution(f32);
    virtual f32 getRestitution() const;
    virtual void setDynamicFrictionV(f32);
    virtual f32 getDynamicFrictionV() const;
    virtual void setStaticFrictionV(f32);
    virtual f32 getStaticFrictionV() const;
    virtual void setDirOfAnisotropy(NxVec3&);
    virtual NxVec3 getDirOfAnisotropy() const;
    virtual void setFlags(int);
    virtual int getFlags() const;
    virtual void setFrictionCombineMode(int);
    virtual int getFrictionCombineMode();
    virtual void setRestitutionCombineMode(int);
    virtual int getRestitutionCombineMode();
    virtual void setSpring(NvMaterialSpringDesc&);
    virtual NvMaterialSpringDesc getSpring() const;

  Material* mCoreMaterial;    // the core material
  u16 mMaterialIndex;    // the material index
  u8 pad_1A[2];
  NpScene* mScene;    // the scene
};

#endif
