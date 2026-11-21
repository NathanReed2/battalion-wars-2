// Steering and hit responses of the unit controllers: how a vehicle or character is pushed off the obstacles it
// touches, steered towards its waypoint and kept off walls
// by eight probes around it.
#include "game/cMovingUnit.h"
#include "game/sSteerState.h"
#include "game/cVehicleCollisionResponse.h"
#include "game/cPhysicsObject.h"
#include "game/cMovementController.h"
#include "game/cAnimatedModel.h"
#include "game/cCharacter.h"
#include "game/cWaterVehicle.h"
#include "game/sVectorXZ.h"
#include "game/sFlat.h"
#include "game/sSteerCurve.h"
#include "game/sHitTuning.h"
#include "game/sProbePoint.h"
#include "game/cNodeHierarchy.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/fastSqrt.h"
#include "game/scalar_ops.h"
#include "game/unitSteering.h"

extern "C" {
float __fabsf(float x);
}

// the inline helpers of the vector library
static inline f32 maxf(f32 a, f32 b) {
    return (a - b >= 0.0f) ? a : b;
}

// min(a, b) by the difference, for hitGetResponse
static inline f32 minfIf(f32 a, f32 b) {
    f32 d = b - a;
    if (d >= 0.0f) {
        return a;
    }
    return b;
}

static inline f32 lengthOf(const sVector4& v) {
    return psSqrtNewton(psLengthSq3(&v));
}

// lengthOf (here) for hitRespondKind2: sqrt
static inline f32 lengthOfNewton(const sVector4& v) {
    return psSqrtNewton(psLengthSq3(&v));
}

// lengthOf through fastSqrtAssigned
static inline f32 lengthOfAssigned(const sVector4& v) {
    return psSqrtNewton(psLengthSq3(&v));
}

// xyz scaled to length 1
static inline void normalise(sVector4& v) {
    divideByLength(v, lengthOf(v));
}

// normalise (here) for hitRespondKind2: sqrt
static inline void normaliseNewton(sVector4& v) {
    divideByLength(v, lengthOfNewton(v));
}

// normalise through fastSqrtAssigned
static inline void normaliseAssigned(sVector4& v) {
    divideByLength(v, lengthOfAssigned(v));
}

// d.xyz += v.xyz
static inline void addTo(sVector4& d, const sVector4& v) {
    psAddVec3(&d, &d, &v);
}

// the vector without its height
static inline void setFlat(sVector4* flat, const sVector4& v) {
    flat->x = v.x;
    flat->y = 0.0f;
    flat->z = v.z;
    flat->w = v.w;
}

// ---- hit responses ----

static f32 sMaxResponse = 10.0f;            // tunables
static f32 sClearance = 3.0f;

// the length of a vector by fastSqrt over its length squared
static inline f32 lengthOfPair(const sVector4& v) {
    f32 three, half, x;
    x = psLengthSqPair(psLoadPair(&v), v.z);
    half = 0.5f;
    three = 3.0f;
    f32 square;
    f32 estimate;
    if (x <= 1.24726e-37f) {
        return 0.0f;
    }
    estimate = rsqrtEstimate(x);
    square = estimate * estimate;
    estimate = (three - square * x) * (estimate * half);
    return x * (estimate >= 0.0f ? estimate : x);
}

// the vector made shorter by `amount`, to 0 at most
void vectorShorten(sVector4* v, f32 amount) {
    f32 length = lengthOfPair(*v);
    if (length > 0.0f) {
        f32 shorter = length - amount;
        psScaleVec4(v, v, maxByDifference(shorter, 0.0f) / length);
    }
}

// maxSelect with its difference written into the caller's local
static inline f32 maxSelWD(f32 a, f32 b, f32& d) {
    d = a - b;
    return d >= 0.0f ? a : b;
}

// the strength of a hit `depth` deep when it reaches `reach`: nearer is stronger; a mode 1 curve adds a term
// from the contact vector and the normal. The last float is unused (both callers pass 0.0f).
#pragma opt_lifetimes off
f32 hitGetResponse(const sSteerCurve* curve, f32 reach, f32 depth, const sVector4* contact, const sVector4* normal, f32) {
    f32 dF;
    f32 limit = minfIf(reach, curve->mRange);
    f32 response = 1.0f / (0.2f + depth) - 1.0f / (0.2f + limit);
    response /= 2.0f;
    f32 farTerm = limit - depth;
    farTerm = maxSelWD(farTerm, 0.0f, dF) / limit;
    response += farTerm;
    f32 strength = minfIf(response, sMaxResponse);
    f32 factor;
    switch (curve->mMode) {
    case 1: {
        factor = -psDot3(contact, normal);
        f32 head = maxByDifference(factor, 0.0f);
        factor = head * curve->mSlope;
        factor += curve->mBase;
        break;
    }
    case 0:
    default:
        factor = curve->mBase;
        break;
    }
    return strength * factor;
}
#pragma opt_lifetimes reset

// a hit of kind 3 pushes the unit away along the normal
#pragma opt_lifetimes off
void hitRespondKind3(cHitHandler*, sContactEvent* __restrict event, sSteerState* state) {
    f32 dF;
    sVector4 normal = *event->mNormal;
    normalise(normal);
    f32 limit = minfIf(event->mStrength, 20.0f);
    f32 nearTerm = 1.0f / (0.2f + event->mDepth) - 1.0f / (0.2f + limit);
    nearTerm *= 8.0f;
    f32 farTerm = limit - event->mDepth;
    farTerm = maxSelWD(farTerm, 0.0f, dF) / limit;
    farTerm *= 3.5f;        // *=: the term stays the left operand (a literal goes left in *)
    f32 push = nearTerm + farTerm;
    push -= 0.2f;
    push = maxf(push, 0.0f);
    sVector4 scaled = psScale4XyFirst(normal, push);
    scaled.y = 0.0f;
    psAddVec3(&state->mPush, &state->mPush, &scaled);
}
#pragma opt_lifetimes reset

// a hit of kind 2: the other unit is pushed along its own axes, more the more it is hit from the front
void hitRespondKind2(cHitHandler* handler, sContactEvent* __restrict event, sSteerState* state) {
    cPhysicsObject* other = event->mOther;
    f32 sideForce, beside, ahead;
    ahead = psDot3(event->mNormal, &other->mForward);
    beside = psDot3(event->mNormal, &other->mRight);
    sideForce = 0.0f;
    f32 forwardForce;
    if (ahead > 0.0f) {
        f32 radius = other->getReachModel()->mBoundingRadius;
        handler->mpUnit->getReachModel();
        f32 depth = ahead - radius;
        if (depth > 0.0f) {
            sideForce = 20.0f - depth;
        } else {
            sideForce = 20.0f * (1.0f - -depth / radius);
        }
        f32 reach = mathRemapRange(1, __fabsf(beside) - (radius + radius), 0.0f, 5.0f, 1.0f, 0.0f);
        if (reach > 0.0f) {
            state->mFlag = 1;
        }
        int side = (beside < 0.0f) ? -1 : 1;
        sideForce *= reach * side;
        f32 front = mathRemapRange(1, ahead, 0.0f, 10.0f, 1.0f, 0.0f);
        forwardForce = front * (10.0f * mathRemapRange(1, absf(beside), 0.0f, 10.0f, 1.0f, 0.0f));
    } else {
        f32 front = mathRemapRange(1, ahead, 0.0f, -30.0f, 1.0f, 0.0f);
        f32 across = mathRemapRange(1, absf(beside), 0.0f, 10.0f, 1.0f, 0.0f);
        forwardForce = front * (-10.0f * across);
        sVector4 direction = *event->mNormal;
        normaliseNewton(direction);
        f32 facing = -psDot3(event->mPoint, &direction);
        forwardForce *= 0.75f * maxByDifference(facing, 1.0f);
    }
    sVector4 push = psAdd3(psScale4XyFirst(other->mForward, forwardForce), psScale4(other->mRight, sideForce));
    push.y = 0.0f;
    addTo(state->mPush, push);
}

// a hit of any other kind: pushed off along the normal, steered sideways round it
void hitRespondDefault(cHitHandler* __restrict handler, sContactEvent* __restrict event, sSteerState* __restrict state) {
    sHitTuning* tuning = hitGetTuning(handler->mTuningIndex);
    if (tuning) {
        sHitResponse* response = &tuning->mUnit;
        if (event->mOther->isKindOf(&cCharacter::sClass)) {
            response = &tuning->mCharacter;
        } else if (event->mOther->isKindOf(&cWaterVehicle::sClass)) {
            response = &tuning->mWaterVehicle;
        }
        sVector4 normal = *event->mNormal;
        normalise(normal);
        cPhysicsObject* unit = handler->mpUnit;
        f32 headOn = -psDot3(&unit->mForward, &normal);
        headOn += 1.0f;
        headOn *= 0.5f;
        f32 responseResult = hitGetResponse(&response->mPush, event->mStrength, event->mDepth, event->mPoint, &normal, 0.0f);
        f32 push = responseResult * headOn;
        sVector4 pushed = psScale4ZwOwn(normal, push);
        psAddVec3To(&state->mPush, &pushed);
        f32 sideResult = hitGetResponse(&response->mSide, event->mStrength, event->mDepth, event->mPoint, &normal, 0.0f);
        f32 side = sideResult * headOn;
        steerAround(state, &normal, side);
        state->mPush.y = 0.0f;
    }
}

// steers sideways round the obstacle at `direction`, to the side that goes towards the goal
void steerAround(sSteerState* state, const sVector4* direction, f32 amount) {
    sVector4 heading = psAdd3(state->mToGoal, *direction);
    sVector4 side;
    side.x = direction->y * gAxisY.z - direction->z * gAxisY.y;
    side.y = direction->z * gAxisY.x - direction->x * gAxisY.z;
    side.z = direction->x * gAxisY.y - direction->y * gAxisY.x;
    side.w = direction->w;
    f32 sign = (psDot3(&heading, &side) > 0.0f) ? 1.0f : -1.0f;
    sVector4 push = psScale4(side, amount * sign);
    psAddVec3ToPairs(&state->mPush, &push);
}

// a . b, the xy part by pairs
static inline f32 dotXyPairsZ(const sVector4& a, const sVector4& b) {
    f32 az = a.z;
    f32 r = psDotXyAFirst(&a, &b);
    r += az * b.z;
    return r;
}

// how far ahead along `direction` the offset is, and how far across
void steerAheadAcross(const sVector4* offset, const sVector4* direction, f32* ahead, f32* across) {
    if (direction->x == 0.0f && direction->z == 0.0f) {
        *ahead = 3.402823466e+38f;
        *across = 3.402823466e+38f;
    } else {
        sVector4 side;
        side.x = gAxisY.y * direction->z - gAxisY.z * direction->y;
        side.y = gAxisY.z * direction->x - gAxisY.x * direction->z;
        side.z = gAxisY.x * direction->y - gAxisY.y * direction->x;
        side.w = gAxisY.w;
        *ahead = dotXyPairsZ(*offset, *direction);
        *across = dotXyPairsZ(*offset, side);
    }
}

// a character in the way of the unit's course slows it, the closer the slower; false when it is not in the way
bool hitRespondCharacter(cHitHandler* __restrict handler, sContactEvent* event, sSteerState* state) {
    cPhysicsObject* unit = handler->mpUnit;
    sVector4 course = unit->mVec248;
    normaliseNewton(course);
    f32 speed = handler->mpUnit->mSpeed - 0.1f;
    speed = maxByDifference(speed, 0.0f);
    if (speed <= 0.05f) {
        return false;
    }
    sVector4 away = psScale4(*event->mNormal, -1.0f);
    f32 ahead;
    f32 across;
    steerAheadAcross(&away, &course, &ahead, &across);
    f32 radius = handler->mpUnit->getReachModel()->mBoundingRadius;
    ahead -= radius;
    if (ahead > 0.0f && __fabsf(across) < 2.0f + radius) {
        f32 limit = mathRemapRange(1, ahead, 0.0f, 30.0f, 1.0f, 20.0f);
        state->mSpeedLimit = minByDifference(state->mSpeedLimit, limit);
        return true;
    }
    return false;
}

// ---- steering towards a waypoint ----

// the goal's pace: an inline read
static inline f32 goalPace(const cMovementController* controller) { return controller->mGoal.mSpeed; }
// seeks the position: the goal is the flat course to it at the controller's pace, less the velocity
void steerSeek(cMovementController* __restrict controller, const sVector4* target, sSteerState* state) {
    cMovingUnit* unit = controller->mpUnit;
    sVector4 velocity = unit->mVelocity;
    velocity.y = 0.0f;
    sVector4 position = unit->mPosition;
    position.y = target->y;
    sVector4 course = psSub3Pairs(*target, position);
    normaliseAssigned(course);
    f32 speed = controller->mpUnit->mSpeed;
    f32 goalSpeed = goalPace(controller);
    f32 d = (0.5f + speed) - goalSpeed;
    psScaleVec4RzwFirst(&course, &course, d >= 0.0f ? goalSpeed : 0.5f + speed);
    sVector4 goal = psSub3Pairs(course, velocity);
    psCopyVec4(&state->mGoal, &goal);
    state->mGoal.y = 0.0f;
}

// the x, z pair that starts at `pair`
static inline const sFlat& flatAt(const f32* pair) {
    return *reinterpret_cast<const sFlat*>(pair);
}

// follows a path segment: the goal is the way to the segment's end from where the unit will be, the
// way along the segment doubled when the end lies behind
void steerFollowSegment(cMovementController* controller, const sTargetNode* node, sSteerState* state) {
    cMovingUnit* unit = controller->mpUnit;
    sVector4 velocity4 = unit->mVelocity;
    sFlat velocity = {velocity4.x, velocity4.z};
    sVector4 position4 = unit->mPosition;
    sFlat position = {position4.x, position4.z};
    const sFlat& start = flatAt(&node->mPlace.mPos.x);
    const sFlat& segment = flatAt(&node->mPlace.mDir.x);
    sFlat end;
    sFlat offset;
    end = start + segment * node->mPlace.mSpeed;
    offset = end - (position + velocity);
    sFlat direction = {segment.x, segment.z};
    sFlat perp = {-direction.z, direction.x};
    f32 along = offset.x * direction.x + offset.z * direction.z;
    f32 across = offset.x * perp.x + offset.z * perp.z;
    if (along < 0.0f) {
        along *= 2.0f;
    }
    offset = direction * along + perp * across;
    state->mGoal.y = 0.0f;
    state->mGoal.x = offset.x;
    state->mGoal.z = offset.z;
}

// the goal is the flat way from the unit to the segment's end
void steerHeadForSegmentEnd(cMovementController* __restrict controller, const sTargetNode* node, sSteerState* state) {
    cMovingUnit* unit = controller->mpUnit;
    sVector4 velocity4 = unit->mVelocity;
    sFlat velocity = {velocity4.x, velocity4.z};      // unused
    sVector4 position4 = unit->mPosition;
    sFlat position = {position4.x, position4.z};
    const sFlat& start = flatAt(&node->mPlace.mPos.x);
    const sFlat& direction = flatAt(&node->mPlace.mDir.x);
    sFlat end;
    end = start + direction * node->mPlace.mSpeed;
    sFlat goal;
    goal = end - position;
    state->mGoal.x = goal.x;
    state->mGoal.z = goal.z;
    state->mGoal.y = 0.0f;
    state->mGoal.w = 1.0f;
}

// the route ahead: the segment's direction for 30 metres and where the unit faces, as far as its speed up to 0.1 goes
void steerRouteAhead(cMovementController* __restrict controller, const sTargetNode* __restrict node, sSteerState* __restrict state) {
    cMovingUnit* unit = controller->mpUnit;
    sVector4 route(node->mPlace.mDir.x, 0.0f, node->mPlace.mDir.z, 1.0f);
    sVector4 ahead = route;
    psScaleVec4InPlace(&ahead, 30.0f);
    f32 speed = unit->mSpeed;
    sVector4 facing = psScale4PairsZwOwn(unit->mForward, minByDifference(speed, 0.1f));
    psAddVec3To(&ahead, &facing);
    psCopyVec4(&state->mAhead, &ahead);
    state->mAhead.y = 0.0f;
}

// ---- the eight probes around the unit ----

// the direction of one probe: x across, z ahead
struct sProbeDirection {
    sProbeDirection(f32 px, f32 pz) : x(px), z(pz) {}
  f32 x;
  f32 z;
};
static sHitTuning sHitTunings[1];
static bool sHitTuningsReady;
static sProbeDirection sProbeDirections[8] = {
    sProbeDirection(-1.0f, 0.0f),   sProbeDirection(-0.7f, 0.7f), sProbeDirection(0.0f, 1.0f),
    sProbeDirection(0.7f, 0.7f),    sProbeDirection(1.0f, 0.0f),  sProbeDirection(0.7f, -0.7f),
    sProbeDirection(0.0f, -1.0f),   sProbeDirection(-0.7f, -0.7f),
};

// where probe `index` points: the unit's position moved across and ahead by the reach of its model, ahead
// further the faster it goes
sProbePoint steerProbePoint(cMovementController* __restrict controller, s8 index) {
    const sProbeDirection& direction = sProbeDirections[index];
    cMovingUnit* unit = controller->mpUnit;
    f32 speed = unit->mSpeed;
    cNodeHierarchy* resource = unit->mpModel->mpResource;
    f32 length = resource->mMax.z;
    f32 across = 1.0f;
    across += resource->mMax.x;
    f32 ahead = 1.0f;
    if (direction.z >= 0.0f) {
        ahead = mathRemapRange(1, speed, 0.0f, 20.0f, 2.5f, 10.0f);
    }
    sVector4 offset;
    sVector4 side = psScale4XyFirst(controller->mpUnit->mRight, across * direction.x);
    ahead += length;
    sVector4 forward = psScale4PairsZwOwn(controller->mpUnit->mForward, ahead * direction.z);
    psAddVec3KeepW(&offset, &controller->mpUnit->mPosition, &side);
    psAddVec3ToZAgain(&offset, &forward);
    sProbePoint point;
    point.x = offset.x;
    point.z = offset.z;
    return point;
}

// probe i's point: the current probe's own, or a new one (built in the caller's point)
static inline sProbePoint probePointAt(cMovementController* controller, const sSteerState* state, u32 i, const sProbePoint& probe) {
    if ((s8)i == state->mProbeIndex) {
        return probe;
    }
    return steerProbePoint(controller, i);
}

// probes the ground in one direction round the unit and moves on to the next one; the blocked probes push the
// unit away from them. Returns how many are blocked.
int steerProbe(cMovementController* controller, sSteerState* state, int skipPush, int checkDrop, f32) {
    sProbePoint probe = steerProbePoint(controller, state->mProbeIndex);
    sFlat sum;
    f32 level = controller->mpUnit->mPosition.y;
    f32 groundY = level;
    u32 flags = moveProbeTerrainFlags(controller, probe.x, probe.z, controller->getMinSlopeNormalY(), &groundY);
    int blocked = 0;
    if (flags & 0x600) {
        blocked = 1;
    }
    if (!controller->mpUnit->isKindOf(&cWaterVehicle::sClass)) {
        if (flags & 0x100) {
            if (groundY > 0.0f && groundY < level) {
                blocked = 1;
            }
        }
        if (checkDrop) {
            if (groundY > 0.0f && groundY < level - sClearance) {
                blocked = 1;
            }
        }
    }
    if (blocked) {
        state->mProbe[state->mProbeIndex] = 1.0f;
    } else if (controller->mpUnit->isKindOf(&cWaterVehicle::sClass)) {
        f32& weight = state->mProbe[state->mProbeIndex];
        if (weight > 0.0f) {
            weight -= 0.1f;
        }
    } else {
        state->mProbe[state->mProbeIndex] = 0.0f;
    }
    blocked = 0;
    f32 speed = controller->mpUnit->mSpeed;
    sum.x = 0.0f;
    sum.z = 0.0f;
    sFlat position;
    position.set(controller->mpUnit->mPosition.x, controller->mpUnit->mPosition.z);
    f32 reach = mathRemapRange(1, speed, 0.0f, 20.0f, 2.0f, 10.0f);
    for (u32 i = 0; i < 8; i++) {
        f32 weight = state->mProbe[i];
        if (weight > 0.0f) {
            sProbePoint point = probePointAt(controller, state, i, probe);
            sFlat away;
            away = position - point;
            f32 lengthSq = away.x * away.x + away.z * away.z;
            f32 length = psSqrtNewton(lengthSq);
            if (length > 1e-6f) {
                f32 scale = 1.0f / length;
                away.x *= scale;
                away.z *= scale;
            } else {
                away.z = 0.0f;
                away.x = 0.0f;
            }
            away.x *= weight;
            away.z *= weight;
            sum.x += away.x;
            sum.z += away.z;
            blocked++;
        }
    }
    if (skipPush == 0 && blocked != 0) {
        psScaleVec4(&state->mPush, &state->mPush, 0.5f);
        sum.x *= reach / (f32)blocked;
        sum.z *= reach / (f32)blocked;
        state->mPush.x += sum.x;
        state->mPush.z += sum.z;
    }
    state->mProbeIndex = (state->mProbeIndex + 1) % 8u;
    return blocked;
}

// ---- the tuning table ----

// the tuning entry of a handler (only entry 0 exists); the table is filled when it is first asked for
sHitTuning* hitGetTuning(int index) {
    if (!sHitTuningsReady) {
        hitInitTunings();
    }
    if (index > -1 && index < 1) {
        return &sHitTunings[index];
    }
    return 0;
}

// fills the tuning table
void hitInitTunings() {
    sHitTuning& tuning = sHitTunings[0];
    tuning.mUnit.mPush.set(25.0f, 1.5f, 1, 0.15384616f);
    tuning.mUnit.mSide.set(25.0f, 1.5f, 1, 0.11538462f);
    tuning.mCharacter.mPush.set(15.0f, 0.0f, 0, 0.0f);
    tuning.mCharacter.mSide.set(15.0f, 0.0f, 0, 0.0f);
    tuning.mWaterVehicle.mPush.set(25.0f, 3.0f, 1, 0.11538462f);
    tuning.mWaterVehicle.mSide.set(25.0f, 1.5f, 1, 0.11538462f);
    sHitTuningsReady = true;
}

// empty
extern "C" void steerDebugDrawPushes(sSteerState*) {
}
