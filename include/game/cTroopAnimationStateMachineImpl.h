// The animation state machine's functions animTurnNodeTowardsPoint .. animEnterState,
// included by cTroopAnimationStateMachine.cpp.
#ifndef GAME_CTROOPANIMATIONSTATEMACHINEIMPL_H
#define GAME_CTROOPANIMATIONSTATEMACHINEIMPL_H

extern "C" sVecXZ vectorGetXZ(const sVector4* v);   // defined further down the including file
extern "C" f32 vectorSignedAngleXZ(sVecXZ direction, sVecXZ target, sVecXZ side);

// turns node's pose item about x by angle (as turnPoseItemY)
static inline void turnPoseItemX(cTroopAnimationStateMachine* controller, u32 node, f32 angle) {
    sAnimPoseItem* item = &controller->mpPoseItems[node];
    register f32 a, sine, cosine;
    a = angle;
    sine = sin(a);
    cosine = cos(a);
    psTurnRowsXLoaded(item, sine, cosine);
    controller->mpPoseItems[node].mbUnrotated = 0;
}

// turns the pose item of mNodeIds[0] towards the point mLookAtPoint while one is set (mbLookAtSet, cleared here): the pitch
// and yaw errors against joint 0's matrix go through turnRateStep into the rates mHeadLook[2] / [3], the angles mHeadLook[0] / [1]
// follow them within their limits; without a point both errors bring the angles back to 0
void animTurnNodeTowardsPoint(cTroopAnimationStateMachine* animation) {
    f32 pitch = -animation->mHeadLook[0];
    f32 yaw = -animation->mHeadLook[1];
    if (animation->mbLookAtSet) {
        const sVector4* forward = &animation->mpJoints[0]->mTransform.mRow[2];
        sVector4 direction = psSub3(animation->mLookAtPoint, animation->mpJoints[0]->mTransform.mRow[3]);
        f32 length = psSqrtNewton(psLengthSq3(&direction));
        if (length > 1e-6f) {
            f32 inverse = 1.0f / length;
            direction.x *= inverse;
            direction.y *= inverse;
            direction.z *= inverse;
        } else {
            direction.x = direction.y = direction.z = 0.0f;
        }
        sVector4 side;
        psNeg3(&side, animation->mpJoints[0]->mTransform.mRow[1]);
        yaw = vectorSignedAngleXZ(vectorGetXZ(&direction), vectorGetXZ(forward), vectorGetXZ(&side));
        pitch = mathAsinClamped(direction.y) - mathAsinClamped(forward->y);
    }
    animation->mHeadLook[2] = turnRateStep(pitch, animation->mHeadLook[2], kLookTurnAccel, kLookTurnMaxRate, 0);
    animation->mHeadLook[3] = turnRateStep(yaw, animation->mHeadLook[3], kLookTurnAccel, kLookTurnMaxRate, 0);
    f32 rate, frame;
    rate = animation->mHeadLook[2];
    frame = gFrameTime;
    animation->mHeadLook[0] += rate * frame;
    f32 cx, cd;
    f32 dt = gFrameTime;
    animation->mHeadLook[1] = clampByOd(animation->mHeadLook[3] * dt + animation->mHeadLook[1], -1.5707964f, 1.5707964f);
    {
        cx = animation->mHeadLook[0];
        cd = 0.3926991f - cx;
        cx = cd >= 0.0f ? cx : 0.3926991f;
        cd = cx - (-0.3926991f);
        animation->mHeadLook[0] = cd >= 0.0f ? cx : -0.3926991f;
    }
    if (0.0f != animation->mHeadLook[0]) {
        turnPoseItemY(animation, animation->mNodeIds[0], animation->mHeadLook[0]);
    }
    if (0.0f != animation->mHeadLook[1]) {
        turnPoseItemX(animation, animation->mNodeIds[0], animation->mHeadLook[1]);
    }
    animation->mbLookAtSet = 0;
}

void cTroopAnimationStateMachine::setTwistTarget(f32 value, const sMatrix* matrix) {
    mTwistTarget = value;
    mTwistCurrent = mathAsinClamped(((const sVector4*)matrix)[2].y);
    startTwist();
}

bool cTroopAnimationStateMachine::isSidewaysOrBlended() {
    bool walkSide = false;
    bool sideways;
    u32 direction;
    int state = mState;
    f32 speed = mChannel2.mObject.mState.mWeight;
    if (state == 1) {
        direction = mDirection;
        sideways = true;
        if (direction != 1 && direction != 3) {
            sideways = false;
        }
        if (sideways) {
            walkSide = true;
        }
    }
    return walkSide || (state == 0x1D || state == 0x1C) && mChannel2.mAnim == 0x33 && speed > gTroopMoveAnimMinSpeed
        || mChannel2.mAnim == 0x1A && speed > gTroopMoveAnimMinSpeed;
}

void cTroopAnimationStateMachine::updateTwist() {
    int state = mState;
    bool turning = isTurnState(state);
    f32 current;
    f32 target = 0.0f;
    if (mbTwistRequested && (mOverlayKind == 1 || mOverlayKind == 0xA)
        && (turning || mChannel2.mObject.mState.mWeight > 0.75f
            && (state == 1 || state == 0xA || state == 0xB || state == 0xC || state == 0x21 || state == 0x22))) {
        target = mTwistTarget;
        current = mTwistCurrent;
        if (!turning) {
            target *= mChannel2.mObject.mState.mWeight;
        }
    } else {
        current = mTorsoTwist;
    }
    {
        f32 delta = target - current;
        f32 rate = 5.0f * mFrameTime;
        mTorsoTwist = clampByOd(mTorsoTwist + delta * rate, -0.7853982f, 0.7853982f);
    }
    if ((u32)mMode < 2) {
        animTurnTwoNodesY(this, mTorsoTwist);
    }
    mbTwistRequested = 0;
}

// the turn clamped to its limits
void cTroopAnimationStateMachine::updateTurnPose() {
    f32 diff = mLeanTarget - mLean;
    f32 limit = 2.0f * mFrameTime;
    diff = clampByOd(diff, -limit, limit);
    mLean = mLean + diff;
    if ((u32)mMode < 2) {
        applyTurnPose(mLean);
    }
}

void cTroopAnimationStateMachine::findNodes() {
    mNodeIds[0] = findNodeId(0x21);
    if (mNodeIds[0] == 0xFFFFFFFF) {
        mNodeIds[0] = findNodeId(0x22);
        mpJoints[0] = jointFindByKind(reinterpret_cast<cJoint*>(mpModel->mpNode), 0x22, 0);
    } else {
        mpJoints[0] = jointFindByKind(reinterpret_cast<cJoint*>(mpModel->mpNode), 0x21, 0);
    }
    mpJoints[1] = jointFindByKind(reinterpret_cast<cJoint*>(mpModel->mpNode), 0x26, 0);
    mNodeIds[1] = findNodeId(0x2B);
    mNodeIds[2] = findNodeId(0x27);
    mNodeIds[3] = findNodeId(0x28);
    if (mNodeIds[3] == 0xFFFFFFFF) {
        mNodeIds[3] = findNodeId(0x29);
    }
    mNodeIds[4] = findNodeId(0x2C);
    mNodeIds[5] = findNodeId(0x3A);
    mNodeIds[6] = findNodeId(0x31);
    mNodeIds[7] = findNodeId(0x24);
    mNodeIds[8] = findNodeId(0x23);
    mNodeIds[9] = findNodeId(0x39);
    mNodeIds[10] = findNodeId(0x30);
}

int cTroopAnimationStateMachine::findNodeId(u8 type) {
    cModelNode* nodes[2] = {0, 0};
    sNodeTagQuery query;
    query.mType = type;
    query.mMaximum = 2;
    query.mCount = 0;
    query.mpNodes = nodes;
    query.mpParents = 0;
    modelNodeTreeWalk(mpModel->mpNode, modelNodeCollectByType, 0, &query);
    if (nodes[0]) {
        return nodes[0]->mNodeId;
    }
    return -1;
}

void cTroopAnimationStateMachine::initSpeeds() {
    mWalkSpeed[0] = getAnimSpeed(0);
    mRunSpeed[0] = getAnimSpeed(1);
    mSwimSpeed = getAnimSpeed(0x2D);
    mWalkSpeed[1] = mWalkSpeed[3] = getAnimSpeed(6);
    mRunSpeed[1] = mRunSpeed[3] = getAnimSpeed(8);
    mSwimLeftSpeed = mSwimRightSpeed = 0.0f;
    mWalkSpeed[2] = getAnimSpeed(4);
    mRunSpeed[2] = getAnimSpeed(5);
    mSwimBackSpeed = getAnimSpeed(0x2E);
    if (mpAnimSet->mpSlots[3].mpClip) {
        mChargeSpeed = getAnimSpeed(3);
    } else {
        mChargeSpeed = 0.0f;
    }
    for (u8 i = 0; i < 4; i++) {
        int id = i + 0x6C;
        if (mpAnimSet->mpSlots[id].mpClip) {
            mMeleeBlockWalkSpeed[i] = getAnimSpeed(id);
        } else {
            mMeleeBlockWalkSpeed[i] = 0.0f;
        }
    }
    if (mpAnimSet->mpSlots[0x71].mpClip) {
        mMeleeEvasionLeftSpeed = getAnimSpeed(0x71);
    } else {
        mMeleeEvasionLeftSpeed = 0.0f;
    }
    if (mpAnimSet->mpSlots[0x72].mpClip) {
        mMeleeEvasionRightSpeed = getAnimSpeed(0x72);
    } else {
        mMeleeEvasionRightSpeed = 0.0f;
    }
}

f32 cTroopAnimationStateMachine::getAnimSpeed(u32 id) {
    f32 length = getAnimLength(id);
    animJointPoseFromClip(reinterpret_cast<sAnimPose*>(&mPose), mNodeIds[1], id, 0.0f, 0, 0, 0);
    sVector4 start = mpPoseItems[mNodeIds[1]].mPosition;
    animJointPoseFromClip(reinterpret_cast<sAnimPose*>(&mPose), mNodeIds[1], id, length, 0, 0, 0);
    sVector4 end = mpPoseItems[mNodeIds[1]].mPosition;
    sVector4 move = psSub3(end, start);
    return sqrtOf(psLengthSq3(&move)) / length;
}

// enters state id with the clip blends of each state (animEnterClipStateBlended or the state's own entry); 0 while a state
// change is pending (mPendingState) and in state 0 (then animSetState), 1 when id is the state already or once it is entered
int animEnterState(cTroopAnimationStateMachine* controller, int id, f32 blend) {
    controller->mTimeScale = blend;
    if (controller->mPendingState) {
        return 0;
    }
    int state = controller->mState;
    if (state == 0) {
        animSetState(controller, id, 1.0f);
        return 0;
    }
    if (id == state) {
        return 1;
    }
    switch (id) {
    case 1:
        animEnterWalk(controller);
        break;
    case 2:
        animEnterStandingClip(controller);
        break;
    case 3:
        animEnterCharge(controller);
        break;
    case 5:
        animEnterClipStateBlended(controller, 5, 0x20, 0, 0, 0.3f, 0.3f);
        break;
    case 7:
        animEnterClipStateBlended(controller, 7, 0x22, 0, 0, 0.3f, 0.3f);
        break;
    case 6:
        animEnterClipStateBlended(controller, 6, 0x21, 0, 0, 0.3f, 0.3f);
        break;
    case 8:
        animEnterClipStateBlended(controller, 8, 0x23, 0, 0, 0.3f, 0.3f);
        break;
    case 0xA:
        animEnterIdle(controller);
        break;
    case 9:
        controller->enterState09();
        break;
    case 0xB:
        animEnterIdleB(controller);
        break;
    case 0xC:
        animEnterTurnOnSpot(controller);
        break;
    case 0xD:
        controller->enterState0D();
        break;
    case 0xE:
        controller->enterState0E();
        break;
    case 0x10:
        animEnterCombatDive(controller);
        break;
    case 0x52:
        if (controller->mpParams->mTurn180) {
            controller->enterState52();
        }
        break;
    case 0x11:
        controller->enterState11();
        break;
    case 0x12:
        if (state != 0x10 && state != 0x11 && state != 0x12 && controller->mpAnimSet->mpSlots[0xF].mpClip) {
            controller->mbResumeCrouch = state == 0x1C;
            f32 blendIn = controller->mpParams->mForwardRollBlendTime;
            f32 scale = controller->mpParams->mRollWalkTime;
            animEnterClipStateBlended(controller, 0x12, 0xF, 0, 0, blendIn, blendIn);
            controller->mTimerStart = scale * controller->getAnimLength(0xF);
        }
        break;
    case 0x13: {
            animEnterClipStateBlended(controller, 0x13, 0x24, 0, 0, controller->mpParams->mJumpLaunchBlendTime, controller->mpParams->mJumpLaunchBlendTime);
            f32 length = controller->getAnimLength(0x24);
            f32 scale = controller->mpParams->mJumpFallTime;
            controller->mTimerStart = length * scale;
        break;
    }
    case 0x14:
        animEnterStop(controller);
        break;
    case 0xF: {
            animEnterClipStateBlended(controller, 0xF, 0x2F, 0, 0, controller->mpParams->mJumpLaunchBlendTime, controller->mpParams->mJumpLaunchBlendTime);
            f32 length = controller->getAnimLength(0x2F);
            f32 scale = controller->mpParams->mJumpFallTime;
            controller->mTimerStart = length * scale;
        break;
    }
    case 0x15:
        animEnterClipStateBlended(controller, 0x15, 0x25, 0, 0, 0.01f, 0.01f);
        controller->mTimerStart = 0.5f;
        break;
    case 0x16:
        animEnterClipStateBlended(controller, 0x16, 0x2A, 0, 0, 0.1f, 0.1f);
        break;
    case 0x17: {
        int anim = 0x26;
        if (controller->mMoveSpeed > 0.0f && controller->mpAnimSet->mpSlots[0x27].mpClip) {
            anim = 0x27;
        }
        animEnterClipStateBlended(controller, 0x17, anim, 0, 0, controller->mpParams->mJumpLandBlendTime, controller->mpParams->mJumpLandBlendTime);
        f32 length = controller->getAnimLength(anim);
        f32 scale = controller->mpParams->mLandWalkTime;
        controller->mTimerStart = length * scale;
        break;
    }
    case 0x18:
        animEnterClipStateBlended(controller, 0x18, 0x2B, 0, 0, 0.1f, 0.1f);
        break;
    case 0x19:
        animEnterClipStateBlended(controller, 0x19, 0x1D, 0, 0, 0.2f, 0.2f);
        controller->mTimerStart = 0.8f * controller->getAnimLength(0x1D);
        break;
    case 0x23:
        animEnterClipStateBlended(controller, 0x23, 0x43, 0, 0, 0.2f, 0.2f);
        break;
    case 0x25:
        if (controller->mpAnimSet->mpSlots[0x31].mpClip) {
            animEnterClipStateBlended(controller, 0x25, 0x31, 0, 0, 0.2f, 0.2f);
            break;
        }
        // no clip 0x31: as state 0x24
    case 0x24:
        animEnterClipStateBlended(controller, 0x24, controller->mDeathClip, 0, 0, 0.2f, 0.2f);
        break;
    case 0x26:
        if (controller->mpParams->mRaiseFlag) {
            animEnterClipStateBlended(controller, 0x26, 0x49, 0, 0, 0.2f, 0.2f);
        }
        break;
    case 0x51:
        if (controller->mpParams->mTurnHandle) {
            animEnterClipStateBlended(controller, 0x51, 0x90, 0, 0, 0.2f, 0.2f);
        }
        break;
    case 0x1E:
        animEnterClipStateBlended(controller, 0x1E, 0x2C, 0, 0, 0.3f, 0.3f);
        break;
    case 0x20:
        controller->mFullPoseTimeLeft = 0.2f;
        controller->enterState20();
        break;
    case 0x1F:
        controller->mFullPoseTimeLeft = 0.2f;
        controller->enterState1F();
        break;
    case 0x21:
        controller->mFullPoseTimeLeft = 0.3f;
        animEnterClipStateBlended(controller, 0x21, 0x42, 0, 0, 0.3f, 0.3f);
        controller->startTimerFromParams();
        if (controller->mbTwistRequested) {
            animChannelRampWeight(&controller->mChannel2, 0.99f, 0.3f);
        }
        break;
    case 0x22:
        controller->mFullPoseTimeLeft = 0.3f;
        animEnterClipStateBlended(controller, 0x22, 0x41, 0, 0, 0.3f, 0.3f);
        if (controller->mbTwistRequested) {
            animChannelRampWeight(&controller->mChannel2, 0.99f, 0.3f);
        }
        break;
    case 0x1A: {
            animEnterClipStateBlended(controller, 0x1A, 0x38, 0, 0, 0.3f, 0.3f);
            f32 length = controller->getAnimLength(0x38);
            controller->mOverlayKind = 0;
            controller->mTimerStart = 0.8f * length;
        break;
    }
    case 0x1B: {
            animEnterClipStateBlended(controller, 0x1B, 0x39, 0, 0, 0.3f, 0.3f);
            f32 length = controller->getAnimLength(0x39);
            controller->mOverlayKind = 0;
            controller->mTimerStart = 0.8f * length;
        break;
    }
    case 0x1C:
        animEnterClipStateBlended(controller, 0x1C, 0x37, 0, 0, 0.3f, 0.3f);
        break;
    case 0x1D:
        controller->enterState1D();
        break;
    case 0x27:
        animEnterVictory(controller);
        break;
    case 0x28:
        animEnterClipStateBlended(controller, 0x28, 0x55, 0, 0, 0.01f, 0.01f);
        controller->mTimerStart = controller->getAnimLength(0x55);
        controller->mOverlayKind = 0;
        break;
    case 0x3E: {
        int anim = id + 0x2D;
        f32 length = controller->getAnimLength(anim);
        animEnterClipStateBlended(controller, id, anim, 0, 0, length, length);
        controller->mTimerStart = length;
        controller->mTimer = controller->mTimerStart;
        break;
    }
    case 0x29:
    case 0x2A:
    case 0x2B:
    case 0x2C:
    case 0x2D:
    case 0x2E:
    case 0x2F:
    case 0x30:
    case 0x31:
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x36:
    case 0x37:
    case 0x38:
    case 0x39:
    case 0x3A:
    case 0x3B:
    case 0x3C:
    case 0x3D:
    case 0x44:
    case 0x45:
    case 0x46:
    case 0x47:
    case 0x48:
    case 0x49:
    case 0x4A:
    case 0x4B:
    case 0x4C:
    case 0x4D:
    case 0x4E:
    case 0x4F:
    case 0x50: {
        if (controller->mOverlayKind == 9) {
            controller->setOverlay(1);
            animChannelSetWeightNow(&controller->mChannel2, 0.0f);
        }
        int anim = id + 0x2D;
        animEnterClipStateBlended(controller, id, anim, 0, 1, 0.0f, 0.01f);
        controller->mTimerStart = controller->getAnimLength(anim);
        controller->mTimer = controller->mTimerStart;
        break;
    }
    case 0x3F:
    case 0x40:
    case 0x41:
    case 0x42:
    case 0x43: {
        if (controller->mOverlayKind == 9) {
            controller->finishOverlay();
        }
        int anim = id + 0x2D;
        animEnterClipStateBlended(controller, id, anim, 0, 0, 0.2f, 0.2f);
        controller->mTimerStart = controller->getAnimLength(anim);
        controller->mTimer = controller->mTimerStart;
        break;
    }
    }
    return 1;
}

#endif
