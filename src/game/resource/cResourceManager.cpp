// The resource directory's methods.
#include "game/cResourceManager.h"
#include "game/cEffectManager.h"
#include "game/texture_layer_calls.h"
#include "game/soundEngine.h"
#include "game/animKeyTracks.h"
#include "game/textureLayer.h"

cResourceManager* cResourceManager::sInstance;

cResourceManager::cResourceManager() {
    sInstance = this;
}

cResourceManager* cResourceManager::get() {
    return sInstance;
}

void cResourceManager::addNodeHierarchy(void* value, cFxString8 name) {
    mNodeHierarchies.add(value, name);
}

void cResourceManager::addAnimation(void* value, cFxString8 name) {
    mAnimations.add(value, name);
}

// the bucket base (this + 0x18) is formed once after the first hash and serves both walks (cResourceTable::buckets)
void* cResourceManager::findNodeHierarchy(const cFxString8& name) {
    cFxString8 key;
    if (name.length() > 0) {
        key = name;
        if (mNodeHierarchies.find(key)) {
            return mNodeHierarchies.find(key)->mValue;
        }
    }
    return 0;
}

// as findNodeHierarchy with the second table (the bucket base is this + 0x4030)
void* cResourceManager::findAnimation(const cFxString8& name) {
    cFxString8 key;
    if (name.length() > 0) {
        key = name;
        if (mAnimations.find(key)) {
            return mAnimations.find(key)->mValue;
        }
    }
    return 0;
}

void* cResourceManager::findSample(const cFxString8& name) {
    return soundFindSample(name.chars());
}

void* cResourceManager::findTexture(const cFxString8& name) {
    return textureFindByName(name.chars());
}

void* cResourceManager::findEffect(const cFxString8& name) {
    return gEffectManager->find(name.chars());
}

// Loop shape, begin() / next() / hashOf: cResourceManager.h
void cResourceManager::clear() {
    for (cResourceNode* node = mAnimations.begin(); node; node = mAnimations.next(node)) {
        animationRelease(node->mValue);
    }
    mNodeHierarchies.begin();
}

// the copies for the three bucket types, here at the template's definition
template <class T>
void constructBucket(T* place) {
    new (place) T;
}
