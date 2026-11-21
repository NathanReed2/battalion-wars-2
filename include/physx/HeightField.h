// The height field: its samples and their layout (rows, columns, stride), the vertical extent and the convex edge
// threshold. The minimum and maximum heights are written by load, not by the constructor.
#ifndef PHYSX_HEIGHTFIELD_H
#define PHYSX_HEIGHTFIELD_H

#include "physx/px_types.h"
#include "physx/NxVec3.h"
#include "physx/NxUserAllocator.h"

// One grid sample (the descriptor's sample stride apart): the height and the materials of the cell's two triangles; the
// tessellation flag (the zeroth vertex shared by both triangles) picks the cell's diagonal.
struct sPxHeightFieldSample {
  s16 height : 16;
  u8 materialIndex0 : 7;
    u8 tessFlag : 1;
  u8 materialIndex1 : 7;
    u8 unused : 1;
};

class HeightField {
public:
    HeightField();
    ~HeightField(); // non-virtual; release deletes through it
    static void* operator new(unsigned long size, int type) { return gPxAllocator->malloc(size, type); }
    static void operator delete(void* block) { gPxAllocator->free(block); } // the deleting destructor
    virtual void release(); // release: the destructor with delete flag 1
    virtual bool saveToDesc(void*); // fills a descriptor (eight words), returns true
    virtual bool load(void*); // reads a descriptor, returns true on success
    virtual u32 saveCells(void*, u32); // copies min(rows * columns * stride, a2) bytes of the samples to a1, returns the count
    virtual int getNpHeightField(); // the Np height field
    virtual void setNpHeightField(int); // sets the Np height field
    virtual int getNbRows(); // the row count
    virtual int getNbColumns(); // the column count
    virtual int getFormat(); // the format
    virtual int getSampleStride(); // the sample stride
    virtual f32 queryVerticalExtent(); // the vertical extent
    virtual f32 getConvexEdgeThreshold(); // the convex edge threshold
    virtual int getFlags(); // the flags
    virtual f32 getInterpolatedHeight(f32, f32); // interpolated sample at two coordinates
    virtual void* getSamples(); // the samples

    NxU32 isZerothVertexShared(NxU32 vertexIndex) const;
    u16 getMaterialIndex0(NxU32 vertexIndex) const;
    u16 getMaterialIndex1(NxU32 vertexIndex) const;
    u32 getRowCount() const;
    u32 getColumnCount() const;
    f32 getHeight(NxU32 vertexIndex) const;
    u16 getTriangleMaterial(NxU32 triangleIndex) const;
    bool isValidTriangle(NxU32 triangleIndex) const;
    // The SDK's inlines, out of line after HeightFieldShape::getTriangle (HeightFieldShape.cpp)
    NxVec3 getVertex(NxU32 vertexIndex) const;
    NxVec3 getTriangleNormal(NxU32 triangleIndex) const;
    bool isConvexEdge(NxU32 edgeIndex) const;
    void getEdgeTriangleIndices(NxU32 edgeIndex, NxU32* triangles, NxU32* count) const;
    void getVertexEdgeIndices(NxU32 vertexIndex, NxU32* edgeIndices, NxU32& count) const; // inline only
    void computeCellCoordinates(f32 x, f32 z, NxU32& row, NxU32& column, f32& fracX, f32& fracZ) const; // inline only
    bool isConvexVertex(NxU32 vertexIndex) const;       // inline only
    f32 getHeightInternal(f32 x, f32 z) const;          // inline only

    f32 getVerticalExtent() const { return mVerticalExtent; } // the SDK's interface name
    f32 getMinHeight() const { return mMinHeight; } // the smallest / largest sample
    f32 getMaxHeight() const { return mMaxHeight; }

    const sPxHeightFieldSample& getSample(u32 vertexIndex) const
    {
        return *(const sPxHeightFieldSample*)((const u8*)mSamples + vertexIndex * mSampleStride);
    }

  int mpNpHeightField;
  int mNbRows;
  int mNbColumns;
  int mFormat;   // 1 in the constructor
  int mSampleStride;
  void* mSamples; // sample data
  f32 mVerticalExtent;   // HeightFieldDesc.verticalExtent
  f32 mConvexEdgeThreshold;
  int mFlags;
  f32 mMinHeight;   // smallest sample
  f32 mMaxHeight;   // largest sample
};

// The SDK's HeightField::computeCellCoordinates: the cell and the fractions in it of
// a point in sample units, clamped to the first and last cells
inline void HeightField::computeCellCoordinates(f32 x, f32 z, NxU32& row, NxU32& column, f32& fracX, f32& fracZ) const
{
    if (x < 0.0f) {
        x = 0.0f;
    }
    if (z < 0.0f) {
        z = 0.0f;
    }
    row = (NxU32)x;
    fracX = x - (f32)row;
    if (row > mNbRows - 2) {
        row = mNbRows - 2;
        fracX = 1.0f;
    }
    column = (NxU32)z;
    fracZ = z - (f32)column;
    if (column > mNbColumns - 2) {
        column = mNbColumns - 2;
        fracZ = 1.0f;
    }
}

// The height at a point in sample units: the cell's triangle by the tessellation flag, interpolated.
// getHeight(NxU32) is defined by the units that expand this.
inline f32 HeightField::getHeightInternal(f32 x, f32 z) const
{
    NxU32 row;
    NxU32 column;
    f32 u;
    f32 v;
    computeCellCoordinates(x, z, row, column, u, v);
    NxU32 cell = column + row * mNbColumns;
    if (getSample(cell).tessFlag) {
        if (v > u) {
            f32 h00 = getHeight(cell);
            f32 h01 = getHeight(cell + 1);
            f32 h11 = getHeight(cell + mNbColumns + 1);
            return h00 + v * (h01 - h00) + u * (h11 - h01);
        }
        f32 h00 = getHeight(cell);
        f32 h10 = getHeight(cell + mNbColumns);
        f32 h11 = getHeight(cell + mNbColumns + 1);
        return h00 + u * (h10 - h00) + v * (h11 - h10);
    }
    if (u + v < 1.0f) {
        f32 h00 = getHeight(cell);
        f32 h01 = getHeight(cell + 1);
        f32 h10 = getHeight(cell + mNbColumns);
        return h00 + v * (h01 - h00) + u * (h10 - h00);
    }
    f32 h01 = getHeight(cell + 1);
    f32 h10 = getHeight(cell + mNbColumns);
    f32 h11 = getHeight(cell + mNbColumns + 1);
    return h11 + (1.0f - v) * (h10 - h11) + (1.0f - u) * (h01 - h11);
}

#endif
