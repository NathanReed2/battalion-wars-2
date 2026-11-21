#ifndef GAME_CPROBEHIT_H
#define GAME_CPROBEHIT_H

#include "game/sVector4.h"
#include "game/kuju_ps.h"
#include "game/sU8Color.h"

extern s32 gNoObject[2];            // word 0 is the id the probe is compared with

// Where the probe landed. mPosition.y stays -1 when nothing was hit.
struct cProbeHit {
    static void copy(sVector4* dst, const sVector4* src) { psCopyVec4HiFirst(dst, src); }
    static void copyOrigin(sVector4* dst) { copy(dst, &gOrigin); }
    void clearPosition() {
        copyOrigin(&mPosition);
        mPosition.y = -1.0f;
    }
    enum WholeCopy { kWholeCopy };
    enum Unset { kUnset };
    cProbeHit(Unset) {}
    cProbeHit(u8 mask, WholeCopy) { reset(mask); }
    void reset(u8 mask) {
        clearPosition();
        copy(&mNormal, &gAxisY);
        mCellX = 0;
        mCellZ = 0;
        mColour[0] = gProbeColour[0];
        mColour[1] = gProbeColour[1];
        mColour[2] = gProbeColour[2];
        mColour[3] = gProbeColour[3];
        mpObject = 0;
        mMask = mask;
        mFlags = 0;
    }
    cProbeHit() { initDefault(); }
    void initDefault() {
        psCopyVec4Pairs(mPosition, &gOrigin);
        mPosition.y = -1.0f;
        psCopyVec4(&mNormal, &gAxisY);
        mCellX = 0;
        mCellZ = 0;
        mColour[0] = gProbeColour[0];
        mColour[1] = gProbeColour[1];
        mColour[2] = gProbeColour[2];
        mColour[3] = gProbeColour[3];
        mpObject = 0;
        mMask = 15;
        mFlags = 0;
    }
    cProbeHit(u8 mask) { init(mask); }
    void init(u8 mask) {
        psCopyVec4Pairs(mPosition, &gOrigin);
        mPosition.y = -1.0f;
        psCopyVec4(&mNormal, &gAxisY);
        mCellX = 0;
        mCellZ = 0;
        mColour[0] = gProbeColour[0];
        mColour[1] = gProbeColour[1];
        mColour[2] = gProbeColour[2];
        mColour[3] = gProbeColour[3];
        mpObject = 0;
        mFlags = 0;
        mMask = mask;
    }
    bool isHit() const { return mPosition.y > -1.0f; }
    void setMask(u8 mask);
    s8 getSurface() const;

  sVector4 mPosition;
  sVector4 mNormal;
  u8 mMask;
  u8 mFlags;                   // 0x02 and 0x10 are tested by the callers
    union {
        struct {
  u8 mCellX;           // worldProbeTerrainAt adds the tile index of x (and of z to mCellZ) here
  u8 mCellZ;
        };
  u16 mCells;              // both cells as one halfword
    };
  u8 mColour[4];
  void* mpObject;
} __attribute__((aligned(8)));

typedef char cProbeHit_size_check[sizeof(cProbeHit) == 0x30 ? 1 : -1];

#endif
