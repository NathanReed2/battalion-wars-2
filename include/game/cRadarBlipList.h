// A list of up to 128 world objects found around a point: the world is queried for a sphere
// and the groups take what the query finds.
#ifndef GAME_CRADARBLIPLIST_H
#define GAME_CRADARBLIPLIST_H

#include "game/gtypes.h"

class cUnit;
struct sVector4;

// A shape the world's sphere query reports
struct sRadarShapeHit {
  u8 pad_00[0x1C];
  u32 mFlags;
  cUnit* mpUnit;
};

// One object found: where, its marker colour and the flags of the shape that reported it
class cRadarBlip {
public:
    cRadarBlip();
    ~cRadarBlip();

  f32 mX;
  f32 mZ;
  u8 mColour[4];                   // the unit's marker colour
  s32 mIconId;
  u16 mKind;
  u16 mBlipFlags;
  u32 mFlags;
  cUnit* mpUnit;
};

// Which flags of the shapes a group takes, and what it hands the entry
struct sRadarBlipGroup {
  s32 mArmyMask;
  s32 mMask;
  u8 mColour[4];
    u16 mKind;
    u16 mBlipFlags;
};

class cRadarBlipList {
public:
    cRadarBlipList();

  cRadarBlip mEntries[128];
    sRadarBlipGroup mGroups[2];
    u32 mCount;
    u32 mQueryMask;                 // the flags of the sphere query
    f32 mRadius;
};

extern "C" {
void radarListSetArmyOfUnit(cRadarBlipList*, cUnit*);
void radarListQueryAround(cRadarBlipList*, const sVector4*);
void radarListAddUnit(cRadarBlipList*, sRadarShapeHit*, f32);
bool radarListQueryCallback(sRadarShapeHit*, cRadarBlipList*, f32);
}

extern cRadarBlipList* volatile gRadarBlipList;     // volatile: cHUDRadar::update reads it again after each call
extern u8 gRadarBlipListExists;                         // the singleton exists

#endif
