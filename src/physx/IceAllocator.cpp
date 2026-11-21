// IceAllocator: ICE's allocator.

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"

using namespace IceMaths;
using namespace Opcode;

extern "C" double __fabs(double); // the fabs instruction

// Pooled powers of two other units hold.

// ---- ICE's allocator ----
// The current allocator and the default one,
// set up by the static initializer.

IceAllocator* gCurrentAllocator;

// ICE's default allocator (malloc, realloc, free, mallocDebug): its methods are defined in the class, so the
// compiler emits them with the table.
class DefaultAllocator {
public:
    virtual void* malloc(unsigned long size, IceCore::MemoryType type) { return ::malloc(size); }
    virtual void* realloc(void* memory, unsigned long size) { return ::realloc(memory, size); }
    virtual void free(void* memory) { ::free(memory); }
    virtual void* mallocDebug(unsigned long size, const char* file, udword line, const char* className, IceCore::MemoryType type)
    {
        return 0;
    }
};
DefaultAllocator gDefaultAllocator;

IceAllocator* GetAllocator()
{
    if (!gCurrentAllocator) {
        gCurrentAllocator = (IceAllocator*)&gDefaultAllocator;
    }
    return gCurrentAllocator;
}

// SetAllocator.
extern "C" bool SetAllocator(IceAllocator* allocator)
{
    gCurrentAllocator = allocator;
    return true;
}

