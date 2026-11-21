// HeightField.cpp: the core height field: its constructor, destructor, load, the description and samples out,
// the height at a point and the field accessors

#include "physx/HeightField.h"
#include "physx/NxUserAllocator.h"
#include "physx/px_types.h"

extern "C" int PxReportError(int code, char* file, int line, u8* pFlag, char* fmt, ...); // Actor.cpp
extern "C" void* memcpy(void* dst, const void* src, unsigned long size);

extern "C" void releaseMemory__11HeightFieldFv(HeightField* self);

// an empty field (format 1)
HeightField::HeightField()
{
    mNbRows = 0;
    mNbColumns = 0;
    mFormat = 1;
    mSampleStride = 0;
    mSamples = 0;
    mVerticalExtent = 0.0f;
    mConvexEdgeThreshold = 0.0f;
    mFlags = 0;
}

// the samples freed
HeightField::~HeightField()
{
    releaseMemory__11HeightFieldFv(this);
}

// released (the destructor with delete flag 1)
extern "C" void heightFieldRelease(HeightField* self)
{
    delete self;
}

// The height field's description (NxHeightFieldDesc)
struct NvHeightFieldDesc {
  u32 nbRows;
  u32 nbColumns;
  u32 format;
  u32 sampleStride;
  const void* samples;
  f32 verticalExtent;
  f32 convexEdgeThreshold;
  u32 flags;

    // the SDK's isValid: two rows and columns at least, format 1 with a stride of 4 at least, no negative threshold,
    // no flag but bit 0
    bool isValid() const
    {
        if (nbColumns < 2) {
            return false;
        }
        if (nbRows < 2) {
            return false;
        }
        switch (format) {
        case 1:
            if (sampleStride < 4) {
                return false;
            }
            break;
        default:
            return false;
        }
        if (convexEdgeThreshold < 0.0f) {
            return false;
        }
        return (flags & 1) == flags;
    }
};

// HeightField::load: a valid description's fields and its samples copied (the SDK allocator, type 0),
// the smallest and largest sample
extern "C" bool loadFromDesc__11HeightFieldFRC17NxHeightFieldDesc(HeightField* self, const NvHeightFieldDesc& desc)
{
    if (!desc.isValid()) {
        PxReportError(1, "HeightField.cpp", 50, 0, "HeightField::load: desc.isValid() failed!");
        return false;
    }
    releaseMemory__11HeightFieldFv(self);
    self->mNbRows = desc.nbRows;
    self->mNbColumns = desc.nbColumns;
    self->mFormat = desc.format;
    self->mSampleStride = desc.sampleStride;
    self->mVerticalExtent = desc.verticalExtent;
    self->mConvexEdgeThreshold = desc.convexEdgeThreshold;
    self->mFlags = desc.flags;
    self->mSamples = 0;
    u32 size = desc.sampleStride * (desc.nbRows * desc.nbColumns);
    if (size) {
        self->mSamples = gPxAllocator->malloc(size, 0);
        if (!self->mSamples) {
            PxReportError(3, "HeightField.cpp", 74, 0, "HeightField::load: NX_ALLOC failed!");
            return false;
        }
        memcpy(self->mSamples, desc.samples, size);
    }
    self->mMinHeight = 3.402823466e+38f;
    self->mMaxHeight = NX_MIN_REAL;
    for (u32 i = 0; i < (u32)(self->mNbRows * self->mNbColumns); i++) {
        f32 height = self->getSample(i).height;
        if (height < self->mMinHeight) {
            self->mMinHeight = height;
        }
        if (height > self->mMaxHeight) {
            self->mMaxHeight = height;
        }
    }
    return true;
}

// the description out (rows, columns, format, stride, no samples, the two floats, the flags)
extern "C" bool saveToDesc__11HeightFieldCFR17NxHeightFieldDesc(const HeightField* self, u32* desc)
{
    desc[0] = self->mNbRows;
    desc[1] = self->mNbColumns;
    desc[2] = self->mFormat;
    desc[3] = self->mSampleStride;
    desc[4] = 0;
    ((f32*)desc)[5] = self->mVerticalExtent;
    ((f32*)desc)[6] = self->mConvexEdgeThreshold;
    desc[7] = self->mFlags;
    return true;
}

// the samples copied out (at most size bytes); the bytes copied
extern "C" u32 saveCells__11HeightFieldCFPvUi(const HeightField* self, void* buffer, u32 size)
{
    u32 bytes = self->mSampleStride * (self->mNbColumns * self->mNbRows);
    if (bytes > size) {
        bytes = size;
    }
    memcpy(buffer, self->mSamples, bytes);
    return bytes;
}

// the samples freed
extern "C" void releaseMemory__11HeightFieldFv(HeightField* self)
{
    if (self->mSamples) {
        gPxAllocator->free(self->mSamples);
        self->mSamples = 0;
    }
}

// the samples
extern "C" void* heightFieldGetSamples(const HeightField* self)
{
    return self->mSamples;
}

inline f32 HeightField::getHeight(NxU32 vertexIndex) const
{
    return getSample(vertexIndex).height;
}

// a sample-space point off the field
static inline bool hfOutside(const HeightField* field, f32 x, f32 z)
{
    return x < 0.0f || z < 0.0f || x > (f32)(u32)(field->mNbRows - 1) || z > (f32)(u32)(field->mNbColumns - 1);
}

// the field's height at a sample-space point (x, z), 0 outside the field: the cell's triangle by the
// tessellation flag, interpolated
extern "C" f32 heightFieldGetHeight(HeightField* self, f32 x, f32 z)
{
    return hfOutside(self, x, z) ? 0.0f : self->getHeightInternal(x, z);
}

// the fields
extern "C" int heightFieldGetFlags(const HeightField* self)
{
    return self->mFlags;
}

extern "C" f32 heightFieldGetConvexEdgeThreshold(const HeightField* self)
{
    return self->mConvexEdgeThreshold;
}

extern "C" f32 heightFieldGetVerticalExtent(const HeightField* self)
{
    return self->mVerticalExtent;
}

extern "C" int heightFieldGetSampleStride(const HeightField* self)
{
    return self->mSampleStride;
}

extern "C" int heightFieldGetFormat(const HeightField* self)
{
    return self->mFormat;
}

extern "C" int heightFieldGetNbColumns(const HeightField* self)
{
    return self->mNbColumns;
}

extern "C" int heightFieldGetNbRows(const HeightField* self)
{
    return self->mNbRows;
}

extern "C" void heightFieldSetNpHeightField(HeightField* self, int value)
{
    self->mpNpHeightField = value;
}

extern "C" int heightFieldGetNpHeightField(const HeightField* self)
{
    return self->mpNpHeightField;
}

// The height field's table, written out by hand: the class is not declared with its virtual functions.
extern "C" void* __vt__11HeightField[] = {
    0, 0, (void*)heightFieldRelease, (void*)saveToDesc__11HeightFieldCFR17NxHeightFieldDesc, (void*)loadFromDesc__11HeightFieldFRC17NxHeightFieldDesc,
    (void*)saveCells__11HeightFieldCFPvUi, (void*)heightFieldGetNpHeightField, (void*)heightFieldSetNpHeightField, (void*)heightFieldGetNbRows,
    (void*)heightFieldGetNbColumns, (void*)heightFieldGetFormat, (void*)heightFieldGetSampleStride, (void*)heightFieldGetVerticalExtent, (void*)heightFieldGetConvexEdgeThreshold,
    (void*)heightFieldGetFlags, (void*)heightFieldGetHeight, (void*)heightFieldGetSamples, 0,
};
