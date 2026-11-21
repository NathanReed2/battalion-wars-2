// Terrain height, ground probe and picking queries.
#include "game/net/mp_wrappers.h"
#include "game/kuju_ps.h"
#include "game/scalar_ops.h"
#include "game/sProbeQuery.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cNetConnectionManager.h"
#include "game/net/cGame.h"
#include "game/net/cControllerWatcher.h"
#include "game/net/cSaveData.h"
#include "game/cProfileCounterManager.h"
#include "game/cProfileCounter.h"
#include "game/net/net_calls.h"
#include "game/net/netheap.h"
#include "game/net/cNetLobbyLink.h"
#include "game/net/cNetSlotVacateMessageBase.h"
#include "game/net/cNetSlotOccupantMessageBase.h"
#include "game/net/cNetSlotRequestMessageBase.h"
#include "game/net/cNetSkillMessageBase.h"
#include "game/net/cNetSkirmishScoreMessageBase.h"
#include "game/net/cNetMissionCompleteMessageBase.h"
#include "game/net/cNetDestroyableKillMessageBase.h"
#include "game/net/cNetPickupRemoveMessageBase.h"
#include "game/net/cNetPickupDropMessageBase.h"
#include "game/net/cNetScatterShotMessageBase.h"
#include "game/net/cNetProjectileShotMessageBase.h"
#include "game/net/cNetDamageMessageBase.h"
#include "game/net/cNetBuildingStateMessageBase.h"
#include "game/net/cNetAirVehicleStateMessageBase.h"
#include "game/net/cNetCharacterStateMessageBase.h"
#include "game/net/cNetPathingMessageBase.h"
#include "game/net/cNetAirVehicleMotionMessageBase.h"
#include "game/net/cNetMotionMessageBase.h"
#include "game/net/cNetCoopMarkerAnswerMessageBase.h"
#include "game/net/cNetCoopMarkerPositionMessageBase.h"
#include "game/net/cNetCoopMarkerPlaceMessageBase.h"
#include "game/net/cNetCoopMarkerClearMessageBase.h"
#include "game/net/cNetThrowUnitMessageBase.h"
#include "game/net/cNetCutsceneSkipMessageBase.h"
#include "game/net/cNetCarrierReviveMessage.h"
#include "game/net/cNetLocalControlGrantMessage.h"
#include "game/net/cNetLocalControlRequestMessage.h"
#include "game/net/cNetUnitReviveMessage.h"
#include "game/net/cNetUnitDeactivateMessage.h"
#include "game/net/cNetUnitSpawnMessage.h"
#include "game/net/cNetKillBonusMessage.h"
#include "game/net/cNetLobbyLeaveMessage.h"
#include "game/net/cNetLobbyPlayerInfoMessage.h"
#include "game/net/cNetLobbyEventMessage.h"
#include "game/net/cNetLobbyStateMessage.h"
#include "game/net/cNetVariableNumberMessage.h"
#include "game/net/cNetVariableBoolMessage.h"
#include "game/net/cNetTimerSyncMessage.h"
#include "game/net/cNetInstallationArmyMessage.h"
#include "game/net/cNetCoopMarkerAnswerMessage.h"
#include "game/net/cNetCoopMarkerPositionMessage.h"
#include "game/net/cNetCoopMarkerPlaceMessage.h"
#include "game/net/cNetCoopMarkerClearMessage.h"
#include "game/net/cNetThrowUnitMessage.h"
#include "game/net/cNetCutsceneSkipMessage.h"
#include "game/net/cNetSlotVacateMessage.h"
#include "game/net/cNetSlotOccupantMessage.h"
#include "game/net/cNetSlotRequestMessage.h"
#include "game/net/cNetSkillMessage.h"
#include "game/net/cNetSkirmishScoreMessage.h"
#include "game/net/cNetMissionCompleteMessage.h"
#include "game/net/cNetDestroyableKillMessage.h"
#include "game/net/cNetPickupRemoveMessage.h"
#include "game/net/cNetPickupDropMessage.h"
#include "game/net/cNetScatterShotMessage.h"
#include "game/net/cNetProjectileShotMessage.h"
#include "game/net/cNetDamageMessage.h"
#include "game/net/cNetPathingMessage.h"
#include "game/net/cNetAirVehicleMotionMessage.h"
#include "game/net/cNetMotionMessage.h"
#include "game/net/cNetObjectMessage.h"
#include "game/net/cLoadProgressScope.h"
#include "game/engine_unit_calls.h"
#include "game/net/cLoadingScreen.h"
#include "game/cFontTable.h"
#include "game/net/cNetDamageBatchMessage.h"
#include "game/net/cNetUnitKilledMessage.h"
#include "game/net/cNetPlayerUnitMessage.h"
#include "game/net/cNetSurfaceVehicleStateMessage.h"
#include "game/net/cNetBuildingStateMessage.h"
#include "game/net/cNetAirVehicleStateMessage.h"
#include "game/net/cNetMessage.h"
#include "game/net/cNetWaterVehicleStateMessage.h"
#include "game/net/cNetGroundVehicleStateMessage.h"
#include "game/net/cNetCharacterStateMessage.h"
#include "game/cMemTag.h"
#include "game/net/settings_calls.h"
#include "game/collision_tests.h"
#include "game/net/cControlBindingList.h"
#include "game/net/cPlayerInput.h"
#include "game/net/cMissionData.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cLevelSettingsView.h"
#include "game/net/sTreeNode.h"
#include "game/cDestroyableObject.h"
#include "game/sDestroyBase.h"
#include "game/net/sProbe.h"
#include "game/cUnit.h"
#include "game/cWaterVehicle.h"
#include "game/cAirVehicle.h"
#include "game/cGroundVehicle.h"
#include "game/cCharacter.h"
#include "game/net/cNetObject.h"
#include "game/cReflect.h"
#include "game/gamefile_calls.h"
#include "game/cStreamPlayer.h"
#include "game/gameLoop_calls.h"
#include "game/msl_math_calls.h"
#include "game/engine_core_calls.h"
#include "game/net/gcnConsoleReset.h"
#include "game/cStreamPlayer.h"
#include "game/cCheatCodeReaderBase.h"

// ---- terrain height and picking queries ----

static inline f32 heightOf(const cProbeHit& hit) {
    return hit.isHit() ? hit.mPosition.y : -1.0f;
}

f32 getTerrainHeight(cProbeHit* hit, f32 x, f32 z) {
    f32 xz[2];
    xz[0] = x;
    xz[1] = z;
    if (hit) {
        worldProbeTerrainAt(gWorld, xz, hit);
        return heightOf(*hit);
    }
    cProbeHit local(1);
    worldProbeTerrainAt(gWorld, xz, &local);
    return heightOf(local);
}

struct sQueryHit {
  u8 pad_00[0x20];
  cWorldObject* mpObject;
};

f32 cGroundProbe::trace(cWorldObject* skip) {
    f32 xz[2];
    xz[0] = mStart.x;
    xz[1] = mStart.z;
    worldProbeTerrainAt(gWorld, xz, &mHit);
    mEnd.y = -1.0f;
    mObjectId = gNoObject[0];
    if (mHit.isHit()) {
        mEnd.y = castRay(skip, 0.0f);
        if (mEnd.y > mHit.mPosition.y) {
            psCopyVec4(&mStart, &mEnd);
            if (mpOwner) {
                psCopyVec4(&mAim, &mpOwner->mNormal);
            } else {
                psCopyVec4(&mAim, &gAxisY);
            }
        } else {
            psCopyVec4(&mStart, &mHit.mPosition);
            if (mHit.mFlags & 2) {
                psCopyVec4(&mAim, &mHit.mNormal);
            } else {
                psCopyVec4(&mAim, &gAxisY);
            }
        }
    } else {
        mStart.x = xz[0];
        mStart.y = -1.0f;
        mStart.z = xz[1];
        psCopyVec4(&mAim, &gAxisY);
    }
    return mStart.y;
}

// world query callback, keeps the nearest body the ray hits
static bool probeCallback(void* hitPtr, void* user) {
    sQueryHit* hit = (sQueryHit*)hitPtr;
    sProbeQuery* query = (sProbeQuery*)user;
    cWorldObject* entity = hit->mpObject;
    if (entity->mFlags & 0x100000) {
        return false;
    }
    if (entity != query->mpSkip) {
        if (query->mpResult->mFlag && entity->isKindOf(&cDestroyableObject::sClass)) {
            u32 flags = static_cast<cDestroyableObject*>(entity)->mpShape->CollideType;
            if ((flags & 0x800008) != 0x800008) {
                return true;
            }
        }
        f32 distance = entity->getBody()->rayDistance(query);
        if (distance > query->mDistance) {
            query->mpResult->mObjectId.mValue = entity->mId;
            query->mpResult->mpOwner = reinterpret_cast<sProbeOwner*>(gContactHitNode);   // the node is the owner (its matrix row 1 is the normal)
            if (entity->getMaterial()) {
                query->mpResult->mSurface = entity->getMaterial()->getSurface();
            } else {
                query->mpResult->mSurface = 0;
            }
            query->mDistance = distance;
        }
    }
    return true;
}

// height of the nearest body below the probe; also records its id, owner, surface and colour
f32 cGroundProbe::castRay(cWorldObject* skip, f32 radius) {
    f32 xz[2];
    xz[0] = mStart.x;
    xz[1] = mStart.z;
    psCopyVec4(&mEnd, &mStart);
    sProbeQuery query;
    query.mpResult = (sProbeResult*)&mEnd;   // the members from mEnd on are laid out as sProbeResult
    query.mpSkip = skip;
    query.mDistance = -1.0f;
    if (skip) {
        query.mRadius = mScale + skip->mPosition.y;
    } else {
        query.mRadius = radius;
    }
    worldQueryTrees(gWorld, xz, 8, probeCallback, &query, 2);
    if (query.mDistance) {
        sProbeResult* result = query.mpResult;
        if (result && (s32)result->mObjectId.mValue != gNoObject[0]) {
            cWorldObject* object = static_cast<cWorldObject*>(cReflectionManager::get().findObject(result->mObjectId));
            cWorldObject* found = object ? object : 0;   // null-checked conversion of the lookup result
            if (found && found != skip && found->isKindOf(&cDestroyableObject::sClass)) {
                const u8* colour = found->getBody()->getColour();
                mHit.mColour[0] = colour[0];
                mHit.mColour[1] = colour[1];
                mHit.mColour[2] = colour[2];
                mHit.mColour[3] = colour[3];
            }
        }
    }
    return query.mDistance;
}

static bool pickCallback(void* hitPtr, void* user) {
    sQueryHit* hit = (sQueryHit*)hitPtr;
    cWorldObject* object = hit->mpObject;
    if (object->isKindOf(&cDestroyableObject::sClass)) {
        cDestroyableObject* entity = static_cast<cDestroyableObject*>(object);
        if (entity->mPickFlags & 1) {
            *(cDestroyableObject**)user = entity;
            return false;
        }
    }
    return true;
}

cDestroyableObject* pickEntity(void* query) {
    cDestroyableObject* found = 0;
    worldQueryTrees(gWorld, query, 8, pickCallback, &found, 2);
    return found;
}

// ---- score board events ----

// cObject's default (other classes' tables share the body)
sProbeMaterial* cObject::getMaterial() {
    return 0;
}

extern "C" int getBody__7cObjectFv() {
    return 0;
}
