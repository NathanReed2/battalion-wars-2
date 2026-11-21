// cExplosion's inline members, two helpers and the factory. Included by cExplosion.cpp, before cExplosionImpl.h.
#ifndef GAME_CEXPLOSIONINL_H
#define GAME_CEXPLOSIONINL_H

extern "C" void* fixedPoolListAlloc(u32 size, cFixedPoolListBase* pool) {
    return pool->alloc(size);
}

extern "C" const sExplodeBase* explosionGetDef(cExplosion* self) {
    return self->mpDef;
}

// the damage source base, null-tested
inline sDamageSource* cExplosion::getDamageSource() {
    return this;
}

inline void cExplosion::draw() {
}

inline u8 cExplosion::getLifeState() {
    return mExplosionState;
}

inline int cExplosion::isPersistent() {
    return 0;
}

// cExplosion::create
inline cReflect* explosionFactoryReturnNull(const cObjectCreateArgs*) {
    return 0;
}

#endif
