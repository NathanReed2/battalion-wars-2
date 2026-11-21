// Material: the core material behind NpMaterial. 25 virtual members in the SDK's NxMaterial order; no virtual
// destructor (~Material is a plain function).
#ifndef PHYSX_MATERIAL_H
#define PHYSX_MATERIAL_H

#include "physx/px_types.h"
#include "physx/NxVec3.h"

class NxMaterial;      // the material interface
class NxMaterial;

// the spring of a material: a 12-byte block allocated on its own, read back as three f32
struct NvMaterialSpringDesc {
    NvMaterialSpringDesc()
        : spring(0.0f)
        , damper(0.0f)
        , targetValue(0.0f)
    {
    }
    NvMaterialSpringDesc(const NvMaterialSpringDesc& other)
        : spring(other.spring)
        , damper(other.damper)
        , targetValue(other.targetValue)
    {
    }

    f32 spring;
    f32 damper;
    f32 targetValue;
};

// The SDK's NxCombineMode (NxMaterialDesc.h): combines two values by it; a pair takes the larger mode.
enum NxCombineMode {
    NX_CM_AVERAGE = 0,
    NX_CM_MIN = 1,
    NX_CM_MULTIPLY = 2,
    NX_CM_MAX = 3
};

// The SDK's material description (MaterialCombiner::combineAnisotropicFriction takes two; Material keeps one).
class NxMaterialDesc {
public:
    NxMaterialDesc() { setToDefault(); }
    void setToDefault()
    {
        dynamicFriction = 0.0f;
        staticFriction = 0.0f;
        restitution = 0.0f;
        dynamicFrictionV = 0.0f;
        staticFrictionV = 0.0f;
        dirOfAnisotropy.x = 1.0f;
        dirOfAnisotropy.y = 0.0f;
        dirOfAnisotropy.z = 0.0f;
        flags = 0;
        frictionCombineMode = NX_CM_AVERAGE;
        restitutionCombineMode = NX_CM_AVERAGE;
        spring = 0;
    }

  f32 dynamicFriction;
  f32 staticFriction;
  f32 restitution;
  f32 dynamicFrictionV;
  f32 staticFrictionV;
  NxVec3 dirOfAnisotropy;      // rotated into world space by the shape's pose
  u32 flags;                   // bit 0 anisotropic, bit 2 spring contact
  int frictionCombineMode;     // NxCombineMode
  int restitutionCombineMode;
  NvMaterialSpringDesc* spring;      // Material owns a copy
};

// Material's base: abstract, with the description, so that Material's constructor fills the description's
// defaults before it stores its table
class MaterialDescBase {
public:
    virtual u16 getMaterialIndex() = 0;

  NxMaterialDesc mDesc;
};

class Material : public MaterialDescBase {
public:
    Material(u16 index);
    ~Material();          // frees the spring block, then this through gPxAllocator when asked
    static void operator delete(void* block);  // defined inline in Joint.cpp
    static void* operator new(unsigned long size, int type);  // defined inline in Joint.cpp

    virtual u16 getMaterialIndex();
    virtual void loadFromDesc(const NxMaterialDesc& desc);
    virtual void saveToDesc(NxMaterialDesc& desc) const;
    virtual void setDynamicFriction(f32 value);
    virtual f32 getDynamicFriction() const;
    virtual void setStaticFriction(f32 value);
    virtual f32 getStaticFriction() const;
    virtual void setRestitution(f32 value);
    virtual f32 getRestitution() const;
    virtual void setDynamicFrictionV(f32 value);
    virtual f32 getDynamicFrictionV() const;
    virtual void setStaticFrictionV(f32 value);
    virtual f32 getStaticFrictionV() const;
    virtual void setDirOfAnisotropy(const NxVec3& dir);
    virtual NxVec3 getDirOfAnisotropy() const;
    virtual void setFlags(u32 flags);
    virtual u32 getFlags() const;
    virtual void setFrictionCombineMode(int mode);
    virtual int getFrictionCombineMode() const;
    virtual void setRestitutionCombineMode(int mode);
    virtual int getRestitutionCombineMode() const;
    virtual void setSpring(const NvMaterialSpringDesc& spring);
    virtual NvMaterialSpringDesc getSpring() const;  // zeros when there is none
    virtual void setNxMaterial(NxMaterial* material);  // NpMaterial's constructor passes itself
    virtual NxMaterial* getNxMaterial();

  u16 mMaterialIndex;
  u16 mNextFree;   // zeroed by the constructor
  NxMaterial* mNxMaterial;
};

class Shape;   // the core shape
class Scene;

// The pair rules: how two materials combine.
class MaterialCombiner {
public:
    // The combined material of a pair; the frictions are named by the U / V axes of the anisotropy.
    struct CombinedMaterial {
        inline CombinedMaterial();   // defined in NearPhasePairCache.cpp

  f32 staticFrictionV;
  f32 staticFriction;
  f32 dynamicFriction;
  f32 dynamicFrictionV;
  NxVec3 dirOfAnisotropy;   // in world space
  u32 flags;                // 1 anisotropic, 0x10 no friction; 0x20 from the materials' flags
    };

    struct CombinedRestitution {
  f32 restitution;
  u32 flags;   // the pair's spring contact bit (4)
    };

    static void combineRestitution(Scene& scene, u32 materials, CombinedRestitution& result);
    static void combineFriction(Scene& scene, Shape** shapes, u32 materials, f32 scale, const NxVec3& normal,
                                CombinedMaterial& result, NxVec3& tangent0, NxVec3& tangent1);
    static void combineAnisotropicFriction(const Shape& shape, const NxMaterialDesc& anisotropic,
                                           const NxMaterialDesc& other, f32 scale, CombinedMaterial& result);
    static f32 combine(f32 a, f32 b, int mode);  // by NxCombineMode
};

#endif
