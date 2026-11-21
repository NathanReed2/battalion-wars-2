// A strategic installation (factory, barracks, airbase, port, headquarters, mobile base): its buildings, the army that
// owns it, the revival of units at its spawn zone and the muster points the revived units walk to.
#ifndef GAME_CSTRATEGICINSTALLATION_H
#define GAME_CSTRATEGICINSTALLATION_H

#include "game/cWorldObject.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"
#include "game/cPoolVisitor.h"
#include "game/sVector4.h"

class cUnit;
class cMapZone;
class cWaypoint;
class cObjectiveMarker;
class cCapturePoint;
class cBuilding;
class cMorphingBuilding;
class cTequilaEffect;
class cSprite;
class cOrder;
struct sReviveSpot;

// eSIType (the reflected enum of mType)
enum eSIType {
    FACTORY,
    BARRACKS,
    AIRBASE,
    PORT,
    HEADQUARTERS,
    MOBILE_LAND_BASE,
    MOBILE_SEA_BASE
};

class cStrategicInstallation;

// Finds the nearest installation of a unit's army that can revive it: handed to every
// element of the installation list
class cNearestInstallationVisitor : public cPoolVisitor {
public:
    cNearestInstallationVisitor(cUnit* unit, sVector4* position);
    virtual void visit(void* part);             // part is an installation
    int canRevive(cStrategicInstallation* installation);

  cStrategicInstallation* mpNearest;
  f32 mNearestDistanceSq;
  cUnit* mpUnit;
  sVector4 mPosition;
};

// A strategic installation is a cWorldObject.
class cStrategicInstallation : public cWorldObject {
public:
    REFLECT_DECLARE(cStrategicInstallation)
    static cTypeList sBaseTypes;

    cStrategicInstallation();
    virtual ~cStrategicInstallation();
    virtual void onLevelLoaded();                      // joins the installation list, links the chain, copies mMusterPoint to the current muster points and steps them with waypointChooseNext
    virtual int isRadarFlashing();                       // flag 0x40 of the object, else mCapturePoint's isRadarFlashing
    virtual int onUpdate();                       // the resources and the machine gun nests' respawn

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

    bool reviveUnit(cUnit* unit, const sReviveSpot* spot, u32 count, cUnit** units);   // spot is null on the machine that decides; count and units come from the network on the others

    // The record of a unit mustered at one of the muster points (installationAddMusterUnit fills the first free one).
    struct sMusterUnit {
        cUnit* mUnit;
        cOrder* mpAction;                 // the unit's bottom action when it was mustered (actionStackFindBottomAction)
        u8 mMusterIndex;                        // the muster point index
        u8 pad_9[3];
    };

  cStrategicInstallation* mInstallationChain;
  cMapZone* mSpawnZone;            // where revived units appear (zoneRandomPoint picks the point)
  cObjectiveMarker* mObjectiveMarker;
  cCapturePoint* mCapturePoint;
  cBuilding* mResourcesObject;     // its health follows mResourcesLeft
  f32 mResourcesLeft;              // set from mResourceTotal by onLevelLoaded; reviveUnit subtracts the unit's mReviveCost
  f32 mResourceTotal;              // above 0 the revive cost is checked against mResourcesLeft
    f32 mDefensiveRadius;            // 100.0f
    s32 mOwner;                      // the owning army; -1
    s32 mType;                       // eSIType; 1
    u8 mResourcesUsedUp;             // set once mResourcesLeft reaches 0 (onUpdate tells the HUDs, event 2)
    u8 mTypeSlot;                    // onLevelLoaded stores the result of addTypeSlot
    u8 pad_AE[2];
    f32 mMGNestRespawnTime;
    f32 mRespawnTime[9];             // per building of mBuildings: the game time a dead machine gun nest respawns (0: none set)
    s32 mRespawnGunsOnTime;          // eBoolean; 1
    f32 mTimeBetweenRespawns;        // seconds between two revivals
    f32 mReadyTime;                  // game time of the next revival
    f32 mMultiFacilityReviveTimeMultiplier;   // 1.0f
    union {
        cMorphingBuilding* mBuildings[9];     // the main building, then the eight nests
        struct {
            cMorphingBuilding* mMainBuilding;
            cMorphingBuilding* mMachineGunNest1;
            cMorphingBuilding* mMachineGunNest2;
            cMorphingBuilding* mMachineGunNest3;
            cMorphingBuilding* mMachineGunNest4;
            cMorphingBuilding* mMachineGunNest5;
  cMorphingBuilding* mMachineGunNest6;
  cMorphingBuilding* mMachineGunNest7;
  cMorphingBuilding* mMachineGunNest8;
        };
    };
    union {
  cTequilaEffect* mEffects[7];         // by army: the objective marker's effect for the owner
        struct {
  cTequilaEffect* mEffectWF;
  cTequilaEffect* mEffectXY;
  cTequilaEffect* mEffectTT;
  cTequilaEffect* mEffectSE;
  cTequilaEffect* mEffectUW;
  cTequilaEffect* mEffectNeutral;
  cTequilaEffect* mEffectAG;
        };
    };
    union {
  cWaypoint* mMusterPoint[4];          // installationPickMusterPoint picks the least-mustered one (round robin)
        struct {
  cWaypoint* mMusterPoint1;
  cWaypoint* mMusterPoint2;
  cWaypoint* mMusterPoint3;
  cWaypoint* mMusterPoint4;
        };
    };
    union {
  f32 mMusterRadius[4];
        struct {
  f32 mMusterRadius1;
  f32 mMusterRadius2;
  f32 mMusterRadius3;
  f32 mMusterRadius4;
        };
    };
  s32 mMusterRoundRobin;          // 3 at the constructor; installationPickMusterPoint steps it as (i + 1) & 3
  cWaypoint* mCurrentMusterPoint[4];   // set from mMusterPoint by onLevelLoaded, stepped with waypointChooseNext; installationPickMusterPoint queries around it with mMusterRadius
  sMusterUnit mMusterUnits[8];    // installationAddMusterUnit fills the first free one
    s32 mMusterCount;               // installationPickMusterPoint clears it, installationMusterQueryCallback counts into it
};

extern "C" {
void installationLinkMainBuildings(cStrategicInstallation* installation);
void installationSetOwner(cStrategicInstallation* installation, int army, int notify);      // SetInstallationOwner
void installationSetArmy(cStrategicInstallation* installation, int army, int notify);
void installationAddMusterUnit(cStrategicInstallation* installation, cUnit* unit, int muster);
bool installationHasMusterUnit(cStrategicInstallation* installation, cUnit* unit);
int installationCountMusterUnits(cStrategicInstallation* installation, int muster);
int installationPickMusterPoint(cStrategicInstallation* installation, cUnit* unit);
cStrategicInstallation* installationFindNearest(cUnit* unit, sVector4* position);
int installationCanRevive(cStrategicInstallation* installation, cUnit* unit);
void installationNotifyHuds(cStrategicInstallation* installation, int event);
cSprite* installationGetMainBuildingSprite(cStrategicInstallation* installation);
cSprite* installationGetTypeIcon(cStrategicInstallation* installation);
}

extern "C" cStrategicInstallation* __dt__22cStrategicInstallationFv(cStrategicInstallation* self, int deleteFlag);    // the destructor with its delete flag

#endif
