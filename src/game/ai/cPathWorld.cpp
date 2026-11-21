// The path world (cPathWorld): the zone set, the path graph and the search, the path file (.pf2) and the object blocking.
#include "game/cAnimatedModel.h"        // before script_calls.h, whose partial cAnimatedModel yields to it
#include "game/cObject.h"
#include "game/pathTileGrid.h"
#include "game/net/cPathWorld.h"
#include "game/net/cGame.h"
#include "game/gNoObject.h"
#include "game/cMovementController.h"
#include "game/cPhysicsObject.h"
#include "game/msgQueue.h"
#include "game/cWorldObject.h"
#include "game/cScriptManager.h"
#include "game/cUnit.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cPathRequestQueue.h"
#include "game/net/placement_new.h"
#include "game/cPathWorldQuery.h"
#include "game/sControlOrder.h"
#include "game/cDestroyableObject.h"
#include "game/sDestroyBase.h"
#include "game/cProbeHit.h"
#include "game/cGroundProbe.h"
#include "game/cWorld.h"
#include "game/fastSqrt.h"
#include "game/kuju_ps.h"
#include "game/script_calls.h"
#include "MSL/cmath"
#include "game/cXmlReader.h"
#include "game/cGUIListBoxLine.h"
#include "game/cWaypoint.h"
#include "game/cPathObjectPoolEntry.h"
#include "game/cPathObjectPool.h"
#include "game/sNodeTagQuery.h"
#include "game/cPathSearchNode.h"
#include "game/cLog.h"
#include "game/cFilePath.h"
#include "game/cFxString8Buf.h"
#include "game/cMapZone.h"
#include "game/cCoastZone.h"
#include "game/cNogoHintZone.h"
#include "game/cZonePoolEntry.h"
#include "game/cSceneryCluster.h"
#include "game/sSceneryPiece.h"
#include "game/cGrowPoolLists.h"
#include "game/cGridBlockerPoolEntry.h"
#include "game/cGridBlockerPool.h"
#include "game/cSceneryClusterPoolEntry.h"
#include "game/cCapturePoint.h"
#include "game/cCapturePointBase.h"
#include "game/collision_tests.h"
#include "game/sSegment.h"
#include "game/sCapsule.h"
#include "game/zoneProjection.h"
#include "game/sSphere.h"
#include "game/sHeapArena.h"
#include "game/sTileMarker.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "game/pathSearchShared.h"
#include "game/pathTileCostCache.h"
#include "game/cPathSearch.h"
#include "game/fxString.h"

extern int gPathSearchBudget;
// the zone set, the path graph (its 500 points and links) and the search, then the order owner
cPathWorld::cPathWorld() {
    mPathSearch.mState = 0;
    mPathSearch.mSearchesPerFrame = 2;
    mPathSearch.mStepsPerSearch = 0x1E;
    cPathRequestQueue* owner = new cPathRequestQueue;
    mPathGraph.mpRequestQueue = owner;
    pathTileCostCacheInit(owner);
}

extern "C" void pathWorldResetSearchState(cPathWorld* world) {
    world->mPathSearch.mState = 0;
}

// state 2 of the search (running) lets the owner start the next waiting order
// the state switch has an empty case 3 (the compare tree's pivot at 2), and the owner is read again for the move to list B
extern "C" void pathfindingUpdate(cPathWorld* world) {
    switch (world->mPathSearch.mState) {
    case 0:
        gGradientGentleRadians = 0.017453292f * gLevelSettings->mGradientGentle;
        gGradientMediumRadians = 0.017453292f * gLevelSettings->mGradientMedium;
        gSteepGradientAngle = 0.017453292f * gLevelSettings->mGradientSteep;
        if (pathWorldReadFile(world)) {
            world->mPathSearch.mState = 2;
        } else {
            gActiveLog->print("PF2 File loading failed! AI will be unable to move");
            tileGridClear(&world->mZones);
            pathGraphClear(&world->mPathGraph);
            world->mPathSearch.mState = 3;
        }
        break;
    case 1:
        tileGridFill(&world->mZones);
        pathGraphBuild(&world->mPathGraph);
        pathWorldWriteFile(world);
        world->mPathSearch.mState = 2;
        break;
    case 2: {
        cPathRequestQueue* owner = world->mPathGraph.mpRequestQueue;
        sControlOrder* order = owner->mpCurrent ? &owner->mpCurrent->mOrder : 0;
        if (!order) {
            order = orderOwnerTakeNextWaiting(owner);
        }
        if (order) {
            order->mKind = 1;
            if (pathSearchStartOrRun(&world->mPathSearch, order, gPathSearchBudget)) {
                order->mKind = 2;
                orderOwnerMoveCurrentToListB(world->mPathGraph.mpRequestQueue);
            }
        }
        break;
    }
    case 3:
        break;
    }
}

// the extension of the path-finding file
const char kPf2Extension[] = ".pf2";

// the file name is the mission's without its extension and with ".pf2" behind it
extern "C" int pathWorldReadFile(cPathWorld* world) {
    cXmlFileStream stream;
    char name[0x104];
    cFxString8 mission(*static_cast<cFxString8*>(levelGetFile(gGame.mpMissionInfo)));
    mission.assign(fxString8Substring(reinterpret_cast<const cFxString8Buf&>(mission), 0, mission.length() - 4));
    mission.copyTo(name, 0xFF);
    strcat(name, kPf2Extension);
    cFilePath file(name);
    if (streamOpenFile(&stream, file, 1, 0, 0, 0x1000, 0x1000)) {
        bool failed = false;
        u32 fromStream = streamReadU32(&stream, &failed);
        if (failed) {
            stream.close();
            return 0;
        }
        if (!tileGridReadFromStream(&world->mZones, &stream, fromStream)) {
            stream.close();
            return 0;
        }
        if (!pathGraphReadOrBuild(&world->mPathGraph, &stream, fromStream)) {
            stream.close();
            return 0;
        }
        return 1;
    }
    return 0;
}

// as pathWorldReadFile: the name buffer is 0x104 bytes
extern "C" void pathWorldWriteFile(cPathWorld* world) {
    char name[0x104];
    cFxString8 mission(*static_cast<cFxString8*>(levelGetFile(gGame.mpMissionInfo)));
    mission.assign(fxString8Substring(reinterpret_cast<const cFxString8Buf&>(mission), 0, mission.length() - 4));
    mission.copyTo(name, 0xFF);
    strcat(name, kPf2Extension);
    cFilePath file(name);
    cXmlFileStream stream;
    if ((u32)streamOpenFile(&stream, file, 0x1A, 0, 0, 0x1000, 0x1000) == 1) {
        streamWriteU32(&stream, 1);
        tileGridWriteToStream(&world->mZones, &stream);
        pathGraphWriteToStream(&world->mPathGraph, &stream);
    }
    stream.close();
}

extern "C" sControlOrder* pathWorldRequestOrder(cPathWorld* world, cPathWorldQuery* query, int arg) {
    return orderOwnerCreateOrder(world->mPathGraph.mpRequestQueue, query, arg);
}

extern "C" void pathWorldReleaseOrder(cPathWorld* world, sControlOrder* order) {
    orderOwnerReleaseOrder(world->mPathGraph.mpRequestQueue, order);
    pathSearchForgetOrder(&world->mPathSearch, order);
}

extern const u16 kTileNogoZoneMasks[4];
extern const u16 kTileMissionBoundaryMasks[4];

extern "C" int pathWorldTestTileFlag2(cPathWorld* world, const sVector4* position) {
    if (world->mPathSearch.mState != 2) {
        return 0;
    }
    sTileRef tile;
    tile = tileGridGetTileAtPosition(&world->mZones, position);
    if (tile.mpTile) {
        return (static_cast<sTileGridCell*>(tile.mpTile)->mRouteFlags & kTileNogoZoneMasks[tile.mSubTile]) != 0;
    }
    return 1;
}

extern "C" int pathWorldTestTileFlag4(cPathWorld* world, const sVector4* position) {
    if (world->mPathSearch.mState != 2) {
        return 1;
    }
    sTileRef tile;
    tile = tileGridGetTileAtPosition(&world->mZones, position);
    if (tile.mpTile) {
        return (static_cast<sTileGridCell*>(tile.mpTile)->mOccupancyFlags & kTileMissionBoundaryMasks[tile.mSubTile]) != 0;
    }
    return 0;
}

// the water test
extern "C" int pathWorldProbeGround(cPathWorld* world, int* out38, int* out3C, sTileRef* out50, u32* out58, cPathWorldQuery* query,
                           const sVector4* position, int arg) {
    bool near;
    sPathGraphEdge* edge = pathGraphFindEdgeNearForQuery(&world->mPathGraph, 0.0f, position, query);
    *out58 = (u32)edge;
    int result = 0;
    sTileRef tile;
    sTileRef found = pathGridGetTileAtPosition(&world->mZones, position);
    tile.mpTile = found.mpTile;
    tile.mSubTile = found.mSubTile;
    if (arg) {
        sTileRef none;
        none.mpTile = 0;
        none.mSubTile = 0;
        tile = none;
    }
    int work = 0;
    near = false;
    if (valueOf(tile.mpTile)) {
        sTileRef copy = tile;
        if (tileGridGetCostUnderQuery(gTileGrid, &copy, query, &work) < 3.402823466e+38f) {
            near = true;
        }
    }
    if (near) {
        *out50 = tile;
    }
    if (edge) {
        *out38 = edge->mKind;
        int a = edge->mpEnds[0]->mKind;
        int b = edge->mpEnds[1]->mKind;
        *out3C = a < b ? a : b;
        result = 1;
    } else if (valueOf(tile.mpTile)) {
        u32 bits = tile.mSubTile;
        u16 flags = static_cast<sTileGridCell*>(tile.mpTile)->mSurfaceFlags;
        int layer;
        if (flags & kTileWaterMasks[tile.mSubTile]) {
            layer = 4;
        } else {
            layer = (flags >> kTileLayerShifts[tile.mSubTile]) & 3;
        }
        *out38 = layer;
        flags = static_cast<sTileGridCell*>(tile.mpTile)->mSurfaceFlags;
        int water;
        if (flags & kTileWaterMasks[(u16)bits]) {
            water = (flags >> kTileLayerShifts[(u16)bits]) & 3;
        } else {
            water = 0;
        }
        *out3C = water;
        result = 1;
    } else {
        *out38 = 0;
        *out3C = 2;
    }
    return result;
}

extern "C" void pathWorldResetObjectBlocking(cPathWorld* world, cReflect* object) {
    pathGraphMarkDestroyableObject(&world->mPathGraph, object);
    tileGridVisitWorldObject(&world->mZones, object);
}

// the two destructors' copies, after the last function
#include "game/cPathWorldInl.h"
