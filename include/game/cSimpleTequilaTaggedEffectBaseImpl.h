// The particle walks of cSimpleTequilaTaggedEffectBase.cpp.
#ifndef GAME_CSIMPLETEQUILATAGGEDEFFECTBASEIMPL_H
#define GAME_CSIMPLETEQUILATAGGEDEFFECTBASEIMPL_H

// The walks over the particles under a particle (recursive).
extern "C" inline void tequilaGiveLightToChildren(sTequilaParticle* particle, sTequilaLight light) {
    if (particle->mpChildList) {
        for (sTequilaLink* node = particle->mpChildList->mEnd.mpNext; node != &particle->mpChildList->mEnd; node = node->mpNext) {
            sTequilaParticle* child = node->mpParticle;
            tequilaParticleSetLightIfKind11(child, light);
            tequilaGiveLightToChildren(child, light);
        }
    } else {
        sTequilaParticle* target = (sTequilaParticle*)(void*)particle;
        if (target->mpOwner->getType() == 12) {
            target = target->mpLinked;
            if (target) {
                tequilaParticleSetLightIfKind11(target, light);
                tequilaGiveLightToChildren(target, light);
            }
        }
    }
}

// 0 as soon as a particle below runs on
extern "C" inline int tequilaAreChildrenFinished(sTequilaParticle* particle, bool* running) {
    if (particle->mpChildList) {
        for (sTequilaLink* node = particle->mpChildList->mEnd.mpNext; node != &particle->mpChildList->mEnd; node = node->mpNext) {
            sTequilaParticle* child = node->mpParticle;
            bool needed = tequilaParticleMarkRunning(child, running);
            if (needed) {
                needed = tequilaAreChildrenFinished(child, running);
            }
            if (!needed) {
                return 0;
            }
        }
    } else {
        sTequilaParticle* target = (sTequilaParticle*)(void*)particle;
        if (target->mpOwner->getType() == 12) {
            target = target->mpLinked;
            if (target) {
                bool needed = tequilaParticleMarkRunning(target, running);
                if (needed) {
                    needed = tequilaAreChildrenFinished(target, running);
                }
                if (!needed) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

// The binding readers' bind functions.
namespace {
inline int cDamageableBindingReader::bind(void* source) {
    return static_cast<cObject*>(source)->getMaterial() != 0;
}

inline int cVehicleBindingReader::bind(void* source) {
    cObject* object = static_cast<cObject*>(source);
    if (object->isKindOf(&cSurfaceVehicle::sClass) || object->isKindOf(&cAirVehicle::sClass)) {
        return 1;
    }
    return 0;
}

inline int cAlwaysOnBindingReader::bind(void*) {
    return 1;
}

inline int cAmmoPowerBindingReader::bind(void*) {
    return 1;
}

inline int cLevelDaylightBindingReader::bind(void*) {
    return 1;
}

inline int cLevelNightBindingReader::bind(void*) {
    return 1;
}
}

#endif
