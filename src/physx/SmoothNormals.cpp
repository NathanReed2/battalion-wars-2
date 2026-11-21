// SmoothNormals.cpp: the SDK's smooth-normals entry.

#include "physx/NxVec3.h"

extern "C" int PxBuildSmoothNormals(u32, u32, NxVec3*, u32*, u16*, NxVec3*, int); // Observable.cpp

extern "C" int NpBuildSmoothNormals(u32 faceCount, u32 vertexCount, NxVec3* vertices, u32* indices32, u16* indices16, NxVec3* vertexNormals, int reverse)
{
    return PxBuildSmoothNormals(faceCount, vertexCount, vertices, indices32, indices16, vertexNormals, reverse);
}
