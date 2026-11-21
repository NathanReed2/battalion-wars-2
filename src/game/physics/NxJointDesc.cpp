// The joint descriptions' defaults and checks (NxJointDesc, NxD6JointDesc, NxRevoluteJointDesc)
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

// sets the defaults
void NxJointDesc::setToDefault() {
    initDefaults();
}

void nxJointDescKeepConstructor() {
    NxJointDesc desc(0);
}

// sets the defaults
void NxD6JointDesc::setToDefault() {
    initDefaults();
    jointFlags = 2;
    xMotion = 2;
    yMotion = 2;
    zMotion = 2;
    twistMotion = 2;
    swing1Motion = 2;
    swing2Motion = 2;
    drivePositionX = 0.0f;
    drivePositionY = 0.0f;
    drivePositionZ = 0.0f;
    driveOrientationX = 0.0f;
    driveOrientationY = 0.0f;
    driveOrientationZ = 0.0f;
    driveOrientationW = 1.0f;
    driveLinearVelocityX = 0.0f;
    driveLinearVelocityY = 0.0f;
    driveLinearVelocityZ = 0.0f;
    driveAngularVelocityX = 0.0f;
    driveAngularVelocityY = 0.0f;
    driveAngularVelocityZ = 0.0f;
    projectionMode = 0;
    projectionDistance = 0.1f;
    projectionAngle = 0.0872f;
    flags = 0;
    gearRatio = 1.0f;
}

void nxJointDescKeepDerivedConstructors() {
    NxRevoluteJointDesc revolute;
    NxD6JointDesc d6;
}

// checks the description
int NxD6JointDesc::isValid() const {
    if (flags & 1) {
        if (swing1Motion == 0 || swing2Motion == 0 || twistMotion == 0) {
            return 0;
        }
    }
    if (swing1Motion == 1) {
        if (swing1Limit.value < 0.0f) {
            return 0;
        }
        if (swing1Limit.value > 3.1415927f) {
            return 0;
        }
    }
    if (swing2Motion == 1) {
        if (swing2Limit.value < 0.0f) {
            return 0;
        }
        if (swing2Limit.value > 3.1415927f) {
            return 0;
        }
    }
    if (twistMotion == 1) {
        if (twistLimitLow.value < -3.1415927f) {
            return 0;
        }
        if (twistLimitHigh.value > 3.1415927f) {
            return 0;
        }
        if (twistLimitLow.value > twistLimitHigh.value) {
            return 0;
        }
    }
    if (swing1Motion == 1 && swing2Motion == 2) {
        if (swing1Limit.value > 1.5707964f) {
            return 0;
        }
    }
    if (swing2Motion == 1 && swing1Motion == 2) {
        if (swing2Limit.value > 1.5707964f) {
            return 0;
        }
    }
    if ((flags & 2) && twistMotion == 0) {
        return 0;
    }
    return baseValid();
}

// checks the description
int NxJointDesc::isValid() const {
    return baseValid();
}

// checks the description
int NxRevoluteJointDesc::isValid() const {
    if (projectionDistance < 0.0f) {
        return 0;
    }
    if (projectionAngle < 0.02f) {
        return 0;
    }
    int ok = 0;
    if (limitLowRestitution >= 0.0f && limitLowRestitution <= 1.0f && limitLowHardness >= 0.0f && limitLowHardness <= 1.0f && limitHighRestitution >= 0.0f && limitHighRestitution <= 1.0f
        && limitHighHardness >= 0.0f && limitHighHardness <= 1.0f && limitLowValue <= limitHighValue) {
        ok = 1;
    }
    if (!ok) {
        return 0;
    }
    bool spring = motorMaxForce >= 0.0f;
    if (!spring) {
        return 0;
    }
    ok = 0;
    if (springSpring >= 0.0f && springDamper >= 0.0f) {
        ok = 1;
    }
    if (!ok) {
        return 0;
    }
    return baseValid();
}
