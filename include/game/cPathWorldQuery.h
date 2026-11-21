// The query a controller builds on the stack for gGame's world (pathWorldProbeGround) from the
// unit's position.
#ifndef GAME_CPATHWORLDQUERY_H
#define GAME_CPATHWORLDQUERY_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/sTileRef.h"
#include "game/kuju_ps.h"

// A query's position, copied by float pairs when a whole query is assigned; a vector is
// assigned to it as a plain vector.
struct sQueryPosition : sVector4 {
    sQueryPosition& operator=(const sQueryPosition& other) {
        psCopyVec4HiFirst(this, &other);
        return *this;
    }
    sQueryPosition& operator=(const sVector4& other) {
        sVector4::operator=(other);
        return *this;
    }
} __attribute__((aligned(8)));

class cPathWorld;
struct sPathGraphEdge;

class cPathWorldQuery {
public:
    cPathWorldQuery(const sVector4& position, f32 radius, int maxGradient, int minWaterDepth, int maxWaterDepth) {
        mStart = position;
        mEnd = position;
        mRequestedEnd = position;
        init(radius, maxGradient, minWaterDepth, maxWaterDepth);
    }
    // a ray: from the unit's position to a destination
    cPathWorldQuery(const sVector4& from, const sVector4& to, f32 radius, int maxGradient, int minWaterDepth, int maxWaterDepth) {
        mStart = from;
        mEnd = to;
        mRequestedEnd = to;
        init(radius, maxGradient, minWaterDepth, maxWaterDepth);
    }
    void init(f32 radius, int maxGradient, int minWaterDepth, int maxWaterDepth) {
        mbEndClipped = 0;
        mStartTile.mpTile = 0;
        mStartTile.mSubTile = 0;
        mpStartEdge = 0;
        mRadius = radius;
        mClearance = 0.0f;
        mMaxGradient = maxGradient;
        mMinWaterDepth = minWaterDepth;
        mMaxWaterDepth = maxWaterDepth;
        mbAllowBlockedByObject = 0;
        mbPreferWaypointLinks = 0;
        mWaterMode = 0;
        mWaterRunMode = 0;
        mbIgnoreBounds = 0;
        mMaxWaterRunDistance = 3.402823466e+38f;
        mbIgnoreNogo = 0;
        mbNoDestination = 0;
        mReachSq = 0.0f;
        mbLimitToStartArea = 0;
        mbAvoidPathNodeTiles = 0;
    }
    cPathWorldQuery(const cPathWorldQuery& other);    // copies every field
    virtual ~cPathWorldQuery() {}

  sQueryPosition mStart;
  sQueryPosition mEnd;
  sQueryPosition mRequestedEnd;
  u8 mbEndClipped;
  sTileRef mStartTile;
  sPathGraphEdge* mpStartEdge;            // the path link the unit stands on (pathSearchMakeKeyOfQueryPosition passes it to pathEdgeChooseNearerNode)
  f32 mRadius;                     // the radius of the unit's model resource
  f32 mClearance;
  int mMaxGradient;                      // the controller's getMaxGradient
  int mMinWaterDepth;                      // getMinWaterDepth
  int mMaxWaterDepth;                      // getMaxWaterDepth
  u8 mbAllowBlockedByObject;
  u8 mbPreferWaypointLinks;
  int mWaterMode;
  u8 mWaterRunMode;
  u8 mbIgnoreBounds;                       // 1 when pathWorldTestTileFlag4 refuses the position or unitIgnoresBounds holds
  f32 mMaxWaterRunDistance;
  u8 mbIgnoreNogo;                       // set when the unit's info ignores no-go zones
  int mbNoDestination;
  f32 mReachSq;
  u8 mbLimitToStartArea;
  u8 mbAvoidPathNodeTiles;
};

// asks the world about the ground along the query
extern "C" int pathWorldProbeGround(cPathWorld* world, int* out38, int* out3C, sTileRef* out50, u32* out58, cPathWorldQuery* query,
                           const sVector4* position, int arg);

#endif
