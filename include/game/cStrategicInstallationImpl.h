// The game-time getters, cStrategicInstallation::reviveUnit and other small functions of
// cStrategicInstallation.cpp.
#ifndef GAME_CSTRATEGICINSTALLATIONIMPL_H
#define GAME_CSTRATEGICINSTALLATIONIMPL_H

extern f32 gGameTime;                // game time (seconds)

extern "C" {
u32 unitFindDeadOfArmyMany(int army, u8 type, int, cUnit** units, u32 count);
void resetState__21cAirVehicleControllerFv(cUnitSensor* sensor);
}

// the larger of two values, by their difference (as cCameraFade)
static inline f32 Max(f32 a, f32 b) {
    return (a - b) >= 0.0f ? a : b;
}

extern "C" f32 gameGetTimeSeconds() {
    return gGameTime;
}

extern "C" f32 gameGetTime() {
    return gGameTime;
}

bool cStrategicInstallation::reviveUnit(cUnit* unit, const sReviveSpot* spot, u32 count, cUnit** units) {
    cUnit* revived[10] = {0};
    int revivedCount = 0;
    f32 now = gameGetTime();
    if (!gGame.mIsNetworkGame || !unit->mRemote) {
        if (!unit) {
            return false;
        }
        if (!unit->mRevivable) {
            return false;
        }
        if (mResourceTotal > 0.0f && (f32)unit->getInfo()->mReviveCost > mResourcesLeft) {
            return false;
        }
        if (now < mReadyTime) {
            return false;
        }
        if (unit->isKindOf(&cUnitCarrier::sClass)) {
            revivedCount = static_cast<cUnitCarrier*>(unit)->getSeatCount();
            if (unitFindDeadOfArmyMany(unit->mOwnerArmy, 0x18, 1, revived, revivedCount) < revivedCount) {
                return false;
            }
        }
    } else {
        revivedCount = count;
        for (u32 i = 0; i < count; i++) {
            revived[i] = units[i];
        }
    }
    sReviveSpot where;
    if (mSpawnZone) {
        if (spot) {
            psCopyVec4(&where, spot);
        } else {
            zoneRandomPoint(mSpawnZone, &where.mPosition);
            cAnimatedModel* model = unit->getModel();
            if (!unit->findFreePlace(&where.mPosition, 2.0f * model->mBoundingRadius, 1, 1)) {
                return false;
            }
        }
        f32 facingZ = mSpawnZone->mMatrix.m[2][2];
        f32 facingX = mSpawnZone->mMatrix.m[2][0];
        unit->teleport(unit, &where.mPosition, (f32)atan2(facingX, facingZ), 1);
    } else {
        mReadyTime = 10.0f + now;
        return false;
    }
    if (gGame.mIsNetworkGame && !unit->mRemote) {
        gGame.mpSession->mpMessages->sendUnitSpawnAt(reinterpret_cast<cNetObject*>(unit), reinterpret_cast<const sNetVec4*>(&where),
                                                     reinterpret_cast<cNetObject*>(this), revivedCount, reinterpret_cast<cNetObject**>(revived));
    }
    if (unit->getMoveController()) {
        unit->getMoveController()->stop();
    }
    int muster = installationPickMusterPoint(this, unit);
    unit->mStartWaypoint = muster == -1 ? 0 : mMusterPoint[muster];
    printf("cStrategicInstallation::reviveUnit() - reviving unit\n");
    cUnitRevivedMessage message;
    message.dispatch(&static_cast<cMsgQueue&>(*unit));
    for (int i = 0; i < revivedCount; i++) {
        cUnit* revivedUnit = revived[i];
        if (revivedUnit) {
            revivedUnit->revive(0);
            revivedUnit->boardCarrier(unit, -1);
        }
    }
    if (revivedCount > 0) {
        cOrder* action = unit->createDefaultOrder(1);
        cActionStack* actions = unitGetActions(unit);
        actionStackPopAll(actions, actions);
        actionStackPushAction(unitGetActions(unit), action);
        if (unit->isKindOf(&cAirVehicle::sClass)) {
            resetState__21cAirVehicleControllerFv(unit->getMoveController());
        }
    }
    if (muster != -1) {
        installationAddMusterUnit(this, unit, muster);
    }
    f32 cost = (f32)unit->getInfo()->mReviveCost;
    mResourcesLeft = maxByDifference(mResourcesLeft - cost, 0.0f);
    mReadyTime = now + mTimeBetweenRespawns;
    return true;
}

// cUnit's default createDefaultOrder (also cVehicle's, cUnitCarrier's and cBuildingImp's)
extern "C" cOrder* createDefaultOrder__5cUnitFi(cUnit*, int) {
    return 0;
}

cUnitBase* cMorphingBuilding::getInfo() {
    return mBase;
}

#endif
