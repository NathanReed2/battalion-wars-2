// The particle interface's allocation calls (memory, memory out) as free functions.
#include "game/cParticleInterface.h"
#include "game/sVector4.h"
#include "game/tequilaAlloc.h"

extern cParticleInterface* gParticleInterface;      // the particle interface

void* sTequilaAllocated::operator new(unsigned long size) {
    return gParticleInterface->alloc(size);
}

extern "C" {

void* tequilaAllocArray(u32 size) {
    return gParticleInterface->alloc(size);
}

void tequilaFree(void* block) {
    gParticleInterface->free(block);
}

void tequilaFreeArray(void* block) {
    gParticleInterface->free(block);
}

void* tequilaDynamicAlloc(u32 size) {
    return gParticleInterface->allocDynamic(size);
}

void tequilaDynamicFree(void* block) {
    gParticleInterface->freeDynamic(block);
}

}

// the unit's static initialiser
sVector4 gTequilaAllocZeroVector(0.0f, 0.0f, 0.0f, 0.0f);
