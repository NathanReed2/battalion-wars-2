// The camera's per-type updates and cDamageZone.
#include "game/cCamera.h"
#include "game/cUnit.h"
#include "game/cSurfaceVehicle.h"
#include "game/cAirVehicle.h"
#include "game/cBuildingImp.h"
#include "game/cCharacter.h"
#include "game/cCharacterBase.h"
#include "game/cBuildingImpBase.h"
#include "game/cObjectId.h"
#include "game/cCameraBase.h"
#include "game/cWaypoint.h"
#include "game/cControllerState.h"
#include "game/gcncHardwarePad.h"
#include "game/net/cPlayerInput.h"      // gPlayerViews
#include "game/net/sProbe.h"
#include "game/frame_time.h"       // gFrameTime
#include "game/sAirVehicleBase.h"
#include "game/cAirVehicleController.h"
#include "game/cSurfaceVehicleBase.h"
#include "game/cUnitPartB4.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cMatrix4x4.h"
#include "game/cPhysicsObject.h"
#include "game/cObjectIdRef.h"
#include "game/sCameraSubject.h"
#include "game/physics_calls.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/cDamageZone.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/cMapZone.h"
#include "game/cZonePoolEntry.h"
#include "game/cGrowPoolLists.h"
#include "game/ReflectObject.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cFlagsDescriptor.h"
#include "game/cFlagValue.h"
#include "game/scalar_ops.h"
#include "game/cameraUpdate.h"
#include "game/cDestroyableObject.h"
#include "game/cWorldObject.h"
#include "game/fxMath.h"
#include "game/cWeapon.h"
#include "game/cCutsceneSkip.h"

extern f32 gFrameRate;                    // the frame rate
extern u32 gNumLocalViews;                    // number of local views (at most 2)

extern "C" {
void objectGetId(cObjectId* out, const cUnit* owner);
f32 objectQueryGroundHeight(cWorldObject* object);
}

// clampDifference with each limit written into x in place
static inline f32 clampByOdIf(f32 x, f32 lo, f32 hi) {
    f32 d = hi - x;
    if (d < 0.0f) {
        x = hi;
    }
    d = x - lo;
    if (d < 0.0f) {
        x = lo;
    }
    return x;
}

// rotation of x and z about the y axis
static inline void rotateAboutY(sVector4* v, f32 angle) {
    f32 s = sin(angle);
    f32 c = cos(angle);
    f32 x = v->x;
    f32 z = v->z;
    v->z = c * z - s * x;
    v->x = s * z + c * x;
}

// rotation of y and z about the x axis
static inline void rotateAboutX(sVector4* v, f32 angle) {
    f32 s = sin(angle);
    f32 c = cos(angle);
    f32 y = v->y;
    f32 z = v->z;
    v->y = c * y - s * z;
    v->z = s * y + c * z;
}

// eCAMTYPE_CHASETARGET; follows the target by its unit kind, then keeps the speed and the placement
extern "C" void cameraUpdateChaseTarget(cCamera* camera) {
    cUnit* target = (cUnit*)camera->mTarget;
    sVector4 old = camera->mPosition;
    if (target == 0) {
        camera->mCamType = 0;
        return;
    }
    cameraUpdateFollowFractions(camera);
    if (target->isKindOf(&cUnit::sClass)) {
        switch (target->getUnitCategory()) {
        case 0:
            cameraChaseSurfaceVehicle(camera, target);
            break;
        case 3:
            cameraChaseBuilding(camera, target);
            break;
        case 1:
            if (camera->mbAltChase) {
                cameraChaseCharacterAlt(camera, target);
            } else {
                cameraChaseCharacter(camera, target);
            }
            break;
        case 2:
            cameraChaseAirVehicle(camera, target);
            break;
        case 4:
            if (camera->mbAltChase) {
                cameraChaseOtherUnitAlt(camera, target);
            } else {
                cameraChaseOtherUnit(camera, target);
            }
            break;
        }
    }
    cameraUpdateStep(camera);
    f32 frameRate = gFrameRate;
    sVector4 speed = psScale4(psSub3Pairs(camera->mPosition, old), frameRate);
    psCopyVec4(&camera->mVelocity, &speed);
    copyMatrix(camera->mPlacement, &camera->mRight);
}

// the camera behind a surface vehicle
extern "C" void cameraChaseSurfaceVehicle(cCamera* camera, cUnit* unit) {
    if (unit == 0) {
        return;
    }
    if (!unit->isKindOf(&cSurfaceVehicle::sClass)) {
        return;
    }
    cSurfaceVehicle* vehicle = static_cast<cSurfaceVehicle*>(unit);
    // the type data's camera block (from mCamPos), null-tested
    const cSurfaceVehicleBase* base = vehicle->getSurfaceVehicleBase();
    const sCameraSubject* subject = reinterpret_cast<const sCameraSubject*>(base);
    if (base) {
        subject = reinterpret_cast<const sCameraSubject*>(&base->mCamPos);
    }
    cameraTakeSubjectSpeedAndLag(camera, subject);
    sPose frame;
    if (vehicle->getPhysicsController()->mFlag1C) {
        physGetBodyAPoseOrIdentity(vehicle->getPhysicsController()->mpHandle, &frame);
    } else {
        psCopyMtx44(&frame, &vehicle->mRight);
    }
    cMatrix4x4 placement = gIdentityMatrix;
    double pitch;
    if (!(camera->mFlags & 8)) {
        psMatrixRotateYKeep(&placement, vehicle->mAimAngles.y);
        pitch = vehicle->mAimAngles.x;
    } else {
        psMatrixRotateYKeep(&placement, camera->mFreeLookOffset.y);
        pitch = camera->mFreeLookOffset.x;
    }
    f32 tilt = clampInPlace(pitch, -1.4835298f, 1.4835298f);
    cameraApplyTilt(camera, reinterpret_cast<sMatrix*>(&placement), &tilt);
    psCopyVec4(placement.m[3], &frame.mRow[3]);
    sVector4 pivot;
    sVector4Copy* offset = vehicle->getPivotOffset();
    psXformDirRowPairs(&pivot, offset, placement);
    psAddVec3To(placement.m[3], &pivot);
    sMatrix* matrix = reinterpret_cast<sMatrix*>(&placement);
    sVector4 first, second, third;
    sVector4 wanted = cameraBlendByWeight(camera, (const sVector4*)vehicle->getCamPos2(), (const sVector4*)vehicle->getCamPos());
    cameraLerpPoints(camera, subject, &wanted, &first, &second, &third);
    sVector4 focus = *reinterpret_cast<const sVector4*>(&vehicle->getSurfaceVehicleBase()->mCamCloseUpPos);
    focus.x = 0.0f;
    cUnitPartB4* part = vehicle->getCameraData();
    sVector4 target = cameraBlendByWeight(camera, (const sVector4*)vehicle->getCameraData()->getCamLookPos2(), (const sVector4*)part->getCamLookPos());
    cObjectIdRef id;
    id.mValue = vehicle->mId;
    cameraSetPlacementFromFrame(camera, matrix, matrix, &first, &target, &second,
                &third, &focus, &id, tilt);
}

// The yaw goes through the one angle local, which then holds the pitch.
// the camera behind an air vehicle
extern "C" void cameraChaseAirVehicle(cCamera* camera, cUnit* unit) {
    if (unit == 0) {
        return;
    }
    if (!unit->isKindOf(&cAirVehicle::sClass)) {
        return;
    }
    cAirVehicle* vehicle = static_cast<cAirVehicle*>(unit);
    const sAirVehicleBase* base = vehicle->mBase;
    const sCameraSubject* subject = reinterpret_cast<const sCameraSubject*>(base);
    if (base) {
        subject = reinterpret_cast<const sCameraSubject*>(&base->mCamPos);
    }
    camera->mTrail.mLagFraction = subject->mLagFactor;
    camera->mMaximumCameraSpeed = subject->mMaximumCameraSpeed;
    cMatrix4x4 placement = gIdentityMatrix;
    f32 angle;      // the yaw, then the pitch
    if (!(camera->mFlags & 8)) {
        angle = vehicle->mpFlightPhysics->mHeading;
        psMatrixRotateYKeep(&placement, angle);
        angle = subject->mVerticalMovementPitchFactor * vehicle->mpFlightPhysics->mPitch;
    } else {
        psMatrixRotateYKeep(&placement, camera->mFreeLookOffset.y);
        angle = camera->mFreeLookOffset.x;
    }
    psMatrixRotateXKeep(&placement, angle);
    psCopyVec4(placement.m[3], &vehicle->mPosition);
    psSubVec3(placement.m[3], placement.m[3], &vehicle->mpFlightPhysics->mRollOffset);
    sVector4 pivot;
    sVector4Copy* offset = vehicle->getPivotOffset();
    psXformDirRowPairs(&pivot, offset, placement);
    psAddVec3To(placement.m[3], &pivot);
    sMatrix* matrix = reinterpret_cast<sMatrix*>(&placement);
    sVector4 first, second, third;
    sVector4 wanted = cameraBlendByWeight(camera, (const sVector4*)vehicle->getCamPos2(), (const sVector4*)vehicle->getCamPos());
    cameraLerpPoints(camera, subject, &wanted, &first, &second, &third);
    cUnitPartB4* part = vehicle->getCameraData();
    sVector4 target = cameraBlendByWeight(camera, (const sVector4*)vehicle->getCameraData()->getCamLookPos2(), (const sVector4*)part->getCamLookPos());
    sVector4 focus = *reinterpret_cast<const sVector4*>(&vehicle->mBase->mCamCloseUpPos);
    focus.x = 0.0f;
    cObjectIdRef id;
    id.mValue = vehicle->mId;
    cameraSetPlacementFromFrame(camera, matrix, matrix, &first, &target, &second, &third, &focus, &id, 0.0f);
}

// the camera at a building
extern "C" void cameraChaseBuilding(cCamera* camera, cUnit* unit) {
    if (unit == 0) {
        return;
    }
    if (!unit->isKindOf(unitCarrierGetClassDescriptor())) {
        return;
    }
    cBuildingImp* building = static_cast<cBuildingImp*>(unit);
    const cBuildingImpBase* base = building->getBase();
    const sCameraSubject* subject = reinterpret_cast<const sCameraSubject*>(base);
    if (base) {
        subject = reinterpret_cast<const sCameraSubject*>(&base->mCamPos);
    }
    cameraTakeSubjectSpeedAndLag(camera, subject);
    sMatrix frame;
    __ct__10cMatrix4x4Fv(&frame);
    matrixCopy(&frame, objectGetMatrix(building));
    sMatrix placement;
    matrixCopyByFloats(reinterpret_cast<cMatrix4x4*>(&placement), &gIdentityMatrix);
    f32 pitch;
    if (!(cameraGetFlags(camera) & 8)) {
        f32 yaw = unitGetAimAngles(building)->y;
        matrixRotateY(&placement, yaw);
        pitch = unitGetAimAngles(building)->x;
    } else {
        matrixRotateY(&placement, camera->mFreeLookOffset.y);
        pitch = camera->mFreeLookOffset.x;
    }
    if (cameraIsSlideAboveThreshold(camera)) {
        if (pitch > 0.0f) {
            pitch *= 0.25f;
            pitch *= cameraGetFirstFollowFraction(camera);
            matrixRotateX(&placement, 1.0f - cameraGetFirstFollowFraction(camera));
        } else {
            pitch = 0.25f * pitch - 0.75f * pitch * pitch;
            matrixRotateX(&placement, 1.0f - cameraGetFirstFollowFraction(camera));
        }
    } else {
        cameraApplyTilt(camera, &placement, &pitch);
    }
    vec4Copy(&placement.mRow[3], &frame.mRow[3]);
    sVector4 pivot;
    __ct__8sVector4Fv(&pivot);
    matrixTransformDirection((const sVector4*)building->getPivotOffset(), &placement, &pivot);
    vec3AddInPlace(&placement.mRow[3], &pivot);
    sVector4 first;
    __ct__8sVector4Fv(&first);
    sVector4 second;
    __ct__8sVector4Fv(&second);
    sVector4 third;
    __ct__8sVector4Fv(&third);
    sVector4 wanted = cameraBlendByWeight(camera, (const sVector4*)building->getCamPos2(), (const sVector4*)building->getCamPos());
    if (cameraIsSlideAboveThreshold(camera)) {
        vec4Copy(&first, &wanted);
        vec4Copy(&second, &first);
        vec4Copy(&third, &first);
        vectorRotateX(&second, -(cameraGetSecondFollowFraction(camera) - cameraGetFirstFollowFraction(camera)));
        vectorRotateX(&third, -(cameraGetThirdFollowFraction(camera) - cameraGetFirstFollowFraction(camera)));
    } else {
        cameraLerpPoints(camera, subject, &wanted, &first, &second, &third);
    }
    cUnitPartB4* part = building->getCameraData();
    sVector4 target = cameraBlendByWeight(camera, (const sVector4*)building->getCameraData()->getCamLookPos2(), (const sVector4*)part->getCamLookPos());
    sVector4 focus;
    vec4CopyByFloats(&focus, reinterpret_cast<const sVector4*>(&building->getBase()->mCamCloseUpPos));
    focus.x = 0.0f;
    cObjectId id;
    objectGetId(&id, building);
    cameraSetPlacementFromFrame(camera, &placement, &placement, &first, &target, &second, &third, &focus, reinterpret_cast<const cObjectIdRef*>(&id),
                pitch);
}

// the camera behind a character
extern "C" void cameraChaseCharacter(cCamera* camera, cUnit* unit) {
    if (unit == 0) {
        return;
    }
    if (!unit->isKindOf(&cCharacter::sClass)) {
        return;
    }
    cCharacter* character = static_cast<cCharacter*>(unit);
    // the character's type data: a cCharacterBase
    const cCharacterBase* base = reinterpret_cast<const cCharacterBase*>(character->getTypeData());
    const sCameraSubject* subject = reinterpret_cast<const sCameraSubject*>(base);
    if (base) {
        subject = reinterpret_cast<const sCameraSubject*>(&base->mCamPos);
    }
    cameraTakeSubjectSpeedAndLag(camera, subject);
    cMatrix4x4 frame = *reinterpret_cast<const cMatrix4x4*>(&character->mRight);
    cMatrix4x4 placement;
    double pitch;
    if (!(camera->mFlags & 8)) {
        psCopyMtx44(&placement, &character->mRight);
        psMatrixRotateYKeep(&placement, character->mAimAngles.y);
        pitch = character->mAimAngles.x;
    } else {
        psCopyMtx44(&placement, &gIdentityMatrix);
        psMatrixRotateYKeep(&placement, camera->mFreeLookOffset.y);
        pitch = camera->mFreeLookOffset.x;
    }
    f32 tilt = clampByOdIf(pitch, -1.3962634f, 1.3962634f);
    f32 lean = cos(tilt);
    cameraApplyTilt(camera, reinterpret_cast<sMatrix*>(&placement), &tilt);
    psCopyVec4(placement.m[3], frame.m[3]);
    sVector4 pivot;
    sVector4Copy* offset = character->getPivotOffset();
    psXformDirRowPairs(&pivot, offset, placement);
    psAddVec3To(placement.m[3], &pivot);
    sMatrix* matrix = reinterpret_cast<sMatrix*>(&placement);
    sVector4 first, second, third;
    sVector4 wanted = cameraBlendByWeight(camera, (const sVector4*)character->getCamPos2(), (const sVector4*)character->getCamPos());
    cameraLerpPoints(camera, subject, &wanted, &first, &second, &third);
    sVector4 focus = *reinterpret_cast<const sVector4*>(&base->mCamCloseUpPos);
    focus.x = 0.0f;
    sVector4 target = cameraBlendByWeight(camera, (const sVector4*)character->getCamLookPos2(), (const sVector4*)character->getCamLookPos());
    target.z *= lean;
    cObjectIdRef id;
    id.mValue = character->mId;
    cameraSetPlacementFromFrame(camera, matrix, matrix, &first, &target, &second, &third, &focus, &id, tilt);
}

// unit kind 1 with mbAltChase set: nothing
extern "C" void cameraChaseCharacterAlt(cCamera* camera, cUnit* unit) {}

// unit kind 4: nothing
extern "C" void cameraChaseOtherUnit(cCamera* camera, cUnit* unit) {}

// unit kind 4 with mbAltChase set: nothing
extern "C" void cameraChaseOtherUnitAlt(cCamera* camera, cUnit* unit) {}

extern "C" void matrixCopy(sMatrix* dst, const sMatrix* src) {
    copyMatrix(dst, src);
}

extern "C" u16 cameraGetFlags(cCamera* camera) {
    return camera->mFlags;
}

extern "C" f32 cameraGetFirstFollowFraction(cCamera* camera) {
    return camera->mFollowFractionMid;
}

extern "C" f32 cameraGetSecondFollowFraction(cCamera* camera) {
    return camera->mFollowFractionLow;
}

extern "C" f32 cameraGetThirdFollowFraction(cCamera* camera) {
    return camera->mFollowFractionHigh;
}

extern "C" sVector4* unitGetAimAngles(cUnit* unit) {
    return &unit->mAimAngles;
}

extern "C" const cClassDescriptor* unitCarrierGetClassDescriptor() {
    return &cUnitCarrier::sClass;
}

sVector4Copy* cBuildingImp::getPivotOffset() {
    return &getBase()->mPivotOffset;
}

sVector4Copy* cBuildingImp::getCamPos2() {
    return &getBase()->mCamPos2;
}

// the multiplayer position while more than one view runs
sVector4Copy* cBuildingImp::getCamPos() {
    if (gNumLocalViews > 1) {
        return &getBase()->mMultiplayerCamPos;
    }
    return &getBase()->mCamPos;
}

cUnitPartB4* cBuildingImp::getCameraData() {
    return this;
}

static inline f32 frameStep() { return gFrameTime; }

// eCAMTYPE_CIRCLECAM; the camera goes round the target once in mBase->mTargetTime, looking at it
extern "C" void cameraUpdateCircle(cCamera* camera) {
    cUnit* target = static_cast<cUnit*>(camera->mTarget);
    if (target == 0) {
        return;
    }
    const sVector4* lift = reinterpret_cast<const sVector4*>(target->getCameraData()->getCamFocusOffset());
    sVector4 centre = psAdd3(*reinterpret_cast<const sVector4*>(target->getBody()->mTransform[3]), *lift);
    sVector4 offset = *reinterpret_cast<const sVector4*>(target->getCameraData()->getCamPos());
    sVector4 look = cameraBlendByWeight(camera, (const sVector4*)target->getCameraData()->getCamLookPos2(), (const sVector4*)target->getCameraData()->getCamLookPos());
    f32 dt = frameStep();
    f32 elapsed = camera->mElapsedTime;
    camera->mElapsedTime = elapsed + dt;
    if (camera->mElapsedTime >= camera->mBase->mTargetTime) {
        camera->mElapsedTime -= camera->mBase->mTargetTime;
    }
    f32 angle = 6.2831855f * (camera->mElapsedTime / camera->mBase->mTargetTime);
    rotateAboutY(&offset, angle);
    rotateAboutY(&look, angle);
    psAddVec3(&offset, &offset, &centre);
    psAddVec3ToZPair(&look, &centre);
    sVector4 step = psSub3(offset, camera->mPosition);
    camera->mPosition.x += step.x * camera->mCurrentLagFactor.x;
    camera->mPosition.y += step.y * camera->mCurrentLagFactor.y;
    camera->mPosition.z += step.z * camera->mCurrentLagFactor.z;
    cCameraBase* base = camera->mBase;
    f32 lowest = objectProbeGroundHeight(camera);
    lowest += base->mMinHeightAboveGround;
    f32 height = camera->mPosition.y;
    camera->mPosition.y = height >= lowest ? height : lowest;
    camera->aimAt(&look);
    copyMatrix(camera->mPlacement, &camera->mRight);
}

// camera type 8: nothing
extern "C" void cameraUpdateType8(cCamera* camera) {}

// camera type 7; the placement is the identity turned by mRelativeYaw (y), mRelativePitch and mRelativePitchOffset (x), placed at mRelativeOffset, all
// turned by the target's getHeading about y and moved to the target
extern "C" void cameraUpdateTargetRelative(cCamera* camera) {
    cUnit* target = static_cast<cUnit*>(camera->mTarget);
    cMatrix4x4 placement = gIdentityMatrix;
    rotateAboutY(reinterpret_cast<sVector4*>(placement.m[0]), camera->mRelativeYaw);
    rotateAboutY(reinterpret_cast<sVector4*>(placement.m[1]), camera->mRelativeYaw);
    rotateAboutY(reinterpret_cast<sVector4*>(placement.m[2]), camera->mRelativeYaw);
    rotateAboutX(reinterpret_cast<sVector4*>(placement.m[0]), camera->mRelativePitch);
    rotateAboutX(reinterpret_cast<sVector4*>(placement.m[1]), camera->mRelativePitch);
    rotateAboutX(reinterpret_cast<sVector4*>(placement.m[2]), camera->mRelativePitch);
    rotateAboutX(reinterpret_cast<sVector4*>(placement.m[0]), camera->mRelativePitchOffset);
    rotateAboutX(reinterpret_cast<sVector4*>(placement.m[1]), camera->mRelativePitchOffset);
    rotateAboutX(reinterpret_cast<sVector4*>(placement.m[2]), camera->mRelativePitchOffset);
    psCopyVec4(reinterpret_cast<sVector4*>(placement.m[3]), &camera->mRelativeOffset);
    f32 angle = target->getHeading();
    rotateAboutY(reinterpret_cast<sVector4*>(placement.m[0]), angle);
    rotateAboutY(reinterpret_cast<sVector4*>(placement.m[1]), angle);
    rotateAboutY(reinterpret_cast<sVector4*>(placement.m[2]), angle);
    rotateAboutY(reinterpret_cast<sVector4*>(placement.m[3]), angle);
    psAddVec3To(reinterpret_cast<sVector4*>(placement.m[3]), target->getBody()->mTransform[3]);
    sVector4 speed = psSub3Pairs(*reinterpret_cast<sVector4*>(placement.m[3]), camera->mPosition);
    psScaleVec4InPlace(&speed, gFrameRate);
    psCopyVec4(&camera->mVelocity, &speed);
    camera->setPlacement(reinterpret_cast<sMatrix*>(&placement));
    psCopyVec4(&camera->mPlacement[0], reinterpret_cast<sVector4*>(placement.m[0]));
    psCopyVec4(&camera->mPlacement[1], reinterpret_cast<sVector4*>(placement.m[1]));
    psCopyVec4(&camera->mPlacement[2], reinterpret_cast<sVector4*>(placement.m[2]));
    psCopyVec4(&camera->mPlacement[3], reinterpret_cast<sVector4*>(placement.m[3]));
}

// eCAMTYPE_ISOMETRIC; the camera follows the target at the base's first offset (mLimitsA[0]) and looks at the second
// (mLimitsB[0]); flag 0x200 of mCamFlags keeps the view direction, 0x10 keeps the look point's height
extern "C" void cameraUpdateIsometric(cCamera* camera) {
    cWorldObject* target = camera->mTarget;
    if (target == 0) {
        return;
    }
    if (target) {
        cMatrix4x4 placement = gIdentityMatrix;
        psCopyVec4(placement.m[3], target->getBody()->mTransform[3]);
        cCameraBase* base = camera->mBase;
        sVector4 eye;
        sVector4 look;
        if (base->mCamFlags & 1) {
            psCopyVec4(&eye, &base->mLimitsA[0]);
            psCopyVec4(&look, &base->mLimitsB[0]);
            if (!(base->mCamFlags & 0x10)) {
                look.y = 0.0f;
            }
        } else {
            psCopyVec4(&eye, &base->mLimitsA[0]);
            psCopyVec4(&look, &base->mLimitsB[0]);
            if (!(base->mCamFlags & 0x10)) {
                look.y = 0.0f;
            }
        }
        psAddVec3To(&eye, target->getBody()->mTransform[3]);
        psAddVec3To(&look, target->getBody()->mTransform[3]);
        sVector4 step = psSub3(eye, camera->mPosition);
        placement.m[3][0] = camera->mPosition.x + step.x * camera->mCurrentLagFactor.x;
        placement.m[3][1] = camera->mPosition.y + step.y * camera->mCurrentLagFactor.y;
        placement.m[3][2] = camera->mPosition.z + step.z * camera->mCurrentLagFactor.z;
        placement.m[3][3] = 1.0f;
        base = camera->mBase;
        f32 lowest = objectProbeGroundHeight(camera);
        lowest += base->mMinHeightAboveGround;
        if (placement.m[3][1] < lowest) {
            placement.m[3][1] = lowest;
        }
        camera->setPlacement(reinterpret_cast<sMatrix*>(&placement));
        if (!(camera->mBase->mCamFlags & 0x200)) {
            camera->aimAt(&look);
        }
    } else {
        camera->mCamType = 0;
    }
    copyMatrix(camera->mPlacement, &camera->mRight);
}

// eCAMTYPE_LOOKAT; while flag 1 is set the camera turns towards the target (a waypoint's: where the second follower
// is); flag 2: the camera was put on the ground once (lifted to mMinHeightAboveGround when it starts below 0)
extern "C" void cameraUpdateLookAt(cCamera* camera) {
    u16 flags = camera->mFlags;
    cUnit* target;
    if ((flags & 1) && (target = static_cast<cUnit*>(camera->mTarget)) != 0) {
        if (!(flags & 2)) {
            if (camera->mPosition.y < 0.0f) {
                f32 ground = objectProbeGroundHeight(camera);
                if (ground > 0.0f) {
                    f32 height = ground + camera->mBase->mMinHeightAboveGround;
                    camera->mFlags |= 2;
                    camera->mPosition.y = height;
                } else {
                    camera->mFlags &= ~2;
                }
            } else {
                camera->mFlags = flags | 2;
            }
        }
        sVector4 direction;
        if (!target->isKindOf(&cWaypoint::sClass)) {
            psCopyVec4(&direction, target->getBody()->mTransform[3]);
            if (target->getCameraData()) {
                psAddVec3To(&direction, target->getCameraData()->getCamFocusOffset());
                sVector4 offset = gOrigin;
                psXformDirRowPairs(&offset, target->getCameraData()->getPivotOffset(), *reinterpret_cast<const cMatrix4x4*>(&camera->mRight));
                psAddVec3(&direction, &direction, &offset);
            }
            psSubVec3From(&direction, &camera->mPosition);
        } else {
            psCopyVec4(&direction, &camera->mFollowerB.mPosition);
            if (target->getCameraData()) {
                psAddVec3To(&direction, target->getCameraData()->getCamFocusOffset());
            }
            psSubVec3From(&direction, &camera->mPosition);
        }
        camera->aimAlong(&direction);
    }
    copyMatrix(camera->mPlacement, &camera->mRight);
}

// the free camera's input: turn and move rates, -1..1 each
struct sFreeCameraInput {
  f32 mYaw;
  f32 mPitch;
  f32 mUp;
  f32 mSide;
  f32 mForward;
  f32 mRoll;                        // filled from the controls, unused
};

// the free camera's input from the first pad's analogue values (0..100, 50 at rest): the sticks cubed
extern "C" void freeCameraInputFromPad(sFreeCameraInput* input) {
    f32 v = (gControllerState.mpController[0]->GetButtonValue(2) - 50.0f) / 50.0f;
    input->mYaw = clampByOdIf(v * (v * v), -1.0f, 1.0f);
    v = (50.0f - gControllerState.mpController[0]->GetButtonValue(3)) / 50.0f;
    input->mPitch = clampByOdIf(v * (v * v), -1.0f, 1.0f);
    v = (50.0f - gControllerState.mpController[0]->GetButtonValue(1)) / 50.0f;
    input->mForward = clampByOdIf(v * (v * v), -1.0f, 1.0f);
    v = (gControllerState.mpController[0]->GetButtonValue(0) - 50.0f) / 50.0f;
    input->mSide = clampByOdIf(v * (v * v), -1.0f, 1.0f);
    input->mUp = (gControllerState.mpController[0]->GetButtonValue(5) - 50.0f) / 50.0f;
    input->mUp = clampByOd(input->mUp - (gControllerState.mpController[0]->GetButtonValue(4) - 50.0f) / 50.0f, -0.5f, 0.5f);
}

// a control pair's difference clamped to -1..1
static inline f32 clampedDifference(f32 high, f32 low) {
    return clampByOd(high - low, -1.0f, 1.0f);
}

static inline f32 controlAxis(const cPlayerInput* view, int negative, int positive) {
    return clampedDifference(view->mFreeCameraControls[positive].mOutput, view->mFreeCameraControls[negative].mOutput);
}

// the free camera's input from the first player's controls 120-131 (each axis the difference of a pair)
extern "C" void freeCameraInputFromControls(sFreeCameraInput* input) {
    cPlayerInput* view = gPlayerViews[0];
    input->mYaw = controlAxis(view, 4, 5);
    input->mPitch = controlAxis(view, 2, 3);
    input->mForward = controlAxis(view, 1, 0);
    input->mSide = controlAxis(view, 8, 9);
    input->mUp = controlAxis(view, 7, 6);
    input->mRoll = controlAxis(view, 11, 10);
}

// camera type 6, the free camera: flies by the input (the pad's when usePad, else the first player's controls)
extern "C" void cameraUpdateFree(cCamera* camera, int usePad) {
    static f32 sTurnStep = 1.7453293f * gameGetFrameTime();
    static f32 sMoveStep = 100.0f * gameGetFrameTime();
    sFreeCameraInput input;
    if (usePad == 0) {
        freeCameraInputFromControls(&input);
    } else {
        freeCameraInputFromPad(&input);
    }
    sMatrix placement;
    matrixCopyByFloats(reinterpret_cast<cMatrix4x4*>(&placement), reinterpret_cast<const cMatrix4x4*>(objectGetMatrix(camera)));
    sVector4 forward;
    __ct__8sVector4Fv(&forward);
    sVector4 position;
    vec4CopyByFloats(&position, &placement.mRow[3]);
    vec4Copy(&forward, &placement.mRow[2]);
    forward.y = 0.0f;
    vec3Normalize(&forward);
    f32 angle[2];   // pitch, yaw
    angle[1] = mathAcosFloat(mathClamp(forward.z, -1.0f, 1.0f));
    if (forward.x < 0.0f) {
        angle[1] = -angle[1];
    }
    angle[0] = mathAcosFloat(mathClamp(placement.mRow[1].y, -1.0f, 1.0f));
    if (placement.mRow[2].y > 0.0f) {
        angle[0] = -angle[0];
    }
    angle[1] = sTurnStep * input.mYaw + angle[1];
    angle[0] = sTurnStep * input.mPitch + angle[0];
    matrixCopy(&placement, reinterpret_cast<const sMatrix*>(&gIdentityMatrix));
    matrixRotateY(&placement, angle[1]);
    matrixRotateX(&placement, angle[0]);
    vec4Copy(&placement.mRow[3], &position);
    vec3AddInPlace(&placement.mRow[3], &vec4ScaleInto(vec4ScaleInto(placement.mRow[2], sMoveStep), input.mForward));
    vec3AddInPlace(&placement.mRow[3], &vec4ScaleInto(vec4ScaleInto(placement.mRow[0], sMoveStep), input.mSide));
    vec3AddInPlace(&placement.mRow[3], &vec4ScaleInto(vec4ScaleInto(placement.mRow[1], sMoveStep), input.mUp));
    f32 lowest = cameraGetBase(camera)->mMinHeightAboveGround;
    f32 ground = objectProbeGroundHeight(camera);
    ground += lowest;
    placement.mRow[3].y = mathMax(placement.mRow[3].y, ground);
    f32 rate = driverGetFrameRate();
    cameraSetSpeed(camera, &vec4ScaleInto(vec3Sub(placement.mRow[3], position), rate));
    cameraSetViewPlacement(camera, &placement);
    camera->setPlacement(&placement);
}

extern "C" f32 driverGetFrameRate() {
    return gFrameRate;
}

extern "C" f32 mathAcosFloat(f32 x) {
    return acos(x);
}

// the camera's speed
extern "C" void cameraSetSpeed(cCamera* camera, const sVector4* speed) {
    psCopyVec4(&camera->mVelocity, speed);
}

// the placement the view gets
extern "C" void cameraSetViewPlacement(cCamera* camera, const sMatrix* placement) {
    psCopyMtx44(camera->mPlacement, placement);
}

// eCAMTYPE_WAYPOINTCAM; while flag 1 is set the camera rides its first follower along the waypoints (to type 2,
// look-at, or 0 at the chain's end) and looks at the target (a waypoint's: where the second follower is) or ahead
extern "C" void cameraUpdateWaypoint(cCamera* camera) {
    f32 height;
    if (camera->mFlags & 1) {
        switch (camera->mFollowerA.update()) {
        case 0:
            if (camera->mTarget) {
                camera->mCamType = 2;
            } else {
                camera->mCamType = 0;
            }
            break;
        case 1:
        case 2:
            break;
        }
        sVector4 aim = psSub3Pairs(camera->mFollowerA.mPosition, camera->mPosition);
        if (0.0f == camera->mFollowerA.mPosition.y) {
            aim.y = 0.0f;
        }
        camera->mPosition.x += aim.x * camera->mCurrentLagFactor.x;
        camera->mPosition.y += aim.y * camera->mCurrentLagFactor.y;
        camera->mPosition.z += aim.z * camera->mCurrentLagFactor.z;
        f32 probed = objectProbeGroundHeight(camera);
        f32 queried = objectQueryGroundHeight(camera);
        f32 ground = probed >= queried ? probed : queried;
        if (0.0f != camera->mBase->mMinHeightAboveGround) {
            f32 lift = camera->mBase->mMinHeightAboveGround;
            f32 d;
            f32 lowest = ground + lift;
            height = camera->mPosition.y;
            d = height - lowest;
            if (d < 0.0f) {
                height = lowest;
            }
            camera->mPosition.y = height;
        }
        cUnit* target = static_cast<cUnit*>(camera->mTarget);
        if (target) {
            if (!target->isKindOf(&cWaypoint::sClass)) {
                if (target->getCameraData()) {
                    sVector4Copy* offset = target->getCameraData()->getCamFocusOffset();
                    assignVec4(&aim, psSub3(psAdd3(*reinterpret_cast<const sVector4*>(target->getBody()->mTransform[3]),
                                                   *reinterpret_cast<const sVector4*>(offset)),
                                                  camera->mPosition));
                } else {
                    assignVec4(&aim, psSub3Pairs(*reinterpret_cast<const sVector4*>(target->getBody()->mTransform[3]), camera->mPosition));
                }
            } else {
                camera->mFollowerB.update();
                psCopyVec4(&aim, &camera->mFollowerB.mPosition);
                if (target->getCameraData()) {
                    psAddVec3To(&aim, target->getCameraData()->getCamFocusOffset());
                }
                psSubVec3From(&aim, &camera->mPosition);
            }
        } else {
            psCopyVec4(&aim, &camera->mForward);
        }
        matrixBuildFrameKeepingUp(reinterpret_cast<sMatrix*>(&camera->mRight), &aim);
        camera->mRight.w = 0.0f;
        camera->mUp.w = 0.0f;
        camera->mForward.w = 0.0f;
        camera->mPosition.w = 1.0f;
    }
    copyMatrix(camera->mPlacement, &camera->mRight);
}

REFLECT_REGISTER_PROPERTY(cDamageZone)

REFLECT_SAVE(cDamageZone)

REFLECT_CREATE(cDamageZone)

REFLECT_ISKINDOF(cDamageZone, cMapZone)

REFLECT_RESOLVE(cDamageZone, cMapZone)

REFLECT_GET_CLASS(cDamageZone)

REFLECT_PROPERTIES(cDamageZone, cMapZone)

cDamageZone::cDamageZone() : mDamagePerSecond(0.0f), mUnitsDamagedFlags(0) {
}

cDamageZone::~cDamageZone() {
}

extern cDamageZonePoolList gDamageZonePoolList;               // the damage zones

inline void* operator new(unsigned long size, cGrowPoolListBase& list) {
    return list.alloc(size);
}

// files the zone in the damage zone list, then cMapZone's set-up; a damage zone is type 5
void cDamageZone::onLevelLoaded() {
    new (gDamageZonePoolList) cZonePoolEntry(this);
    cMapZone::onLevelLoaded();
    mZoneType = 5;
}

int cDamageZone::getPool() {
    return 0;
}

void cDamageZone::endCreate() {
}

// ---- static initialiser: the units-damaged flags, name, descriptor, group, the property definitions ----

#define FLAG(name, value) cFlagValue(name, value)

static cFlagsDescriptor sDamageZoneUnits("e32DamageZoneUnits",
    FLAG("COL_VEHICLE", 0x40) | FLAG("COL_AIRCRAFT", 0x80) | FLAG("COL_INFANTRY", 0x100));

REFLECT_STATICS(cDamageZone, cMapZone, cDamageZone::create, cTypeLink(0))

REFLECT_REGISTRAR(cDamageZoneRegistrar, sDamageZoneRegistrar)

inline cDamageZoneRegistrar::cDamageZoneRegistrar() {
    REFLECT_PROPERTY(cSFloatPropertyDef, cDamageZone, "sFloat32", mDamagePerSecond, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cDamageZone, "sUInt32", mUnitsDamagedFlags, 1, 4);
}
