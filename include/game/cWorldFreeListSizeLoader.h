// Reflected class (cLevelSettings).
#ifndef GAME_CWORLDFREELISTSIZELOADER_H
#define GAME_CWORLDFREELISTSIZELOADER_H

#include "game/cEntity.h"

class cTypeList;
struct cObjectCreateArgs;

// The sizes the world is built with: the data part of the loader (the cWorld constructor
// takes it).
struct sWorldFreeListSizes {
    sWorldFreeListSizes();

  u32 mObjectBytes;                // object count times 0x11A0
  u32 numQuadtreeNodes;
  u32 numQuadtreeObjLists;
  u32 numBezierDecals;                      // 1 in the menu
  u32 numDecals;                      // 1 in the menu
  u32 numNodeHierarchies;
  u32 numPolynodes;
  u32 numShadowVolumes;
  u32 numObjInstances;
  u32 numJoints;
  u32 numJointAnims;
  u32 numBanJoints;
  u32 numAnimationBlends;
  u32 numMaxTerrainMaterials;
  u32 numObjAnimInstances;
  u32 numParticleGrids;                      // 24 / 48 by player count
  u32 numParticleCells;                      // 96 / 192 by player count, 1 in the menu
  u32 numMaxTroopVoiceMessageQueueItems;
};

class cWorldFreeListSizeLoader : public cEntity, public sWorldFreeListSizes {
public:
    REFLECT_DECLARE(cWorldFreeListSizeLoader)

    cWorldFreeListSizeLoader();
    virtual ~cWorldFreeListSizeLoader();
    virtual void onLevelLoaded();

    static cReflect* create(const cObjectCreateArgs*);

    static cTypeList sBaseTypes;
};

#endif
