// cSurfaceVehicle's inline virtuals. Included by
// cAmphibVehicle.cpp only.
#ifndef GAME_CAMPHIBVEHICLEIMPL_CSURFACEVEHICLE_H
#define GAME_CAMPHIBVEHICLEIMPL_CSURFACEVEHICLE_H

extern cMsgClassId gSurfaceVehicleMsgClassId;                // handler list of the vehicle's messages (cSurfaceVehicle)

inline f32 cSurfaceVehicle::getMass() {
    return mMass;
}

// with two local views the multiplayer camera is used
inline sVector4Copy* cSurfaceVehicle::getCamPos() {
    if (gNumLocalViews > 1) {
        return &getSurfaceVehicleBase()->mMultiplayerCamPos;
    }
    return &getSurfaceVehicleBase()->mCamPos;
}

inline cSurfaceVehicleBase* cSurfaceVehicle::getSurfaceVehicleBase() const {
    return mpTypeData;
}

inline sVector4Copy* cSurfaceVehicle::getCamLookPos() {
    if (gNumLocalViews > 1) {
        return &getSurfaceVehicleBase()->mMultiplayerCamLookPos;
    }
    return &getSurfaceVehicleBase()->mCamLookPos;
}

inline sVector4Copy* cSurfaceVehicle::getCamPos2() {
    return &getSurfaceVehicleBase()->mCamPos2;
}

inline sVector4Copy* cSurfaceVehicle::getCamLookPos2() {
    if (gNumLocalViews > 1) {
        return &getSurfaceVehicleBase()->mMultiplayerCamLookPos;
    }
    return &getSurfaceVehicleBase()->mCamLookPos2;
}

inline sVector4Copy* cSurfaceVehicle::getPivotOffset() {
    return &getSurfaceVehicleBase()->mPivotOffset;
}

inline u16 cSurfaceVehicle::getMaxHealth() {
    return getInfo()->mMaxHealth;
}

inline cUnitBase* cSurfaceVehicle::getInfo() {
    return mpTypeData;
}

inline const u32* cSurfaceVehicle::getDamageTypes(int) {
    return getSurfaceVehicleBase()->mDamageType;
}

inline const f32* cSurfaceVehicle::getDamageFactors(int) {
    return getSurfaceVehicleBase()->mDamageFactor;
}

inline f32 cSurfaceVehicle::getDefaultDamageFactor(int) {
    return getSurfaceVehicleBase()->mDefaultDamageFactor;
}

inline cNodeHierarchy* cSurfaceVehicle::getDeadModel() {
    return getSurfaceVehicleBase()->mpDeadModel;
}

inline void* cSurfaceVehicle::getClassId() {
    return &gSurfaceVehicleMsgClassId;
}

inline int cSurfaceVehicle::getUpdateKey() {
    return 4 << 28;
}

inline int cSurfaceVehicle::getDrawKey() {
    return 4 << 28;
}

inline f32 cSurfaceVehicle::getPatrolSpeed() {
    return getSurfacePhysics()->getParams()->patrolSpeed;
}

inline f32 cSurfaceVehicle::getMaxTurnRate() {
    return getSurfacePhysics()->getParams()->maxTurnRate;
}

inline f32 cSurfaceVehicle::getStrafeSpeed() {
    return 0.0f;
}

inline f32 cSurfaceVehicle::getBackwardSpeed() {
    return getSurfacePhysics()->getParams()->attackSpeed;
}

inline f32 cSurfaceVehicle::getForwardSpeed() {
    return getSurfacePhysics()->getParams()->attackSpeed;
}

inline f32 cSurfaceVehicle::getTurnDamping() {
    return getSurfacePhysics()->getParams()->turnDamping;
}

// bit 24 of mFlags5F4
inline void cSurfaceVehicle::setScriptedFlag(int set) {
    if (set) {
        mFlags5F4 |= 0x1000000;
    } else {
        mFlags5F4 &= ~0x1000000;
    }
}

inline int cSurfaceVehicle::getUnitCategory() {
    return 0;
}

inline void cSurfaceVehicle::avoidApproachingUnit(cUnit*) {
}

inline int cSurfaceVehicle::getPickupType() {
    return 3;
}

inline cSeatBase** cSurfaceVehicle::getSeatData() {
    return getSurfaceVehicleBase()->mSeatData;
}

inline f32 cSurfaceVehicle::getSightCone() {
    return getSurfaceVehicleBase()->mSightCone;
}

inline f32 cSurfaceVehicle::getSightRange() {
    return getSurfaceVehicleBase()->mSightRange;
}

inline f32 cSurfaceVehicle::getRetargetTime() {
    return getSurfaceVehicleBase()->mRetargetTime;
}

// the s16 goes through GQR1
inline f32 cSurfaceVehicle::getCollisionDamage() {
    return getSurfaceVehicleBase()->mCollisionDamage;
}

inline u32 cSurfaceVehicle::getTypeFlags() {
    return getSurfaceVehicleBase()->mCollideType;
}

// the controller takes the other unit and the position as words it does not read
inline void cSurfaceVehicle::applyRamForce(cUnit* other, const sVector4* position, f32 strength, sVector4* impulse) {
    getPhysicsController()->applyForce((int)other, (int)position, strength, impulse);
}

inline void cSurfaceVehicle::receiveImpulse(const sVector4* point, f32 strength, const sVector4* impulse) {
    getPhysicsController()->receiveImpulse(point, strength, impulse);
}

inline cNodeHierarchy* cSurfaceVehicle::getModelResource() {
    return getSurfaceVehicleBase()->mpModel;
}

inline f32 cSurfaceVehicle::getFollowDistance() {
    return 5.0f;
}

inline f32 cSurfaceVehicle::getPitch() {
    return mRotationAngles.x;
}

inline f32 cSurfaceVehicle::getHeading() {
    return mAimAngles.y;
}

inline cSurfaceVehiclePhysicsBase* cSurfaceVehicle::getCurrentPhysicsBase() {
    return getSurfaceVehicleBase()->getPhysicsBase(1);
}

// the unit as its cVelocityInterface base
inline void* cSurfaceVehicle::getVelocityInterface() {
    return static_cast<cVelocityInterface*>(this);
}

// as the cMassInterface base
inline cMassInterface* cSurfaceVehicle::asMassInterface() {
    return this;
}

// as the cUnitPartB4 base
inline cUnitPartB4* cSurfaceVehicle::getCameraData() {
    return this;
}

inline int cSurfaceVehicle::getUnitSortKey() {
    return 2 << 28;
}

#endif
