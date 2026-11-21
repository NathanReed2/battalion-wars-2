#ifndef GAME_PHYSICS_CENGINEINTERFACES_H
#define GAME_PHYSICS_CENGINEINTERFACES_H
#include "game/sVector3.h"
#include "game/sVector4.h"
#include "game/kuju_ps.h"
#include "game/cMatrix4x4.h"
#include "game/net/cFxMemoryHeapDougLea.h"
#include "game/cAgeiaBody.h"
#include "game/physics_calls.h"
#include "game/cPhysicsEngine.h"
#include "game/physics_scene_calls.h"
#include "game/sNewActorDesc.h"
#include "game/cAgeiaEngine.h"

// NMWException.h, which the game code cannot include (it needs the MSL headers)
typedef void* ctor_dtor_ptr;
extern "C" {
void __construct_array(void*, ctor_dtor_ptr, ctor_dtor_ptr, unsigned long, unsigned long);
void __destroy_arr(void*, ctor_dtor_ptr, unsigned long, unsigned long);
}

extern sVector4 gAxisX;
extern sVector4 gAxisZ;

// Last allocation size of each wrapper class (the class operator new stores it before calling the allocator)
extern u32 sAgeiaD6JointAllocSize;
extern f32 kD6JointMotorOverride;   // a float, read by cAgeiaD6Joint
extern u32 sAgeiaRevoluteJointAllocSize;
extern u32 sAgeiaShapeAllocSize;
extern u32 sAgeiaHeightTileAllocSize;
extern u32 sAgeiaSceneAllocSize;
extern u32 sAgeiaContactReportAllocSize;
extern struct sAllocState;
extern u32 sPhysPushItemAllocSize;
extern u32 gPhysicsScene;   // the physics scene (a pointer)
extern sAllocState* sPhysicsAllocatorState;   // the physics allocator's state
extern u32 sPhysicsHeightTileBlockSize;   // size of the block it gives back
extern u32 sPhysWheelAllocSize;
extern u32 sPhysDrawHook;
extern u32 sDllModuleFreelist[2];
extern u32 sTerrainParticleChunkFreelist[2];
extern u8 sParticlePassActive[8];
extern u32 sTerrainParticlePatchFreelist;
extern s32 sFogModeBeforeParticles;   // fog mode before the particle pass
extern s32 sColourScaleBeforeParticles;   // colour scale before the particle pass
extern u32 gParticleCounterA;
extern u32 gParticleCounterB;
extern u32 gParticleCounterC;

// tunables
extern f32 kD6JointLinearLimitValue;
extern f32 kD6JointLinearLimitDamping;
extern f32 kD6JointLinearLimitSpring;
extern f32 kD6JointLinearLimitRestitution;
extern f32 kVehicleRestSlowSpeed;
extern f32 kVehicleRestSlowSpin;
extern f32 kVehicleRestSlowChange;
extern f32 kVehicleRestSlowSpinY;
extern f32 kVehicleRestSlowSpinXZ;
extern f32 kVehicleRestFastSpeed;
extern f32 kVehicleRestSpinningSpin;
extern f32 kVehicleRestFastChange;
extern f32 kVehicleRestSpinningY;
extern f32 kVehicleRestSpinningXZ;
extern f32 kVehicleLaunchRiseLimit;
extern f32 kVehicleLaunchSideLimit;
extern f32 kVehicleLaunchSideKeep;
extern f32 kVehicleAngularDampScale;
extern f32 kVehicleRestSettleDamping[2];
extern f32 gParticleViewRange;
extern f32 gParticleAlphaDistance;
extern u8 gTerrainParticlesEnabled;
extern u8 gTerrainParticlesLit;

// float constants
// a float constant in an 8-byte object (its second word 0)
struct sFloatConstant {
    f32 mValue;
    f32 mUnused;
};
extern const sFloatConstant kPlainBodyMinSideVelocity;
extern const f32 kHeightGridCellSize;
extern const f32 kHeightSampleSpacing;

// physics allocator: size -> block, and back
extern "C" {
void physicsFree(void* block, int);
}

inline void zero(sVector3& v) {
    v.x = v.y = v.z = 0.0f;
}

inline void set3(sVector3& v, f32 x, f32 y, f32 z) {
    v.x = x;
    v.y = y;
    v.z = z;
}

// ---- engine interfaces
class cEngineMotor; class NxJointDesc; class cPhysWheel; class cEngineScene; class cEngineActor; class cEngineJoint; class cEngineShape; class cEngineWorld; class cEngineMaterial; class cWrapChild; class cEngineLinkA; class cEngineLinkB; class cEngineBody; class cEngineHit;
struct sPose;
struct sNewActorDesc; struct sMaterialDesc; class cWorld; struct sWorldDesc; struct sHeightFieldDesc;
class cAgeiaContactReport; class cEngineHeightField;
#include "game/physics/cEngineShape.h"

// the engine library's scene, which an actor or joint returns from getScene and releases the joint into;
// not sPhysicsScene
class cEngineScene {
public:
    virtual void s0();
    virtual void s1();
    virtual void s2();
    virtual void s3();
    virtual void s4();
    virtual void s5();
    virtual void s6();
    virtual void s7();
    virtual void release(void* node);
};

// an engine actor
class cEngineActor {
public:
    virtual void s0();
    virtual void s1();
    virtual void s2();
    virtual void s3();
    virtual void s4();
    virtual void s5();
    virtual void s6();
    virtual void s7();
    virtual void s8();
    virtual void s9();
    virtual void s10();
    virtual void s11();
    virtual void s12();
    virtual void s13();
    virtual void s14();
    virtual void s15();
    virtual void s16();
    virtual void s17();
    virtual void releaseShape(cEngineShape* shape);
    virtual u32 getNbShapes();
    virtual void s20();
    virtual void s21();
    virtual void s22();
    virtual void s23();
    virtual void s24();
    virtual void s25();
    virtual int isDynamic();
    virtual void s27();
    virtual void s28();
    virtual void s29();
    virtual void s30();
    virtual void s31();
    virtual void s32();
    virtual void s33();
    virtual void s34();
    virtual void s35();
    virtual void s36();
    virtual void s37();
    virtual void s38();
    virtual void s39();
    virtual void s40();
    virtual void s41();
    virtual void s42();
    virtual void s43();
    virtual void s44();
    virtual void s45();
    virtual void s46();
    virtual void s47();
    virtual void s48();
    virtual void s49();
    virtual void s50();
    virtual void s51();
    virtual void s52();
    virtual void s53();
    virtual void s54();
    virtual void s55();
    virtual sVector3 getAngularVelocity() const;
    virtual void s57();
    virtual void s58();
    virtual void s59();
    virtual void s60();
    virtual void s61();
    virtual void s62();
    virtual void s63();
    virtual void s64();
    virtual void s65();
    virtual void s66();
    virtual void s67();
    virtual void s68();
    virtual void s69();
    virtual void s70();
    virtual void addTorque(const sVector3* v, int flag);
};

// an engine joint
class cEngineJoint {
public:
    virtual void s0();
    virtual void getActors(cEngineActor** a, cEngineActor** b);
    virtual void setGlobalAnchor(const sVector3* v);
    virtual void setGlobalAxis(const sVector3* v);
    virtual void s4();
    virtual sVector3 getAxis() const;
    virtual void s6();
    virtual void s7();
    virtual void s8();
    virtual void s9();
    virtual void s10();
    virtual void s11();
    virtual void s12();
    virtual void s13();
    virtual void s14();
    virtual void s15();
    virtual void s16();
    virtual void s17();
    virtual void s18();
    virtual cEngineScene* getScene();
    virtual void loadFromDesc(const NxJointDesc* desc);
    virtual void saveToDesc(NxJointDesc* desc);
    virtual void setLimits(const void* block);
    virtual void s23();
    virtual void setMotor(const void* block);
    virtual void setDriveAngularVelocity(const sVector3* v);
    virtual void s26();
    virtual void s27();
    virtual f32 getAngle();
};

// the engine's world object
class cEngineWorld {
public:
    virtual void s0();
    virtual void s1();
    virtual void s2();
    virtual void setGravity(const sVector3* v);
    virtual void s4();
    virtual cEngineLinkA* createActor(const sNewActorDesc* desc);          // makes an actor
    virtual void s6();
    virtual cEngineJoint* createJoint(const NxJointDesc* desc);
    virtual void s8();
    virtual void s9();
    virtual void s10();
    virtual cEngineMaterial* createMaterial(const sMaterialDesc* desc);          // makes a material
    virtual void s12();
    virtual void s13();
    virtual void s14();
    virtual void s15();
    virtual void s16();
    virtual void s17();
    virtual void s18();
    virtual void s19();
    virtual void s20();
    virtual void setActorGroupPairFlags(int a, int b, int c);
    virtual void s22();
    virtual void s23();
    virtual void s24();
    virtual void s25();
    virtual void s26();
    virtual void s27();
    virtual void s28();
    virtual void s29();
    virtual void s30();
    virtual void s31();
    virtual void s32();
    virtual void s33();
    virtual void s34();
    virtual void s35();
    virtual void s36();
    virtual void s37();
    virtual void s38();
    virtual void s39();
    virtual void s40();
    virtual cEngineMaterial* getMaterialFromIndex(int index);          // the material of an index (0: the default)
    virtual void flushStream();
    virtual void s43();
    virtual void s44();
    virtual void s45();
    virtual void s46();
    virtual void s47();
    virtual void s48();
    virtual void s49();
    virtual void s50();
    virtual void s51();
    virtual void setUserContactReport(cAgeiaContactReport* object);
    virtual void s53();
    virtual void s54();
    virtual void s55();
    virtual void s56();
    virtual void s57();
    virtual void s58();
    virtual void s59();
    virtual void s60();
    virtual void s61();
    virtual void s62();
    virtual void s63();
    virtual void s64();
    virtual void s65();
    virtual void s66();
    virtual void s67();
    virtual void s68();
    virtual void s69();
    virtual void simulate(f32 value);
    virtual void s71();
    virtual void fetchResults(int a, int b, int c);
  int userData;                     // the same field as cEngineHit::mKind
};

// an engine material
class cEngineMaterial {
public:
    virtual void s0();
    virtual int getMaterialIndex();
    virtual void loadFromDesc(const sMaterialDesc* desc);
    virtual void s3();
    virtual void s4();
    virtual void setDynamicFriction(f32 value);
    virtual void s6();
    virtual void setStaticFriction(f32 value);
    virtual void s8();
    virtual void setRestitution();
    virtual void s10();
    virtual void setDynamicFrictionV(f32 value);
    virtual void s12();
    virtual void setStaticFrictionV(f32 value);
};

// the actor-like object of the engine
class cEngineLinkA {
public:
    virtual void s0();
    virtual cEngineLinkB* getScene();
    virtual void s2();
    virtual void s3();
    virtual void s4();
    virtual void setGlobalPose(const sActorMat34* pose);
    virtual void s6();
    virtual void s7();
    virtual void s8();
    virtual void s9();
    virtual void s10();
    virtual void s11();
    virtual void s12();
    virtual void s13();
    virtual void s14();
    virtual void s15();
    virtual void s16();
    virtual void s17();
    virtual void s18();
    virtual void s19();
    virtual cEngineShape** getShapes();
    virtual void setGroup(int value);
};

// its owner
class cEngineLinkB {
public:
    virtual void s0();
    virtual void s1();
    virtual void s2();
    virtual void s3();
    virtual void s4();
    virtual void s5();
    virtual void releaseActor(cEngineLinkA* link);
};

// a height field of the engine
class cEngineHeightField {
public:
    virtual void s0();
    virtual void s1();
    virtual void s2();
    virtual void s3();
    virtual void s4();
    virtual int getFormat();
};

// the body object of a slot container
class cEngineBody {
public:
    virtual void s0();
    virtual ~cEngineBody();
    virtual void setLinearVelocity(f32 x, f32 y, f32 z);
    virtual void s3();
    virtual void setLinearVelocityVec4(const sVector4* v);
    virtual void s5();
    virtual void s6();
    virtual void getLinearVelocityVec4(sVector4* out);
    virtual void setAngularVelocity(f32 x, f32 y, f32 z);
    virtual void s9();
    virtual void setAngularVelocityVec4(const sVector4* v);
    virtual void s11();
    virtual void s12();
    virtual void getAngularVelocityVec4(const sVector4* v);
    virtual void setUserData(int value);
    virtual void setPosition(f32 x, f32 y, f32 z);
    virtual void s16();
    virtual void setPositionVec4(const sVector3* position);
    virtual sVector3 getPosition();
    virtual void getPositionVec4(sVector4* out);
    virtual void getPositionVec3(sVector3* out);
    virtual void setOrientationMatrix(const cMatrix4x4* matrix);
    virtual void setOrientationAxisAngle(const sVector4* v);          // gives it the axis and angle (1, 0, 0, pi/2)
    virtual void getPose(sPose* out);
    virtual void setPose(int value);
    virtual void s25();
    virtual f32 getPitch();
    virtual void addForceAtPos(f32 fx, f32 fy, f32 fz, f32 px, f32 py, f32 pz);
    virtual void addForce(f32 x, f32 y, f32 z);
    virtual void setForce();
    virtual void getForce(sVector4* out);
    virtual void addTorque(f32 x, f32 y, f32 z);
    virtual void addLocalTorque(f32 x, f32 y, f32 z);
    virtual void setTorque(f32 x, f32 y, f32 z);
    virtual void getTorque(sVector4* out);
    virtual f32 getYaw();
    virtual void setBoxMass(f32 a, f32 b, f32 c, f32 d);
    virtual void setSphereMass(f32 a, f32 b);
    virtual void setCapsuleMass(int a, f32 b, f32 c, f32 d);
    virtual void addShape(cWrapChild* shape);
    virtual void setEnabled(int on);
    virtual void setCollisionEnabled(int on);
    virtual void setSolverIterationCount(int value);
};

class cEngineBody2;
class cEngineBody2 {
public:
    virtual void s0();
    virtual void s1();
    virtual void s2();
    virtual void s3();
    virtual void s4();
    virtual void s5();
    virtual void s6();
    virtual void s7();
    virtual void s8();
    virtual void s9();
    virtual void s10();
    virtual void s11();
    virtual void s12();
    virtual void s13();
    virtual void s14();
    virtual void s15();
    virtual void s16();
    virtual void s17();
    virtual void s18();
    virtual void s19();
    virtual void s20();
    virtual void s21();
    virtual void s22();
    virtual void s23();
    virtual void s24();
    virtual void s25();
    virtual void s26();
    virtual void s27();
    virtual void s28();
    virtual void s29();
    virtual void s30();
    virtual void s31();
    virtual void s32();
    virtual void s33();
    virtual void s34();
    virtual void s35();
    virtual void s36();
    virtual void s37();
    virtual void s38();
    virtual void s39();
    virtual void s40();
    virtual void s41();
    virtual void setSolverIterationCount(int arg);
};

struct sVehiclePhysDesc;

// the motor objects of a physics handle
class cEngineMotor {
public:
    virtual void s0();
    virtual ~cEngineMotor();
    virtual void createJoint(cEngineBody* a, cEngineBody* b);
    virtual void setAnchor(const sVector3* anchor);
    virtual void s4();
    virtual void setAxis(const sVector3* axis);
    virtual f32 getAngle();
    virtual void setParameter(int mode, f32 value);
    virtual void enableMotor(int on);
};

// the child object of a wrapper
class cWrapChild {
public:
    virtual void s0();
    virtual ~cWrapChild();
    virtual int getShapeDesc();
    virtual void s3();
    virtual void setLinearVelocityVec4(const sVector4* v);          // cAgeiaD6Joint::setChildVelocity passes its argument on
    virtual void setPosition(const sVector4* position);
    virtual void s6();
    virtual void s7();
    virtual void setOrientation(const f32* matrix);
    virtual void getTransform(f32* matrix);          // the pose matrix (cAgeiaShape::getTransform)
    virtual void setTransform(const f32* matrix);
    virtual void s11();
    virtual void setCollisionEnabled(int on);
    virtual void setUserData(const void* record);
    virtual void drawDebug(const u8* colour);
    virtual void s15();
    virtual void s16();
    virtual void setPositionVec4(const sVector4* v);
    virtual void s18();
    virtual void s19();
    virtual void s20();
    virtual void setOrientationMatrix(const cMatrix4x4* matrix);          // cAgeiaD6Joint::setChildMatrix passes its argument on
};

// the object NxGetUtilLib returns (NxJointDesc_SetGlobalAnchor and NxJointDesc_SetGlobalAxis fill a joint description from a point and an axis)
class cEngineTools {
public:
    virtual void s0();
    virtual void s1();
    virtual void s2();
    virtual void s3();
    virtual void s4();
    virtual void s5();
    virtual void s6();
    virtual void s7();
    virtual void s8();
    virtual void s9();
    virtual void s10();
    virtual void s11();
    virtual void s12();
    virtual void s13();
    virtual void s14();
    virtual void s15();
    virtual void s16();
    virtual void s17();
    virtual void s18();
    virtual void s19();
    virtual void s20();
    virtual void s21();
    virtual void s22();
    virtual void s23();
    virtual void s24();
    virtual void s25();
    virtual void s26();
    virtual void s27();
    virtual void s28();
    virtual void s29();
    virtual void s30();
    virtual void s31();
    virtual void s32();
    virtual void s33();
    virtual void s34();
    virtual void s35();
    virtual void s36();
    virtual void s37();
    virtual void s38();
    virtual void s39();
    virtual void s40();
    virtual void s41();
    virtual void s42();
    virtual void s43();
    virtual void s44();
    virtual void s45();
    virtual void s46();
    virtual void s47();
    virtual void NxJointDesc_SetGlobalAnchor(NxJointDesc* desc, const sVector3* point);
    virtual void NxJointDesc_SetGlobalAxis(NxJointDesc* desc, const sVector3* axis);
};

// ---- end engine interfaces

class cAgeiaScene;

#endif
