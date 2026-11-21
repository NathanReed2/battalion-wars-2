// KNET message classes: write/read of each message type (bit stream coding), their dispatch and vtables.
// The messages are built and read by cNetGame (one static instance per type); the handlers sit behind
// msgQueueDispatch (msgQueue).
#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetUnitStateMessage.h"
#include "game/net/cNetSurfaceVehicleStateMessage.h"
#include "game/net/sNetByteList.h"
#include "game/sVector4.h"
#include "game/kuju_ps.h"
#include "game/net/cNetMotionMessage.h"
#include "game/net/cNetAirVehicleMotionMessage.h"
#include "game/net/cNetPathingMessage.h"
#include "game/net/cNetCharacterStateMessage.h"
#include "game/net/cNetGroundVehicleStateMessage.h"
#include "game/net/cNetWaterVehicleStateMessage.h"
#include "game/net/cNetAirVehicleStateMessage.h"
#include "game/net/cNetBuildingStateMessage.h"
#include "game/net/cNetDamageMessage.h"
#include "game/net/cNetProjectileShotMessage.h"
#include "game/net/cNetScatterShotMessage.h"
#include "game/net/cNetPickupDropMessage.h"
#include "game/net/cNetPickupRemoveMessage.h"
#include "game/net/cNetDestroyableKillMessage.h"
#include "game/net/cNetMissionCompleteMessage.h"
#include "game/net/cNetSkirmishScoreMessage.h"
#include "game/net/cNetSkillMessage.h"
#include "game/net/cNetSlotRequestMessage.h"
#include "game/net/cNetSlotOccupantMessage.h"
#include "game/net/cNetSlotVacateMessage.h"
#include "game/net/cNetCutsceneSkipMessage.h"
#include "game/net/cNetThrowUnitMessage.h"
#include "game/net/cNetCoopMarkerClearMessage.h"
#include "game/net/cNetCoopMarkerPlaceMessage.h"
#include "game/net/cNetCoopMarkerPositionMessage.h"
#include "game/net/cNetCoopMarkerAnswerMessage.h"

// Short names for the stream coders (cBitStream), local to this unit.
static inline void writeBool(cBitStream* s, int v) { s->writeBit(v); }
static inline bool readBool(cBitStream* s) { return s->readBit(); }
static inline void writeFloat(cBitStream* s, f32 v) { s->writeFloat(v); }
static inline f32 readFloat(cBitStream* s) { return s->readFloat(); }
static inline void writeFloat(cBitStream* s, f32 v, f32 lo, f32 hi, int bits) { s->writeQuantized(v, lo, hi, bits); }
static inline f32 readFloat(cBitStream* s, f32 lo, f32 hi, int bits) { return s->readQuantized(lo, hi, bits); }
static inline void writeBits(cBitStream* s, u32 v, int bits) { s->writeBits(v, bits); }
static inline u32 readBits(cBitStream* s, int bits) { return s->readBits(bits); }
static inline void writeInt(cBitStream* s, s32 v, s32 lo, s32 hi) { s->writeRange(v, lo, hi); }
static inline s32 readInt(cBitStream* s, s32 lo, s32 hi) { return s->readRange(lo, hi); }
static inline void writeUInt(cBitStream* s, u32 v, u32 lo, u32 hi) { s->writeRangeU(v, lo, hi); }
static inline u32 readUInt(cBitStream* s, u32 lo, u32 hi) { return s->readRangeU(lo, hi); }

// ---- the messages ----

void cNetObjectMessage::write(cBitStream* stream) const {
    writeInt(stream, mObjectId, 0, 254);
}

void cNetObjectMessage::read(cBitStream* stream) {
    mObjectId = readInt(stream, 0, 254);
}

void cNetMotionMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
    writeFloat(stream, mPosition.x, -2048.0f, 2048.0f, 16);
    writeFloat(stream, mPosition.y, 0.0f, 1024.0f, 16);
    writeFloat(stream, mPosition.z, -2048.0f, 2048.0f, 16);
    writeFloat(stream, mHeading, -3.1415927f, 3.1415927f, 8);
    writeFloat(stream, mVelocity.x, -100.0f, 100.0f, 16);
    writeFloat(stream, mVelocity.y, -100.0f, 100.0f, 16);
    writeFloat(stream, mVelocity.z, -100.0f, 100.0f, 16);
}

void cNetMotionMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
    mPosition.x = readFloat(stream, -2048.0f, 2048.0f, 16);
    mPosition.y = readFloat(stream, 0.0f, 1024.0f, 16);
    mPosition.z = readFloat(stream, -2048.0f, 2048.0f, 16);
    mHeading = readFloat(stream, -3.1415927f, 3.1415927f, 8);
    mVelocity.x = readFloat(stream, -100.0f, 100.0f, 16);
    mVelocity.y = readFloat(stream, -100.0f, 100.0f, 16);
    mVelocity.z = readFloat(stream, -100.0f, 100.0f, 16);
}

void cNetAirVehicleMotionMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
    writeFloat(stream, mPosition.x);
    writeFloat(stream, mPosition.y);
    writeFloat(stream, mPosition.z);
    writeFloat(stream, mRotation[0]);
    writeFloat(stream, mRotation[1]);
    writeFloat(stream, mRotation[2]);
    writeFloat(stream, mRotation[3]);
    writeFloat(stream, mVelocity.x);
    writeFloat(stream, mVelocity.y);
    writeFloat(stream, mVelocity.z);
}

void cNetAirVehicleMotionMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
    mPosition.x = readFloat(stream);
    mPosition.y = readFloat(stream);
    mPosition.z = readFloat(stream);
    mPosition.w = 1.0f;
    mRotation[0] = readFloat(stream);
    mRotation[1] = readFloat(stream);
    mRotation[2] = readFloat(stream);
    mRotation[3] = readFloat(stream);
    mVelocity.x = readFloat(stream);
    mVelocity.y = readFloat(stream);
    mVelocity.z = readFloat(stream);
    mVelocity.w = 1.0f;
}

void cNetPathingMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
}

void cNetPathingMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
}

void cNetUnitStateMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
    writeInt(stream, mMode, 0, 3);
    writeFloat(stream, mElevation, -1.5707964f, 1.5707964f, 8);
    writeInt(stream, mTargetObjectId, 0, 255);
    writeInt(stream, mHealthStep, 0, 15);
    writeBool(stream, mbFiredThisFrame);
    writeBits(stream, mSequence, 4);
}

void cNetUnitStateMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
    mMode = readInt(stream, 0, 3);
    mElevation = readFloat(stream, -1.5707964f, 1.5707964f, 8);
    mTargetObjectId = readInt(stream, 0, 255);
    mHealthStep = readInt(stream, 0, 15);
    mbFiredThisFrame = readBool(stream);
    mSequence = readBits(stream, 4);
}

void cNetCharacterStateMessage::write(cBitStream* stream) const {
    cNetUnitStateMessage::write(stream);
    writeInt(stream, mCharacterMode, 0, 13);
}

void cNetCharacterStateMessage::read(cBitStream* stream) {
    cNetUnitStateMessage::read(stream);
    mCharacterMode = readInt(stream, 0, 13);
}

void sNetByteList::write(cBitStream* stream) const {
    writeInt(stream, mCount, 0, 9);
    for (u32 i = 0; i < mCount; i++) {
        writeInt(stream, mTargetIds[i], 0, 255);
    }
}

void sNetByteList::read(cBitStream* stream) {
    mCount = readInt(stream, 0, 9);
    for (u32 i = 0; i < mCount; i++) {
        mTargetIds[i] = readInt(stream, 0, 255);
    }
}

void cNetSurfaceVehicleStateMessage::write(cBitStream* stream) const {
    cNetUnitStateMessage::write(stream);
    f32 angle = mAimYaw;
    if (angle > 3.1415927f) {
        angle -= 6.2831855f;
    }
    if (angle < -3.1415927f) {
        angle += 6.2831855f;
    }
    writeFloat(stream, angle, -3.1415927f, 3.1415927f, 8);
    mBytes.write(stream);
    writeBool(stream, mbOnCarrier);
}

void cNetSurfaceVehicleStateMessage::read(cBitStream* stream) {
    cNetUnitStateMessage::read(stream);
    mAimYaw = readFloat(stream, -3.1415927f, 3.1415927f, 8);
    mBytes.read(stream);
    mbOnCarrier = readBool(stream);
}

void cNetGroundVehicleStateMessage::write(cBitStream* stream) const {
    cNetSurfaceVehicleStateMessage::write(stream);
}

void cNetGroundVehicleStateMessage::read(cBitStream* stream) {
    cNetSurfaceVehicleStateMessage::read(stream);
}

void cNetWaterVehicleStateMessage::write(cBitStream* stream) const {
    cNetSurfaceVehicleStateMessage::write(stream);
    writeBool(stream, mbDive);
    writeBool(stream, mbBeached);
}

void cNetWaterVehicleStateMessage::read(cBitStream* stream) {
    cNetSurfaceVehicleStateMessage::read(stream);
    mbDive = readBool(stream);
    mbBeached = readBool(stream);
}

void cNetAirVehicleStateMessage::write(cBitStream* stream) const {
    cNetUnitStateMessage::write(stream);
    writeBool(stream, mbRolling);
    mSlotTargetIds.write(stream);
    writeInt(stream, mFlightState, 0, 10);
}

void cNetAirVehicleStateMessage::read(cBitStream* stream) {
    cNetUnitStateMessage::read(stream);
    mbRolling = readBool(stream);
    mSlotTargetIds.read(stream);
    mFlightState = readInt(stream, 0, 10);
}

void cNetBuildingStateMessage::write(cBitStream* stream) const {
    cNetUnitStateMessage::write(stream);
    writeBool(stream, mbCapturePoint);
    if (mbCapturePoint) {
        writeInt(stream, mFlagHeightPercent, 0, 100);
        writeInt(stream, mHolderArmy, -1, 8);
    } else {
        f32 angle = mYaw;
        if (angle > 6.2831855f) {
            angle -= 6.2831855f;
        }
        if (angle < 0.0f) {
            angle += 6.2831855f;
        }
        writeFloat(stream, angle, 0.0f, 6.2831855f, 8);
        mSlotTargetIds.write(stream);
    }
}

void cNetBuildingStateMessage::read(cBitStream* stream) {
    cNetUnitStateMessage::read(stream);
    mbCapturePoint = readBool(stream);
    if (mbCapturePoint) {
        mFlagHeightPercent = readInt(stream, 0, 100);
        mHolderArmy = readInt(stream, -1, 8);
    } else {
        mYaw = readFloat(stream, 0.0f, 6.2831855f, 8);
        mSlotTargetIds.read(stream);
    }
}

void cNetDamageMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
    writeFloat(stream, mDamage);
    writeBits(stream, mAttackerId, 8);
}

void cNetDamageMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
    mDamage = readFloat(stream);
    mAttackerId = readBits(stream, 8);
}

void cNetProjectileShotMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
    writeUInt(stream, mTargetObjectId, 0, 255);
    writeFloat(stream, mVelocityX);
    writeFloat(stream, mVelocityY);
    writeFloat(stream, mVelocityZ);
    writeFloat(stream, mVelocityW);
    writeFloat(stream, mDamageFactor);
    writeFloat(stream, mChargeScale);
    writeFloat(stream, mPowerLimit);
    writeBool(stream, mMuzzle != 0);
    if (mMuzzle != 0) {
        writeUInt(stream, mMuzzle, 0, 7);
    }
    writeBool(stream, mSeat != 255);
    if (mSeat != 255) {
        writeUInt(stream, mSeat, 0, 9);
    }
    writeBool(stream, mbHasLaunchPosition);
    if (mbHasLaunchPosition) {
        writeFloat(stream, mLaunchPosition.x, -2048.0f, 2048.0f, 16);
        writeFloat(stream, mLaunchPosition.y, 0.0f, 1024.0f, 16);
        writeFloat(stream, mLaunchPosition.z, -2048.0f, 2048.0f, 16);
    }
}

void cNetProjectileShotMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
    mTargetObjectId = readUInt(stream, 0, 255);
    mVelocityX = readFloat(stream);
    mVelocityY = readFloat(stream);
    mVelocityZ = readFloat(stream);
    mVelocityW = readFloat(stream);
    mDamageFactor = readFloat(stream);
    mChargeScale = readFloat(stream);
    mPowerLimit = readFloat(stream);
    if (readBool(stream)) {
        mMuzzle = readUInt(stream, 0, 7);
    } else {
        mMuzzle = 0;
    }
    if (readBool(stream)) {
        mSeat = readUInt(stream, 0, 9);
    } else {
        mSeat = 255;
    }
    mbHasLaunchPosition = readBool(stream);
    if (mbHasLaunchPosition) {
        mLaunchPosition.x = readFloat(stream, -2048.0f, 2048.0f, 16);
        mLaunchPosition.y = readFloat(stream, 0.0f, 1024.0f, 16);
        mLaunchPosition.z = readFloat(stream, -2048.0f, 2048.0f, 16);
        mLaunchPosition.w = 1.0f;
    } else {
        psCopyVec4(&mLaunchPosition, &gOrigin);
    }
}

void cNetScatterShotMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
    writeUInt(stream, mTargetObjectId, 0, 255);
    writeFloat(stream, mScatterX, -1.0f, 1.0f, 4);
    writeFloat(stream, mScatterY, -1.0f, 1.0f, 4);
    writeBool(stream, mMuzzle != 0);
    if (mMuzzle != 0) {
        writeUInt(stream, mMuzzle, 0, 7);
    }
    writeBool(stream, mSeat != 255);
    if (mSeat != 255) {
        writeUInt(stream, mSeat, 0, 9);
    }
}

void cNetScatterShotMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
    mTargetObjectId = readUInt(stream, 0, 255);
    mScatterX = readFloat(stream, -1.0f, 1.0f, 4);
    mScatterY = readFloat(stream, -1.0f, 1.0f, 4);
    if (readBool(stream)) {
        mMuzzle = readUInt(stream, 0, 7);
    } else {
        mMuzzle = 0;
    }
    if (readBool(stream)) {
        mSeat = readUInt(stream, 0, 9);
    } else {
        mSeat = 255;
    }
}

void cNetPickupDropMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
    writeUInt(stream, mBaseIndex, 0, 15);
    writeFloat(stream, mPosition.x);
    writeFloat(stream, mPosition.y);
    writeFloat(stream, mPosition.z);
    writeFloat(stream, mVelocity.x, -31.0f, 31.0f, 8);
    writeFloat(stream, mVelocity.y, -31.0f, 31.0f, 8);
    writeFloat(stream, mVelocity.z, -31.0f, 31.0f, 8);
    writeBool(stream, mbAirDrop);
}

void cNetPickupDropMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
    mBaseIndex = readUInt(stream, 0, 15);
    mPosition.x = readFloat(stream);
    mPosition.y = readFloat(stream);
    mPosition.z = readFloat(stream);
    mVelocity.x = readFloat(stream, -31.0f, 31.0f, 8);
    mVelocity.y = readFloat(stream, -31.0f, 31.0f, 8);
    mVelocity.z = readFloat(stream, -31.0f, 31.0f, 8);
    mbAirDrop = readBool(stream);
}

void cNetPickupRemoveMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
}

void cNetPickupRemoveMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
}

void cNetDestroyableKillMessage::write(cBitStream* stream) const {
    writeUInt(stream, mIndex, 0, 2047);
}

void cNetDestroyableKillMessage::read(cBitStream* stream) {
    mIndex = readUInt(stream, 0, 2047);
}

void cNetMissionCompleteMessage::write(cBitStream* stream) const {
    writeUInt(stream, mPlayer, 0, 3);
    writeBool(stream, mbWon);
    writeBits(stream, mReasonForDefeat, 16);
}

void cNetMissionCompleteMessage::read(cBitStream* stream) {
    mPlayer = readUInt(stream, 0, 3);
    mbWon = readBool(stream);
    mReasonForDefeat = readBits(stream, 16);
}

void cNetSkirmishScoreMessage::write(cBitStream* stream) const {
    for (int i = 0; i < 7; i++) {
        writeBits(stream, mScores[i], 14);
        for (int j = 0; j < 4; j++) {
            writeBits(stream, mKills[i][j], 8);
        }
    }
}

void cNetSkirmishScoreMessage::read(cBitStream* stream) {
    for (int i = 0; i < 7; i++) {
        mScores[i] = readBits(stream, 14);
        for (int j = 0; j < 4; j++) {
            mKills[i][j] = readBits(stream, 8);
        }
    }
}

void cNetSkillMessage::write(cBitStream* stream) const {
    writeFloat(stream, mSkill);
    writeFloat(stream, mSkillUncertainty);
}

void cNetSkillMessage::read(cBitStream* stream) {
    mSkill = readFloat(stream);
    mSkillUncertainty = readFloat(stream);
}

void cNetSlotRequestMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
    writeBool(stream, mbHolderIsObject);
    if (mbHolderIsObject) {
        writeUInt(stream, mHolderId, 0, 254);
        writeUInt(stream, mSlot, 0, 9);
    } else {
        writeUInt(stream, mHolderId, 0, 2046);
        writeUInt(stream, mSlot, 0, 3);
    }
}

void cNetSlotRequestMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
    mbHolderIsObject = readBool(stream);
    if (mbHolderIsObject) {
        mHolderId = readUInt(stream, 0, 254);
        mSlot = readUInt(stream, 0, 9);
    } else {
        mHolderId = readUInt(stream, 0, 2046);
        mSlot = readUInt(stream, 0, 3);
    }
}

void cNetSlotOccupantMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
    writeBool(stream, mbHolderIsObject);
    if (mbHolderIsObject) {
        writeUInt(stream, mHolderId, 0, 254);
        writeUInt(stream, mSlot, 0, 9);
    } else {
        writeUInt(stream, mHolderId, 0, 2046);
        writeUInt(stream, mSlot, 0, 3);
    }
}

void cNetSlotOccupantMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
    mbHolderIsObject = readBool(stream);
    if (mbHolderIsObject) {
        mHolderId = readUInt(stream, 0, 254);
        mSlot = readUInt(stream, 0, 9);
    } else {
        mHolderId = readUInt(stream, 0, 2046);
        mSlot = readUInt(stream, 0, 3);
    }
}

void cNetSlotVacateMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
    writeBool(stream, mbHolderIsObject);
    if (mbHolderIsObject) {
        writeUInt(stream, mHolderId, 0, 254);
        writeUInt(stream, mSlot, 0, 9);
        writeBool(stream, mbNotifyHolder);
    } else {
        writeUInt(stream, mHolderId, 0, 2046);
        writeUInt(stream, mSlot, 0, 3);
        writeBool(stream, mbNotifyHolder);
    }
}

void cNetSlotVacateMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
    mbHolderIsObject = readBool(stream);
    if (mbHolderIsObject) {
        mHolderId = readUInt(stream, 0, 254);
        mSlot = readUInt(stream, 0, 9);
        mbNotifyHolder = readBool(stream);
    } else {
        mHolderId = readUInt(stream, 0, 2046);
        mSlot = readUInt(stream, 0, 3);
        mbNotifyHolder = readBool(stream);
    }
}

void cNetCutsceneSkipMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
    writeUInt(stream, mState, 0, 2);
}

void cNetCutsceneSkipMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
    mState = readUInt(stream, 0, 2);
}

void cNetThrowUnitMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
    writeUInt(stream, mUnitId, 0, 254);
    writeFloat(stream, mImpulseX, -128.0f, 127.0f, 16);
    writeFloat(stream, mImpulseY, 0.0f, 63.0f, 16);
    writeFloat(stream, mImpulseZ, -128.0f, 127.0f, 16);
}

void cNetThrowUnitMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
    mUnitId = readUInt(stream, 0, 254);
    mImpulseX = readFloat(stream, -128.0f, 127.0f, 16);
    mImpulseY = readFloat(stream, 0.0f, 63.0f, 16);
    mImpulseZ = readFloat(stream, -128.0f, 127.0f, 16);
}

void cNetCoopMarkerClearMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
}

void cNetCoopMarkerClearMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
}

void cNetCoopMarkerPlaceMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
    writeUInt(stream, mMarkedObjectId, 0, 254);
}

void cNetCoopMarkerPlaceMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
    mMarkedObjectId = readUInt(stream, 0, 254);
}

void cNetCoopMarkerPositionMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
    writeFloat(stream, mPositionX, -2048.0f, 2048.0f, 16);
    writeFloat(stream, mPositionY, 0.0f, 1024.0f, 16);
    writeFloat(stream, mPositionZ, -2048.0f, 2048.0f, 16);
}

void cNetCoopMarkerPositionMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
    mPositionX = readFloat(stream, -2048.0f, 2048.0f, 16);
    mPositionY = readFloat(stream, 0.0f, 1024.0f, 16);
    mPositionZ = readFloat(stream, -2048.0f, 2048.0f, 16);
}

void cNetCoopMarkerAnswerMessage::write(cBitStream* stream) const {
    cNetObjectMessage::write(stream);
    writeBool(stream, mbAgree);
}

void cNetCoopMarkerAnswerMessage::read(cBitStream* stream) {
    cNetObjectMessage::read(stream);
    mbAgree = readBool(stream);
}

