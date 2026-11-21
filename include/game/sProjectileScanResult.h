// A scan record of cProjectile: the object found,
// the nearest distance (starts at 1000000), a position and a flag.
#ifndef GAME_SPROJECTILESCANRESULT_H
#define GAME_SPROJECTILESCANRESULT_H

#include "game/sVector4.h"

class cObject;
class cReflect;
class cWorldObject;
struct sSegment;

struct sProjectileScanResult {
    sProjectileScanResult();

  cObject* mpHitObject;                             // the object the scan found; it is asked for its material and body
  cReflect* mpOwner;                            // the shot's owner
  cWorldObject* mpShot;                        // the shot itself
  u32 mHitPart;
  f32 mDistance;                               // 1000000 at the start
  const sSegment* mpSegment;                      // the segment scanned; the shot is moved to its end
  u32 mpContact;
  u8 pad_1C[4];
  sVector4 mPosition;                          // gOrigin
  u8 mbScanning;
};

#endif
