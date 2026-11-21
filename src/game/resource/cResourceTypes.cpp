// The resource classes (nodes, textures, animations, samples, scripts, effects): reflection, name resolution.
#include "game/cFxString.h"
#include "game/scratchArena.h"
#include "game/cTypeLink.h"
#include "game/cNodeHierarchy.h"
#include "game/cNodeHierarchyResource.h"
#include "game/cTextureResource.h"
#include "game/cAnimationResource.h"
#include "game/sSampleResource.h"
#include "game/cGameScriptResource.h"
#include "game/cTequilaEffectResource.h"
#include "game/cResourceManager.h"
#include "game/cEffectManager.h"
#include "game/ResourceClass.h"
#include "game/cCompoundFileLoader.h"
#include "game/cScopedAllocation.h"
#include "game/net/cLoadProgressScope.h"
#include "game/cFxString8Buf.h"
#include "game/gamefile_calls.h"
#include "game/sScriptManagerHolder.h"
#include "game/cFreelist.h"
#include "game/sHeapArena.h"
#include "game/texture_layer_calls.h"
#include "game/cFxString8PropertyDef.h"
#include "game/animKeyTracks.h"
#include "game/cHardwarePad.h"

extern "C" {
cAnimationData* animationDataSetup(void* data);                         // animation from its data
}
static inline int nextChunk(int file, cChunkHeader* header) {
    return gameFileReadChunkHeader(&file, header);
}
class cFreelist;
extern cFreelist* gSampleBankFreelist;  // the "Sample Banks" freelist

cCircularListHead::~cCircularListHead() {
    mFirst = 0;
    mLast = 0;
}

void cFxString8::operator=(cFxString8 other) {
    assign(other);
}

// cNodeHierarchyResource
RESOURCE_CLASS_HEAD(cNodeHierarchyResource)

REFLECT_PROPERTIES(cNodeHierarchyResource, cResource)

void cNodeHierarchyResource::setHandle(void* object, cResource* handle, int index) {
    void** slot = slotAddress(object, getOffset(), index);
    if (handle) {
        const cFxString8& name = static_cast<cNodeHierarchyResource*>(handle)->mName;
        char* buf = (char*)__alloca(name.length() + 1);
        name.copyTo(buf, name.length() + 1);
        *slot = cResourceManager::get()->findNodeHierarchy(cFxString8(buf));
    } else {
        *slot = 0;
    }
}

void** cNodeHierarchyResource::slotAddress(void* object, int offset, int index) {
    return (void**)((char*)object + offset + index * 4);
}

RESOURCE_CLASS_TAIL(cNodeHierarchyResource)

// cTextureResource
RESOURCE_CLASS_HEAD(cTextureResource)

REFLECT_PROPERTIES(cTextureResource, cResource)

void cTextureResource::setHandle(void* object, cResource* handle, int index) {
    void** slot = slotAddress(object, getOffset(), index);
    *slot = 0;
    if (handle) {
        const cFxString8& name = static_cast<cTextureResource*>(handle)->mName;
        char* buf = (char*)__alloca(name.length() + 1);
        name.copyTo(buf, name.length() + 1);
        *slot = cResourceManager::get()->findTexture(cFxString8(buf));
    } else {
        *slot = 0;
    }
}

void** cTextureResource::slotAddress(void* object, int offset, int index) {
    return (void**)((char*)object + offset + index * 4);
}

RESOURCE_CLASS_TAIL(cTextureResource)

// cAnimationResource
RESOURCE_CLASS_HEAD(cAnimationResource)

REFLECT_PROPERTIES(cAnimationResource, cResource)

void cAnimationResource::setHandle(void* object, cResource* handle, int index) {
    void** slot = slotAddress(object, getOffset(), index);
    *slot = 0;
    if (handle) {
        const cFxString8& name = static_cast<cAnimationResource*>(handle)->mName;
        char* buf = (char*)__alloca(name.length() + 1);
        name.copyTo(buf, name.length() + 1);
        *slot = cResourceManager::get()->findAnimation(cFxString8(buf));
    } else {
        *slot = 0;
    }
}

void** cAnimationResource::slotAddress(void* object, int offset, int index) {
    return (void**)((char*)object + offset + index * 4);
}

RESOURCE_CLASS_TAIL(cAnimationResource)

// sSampleResource
RESOURCE_CLASS_HEAD(sSampleResource)

REFLECT_PROPERTIES(sSampleResource, cResource)

void sSampleResource::setHandle(void* object, cResource* handle, int index) {
    void** slot = slotAddress(object, getOffset(), index);
    *slot = 0;
    if (handle) {
        const cFxString8& name = static_cast<sSampleResource*>(handle)->mName;
        char* buf = (char*)__alloca(name.length() + 1);
        name.copyTo(buf, name.length() + 1);
        *slot = cResourceManager::get()->findSample(cFxString8(buf));
    } else {
        *slot = 0;
    }
}

void** sSampleResource::slotAddress(void* object, int offset, int index) {
    return (void**)((char*)object + offset + index * 4);
}

RESOURCE_CLASS_TAIL(sSampleResource)

// cGameScriptResource
RESOURCE_CLASS_HEAD(cGameScriptResource)

REFLECT_PROPERTIES(cGameScriptResource, cResource)

void cGameScriptResource::setHandle(void* object, cResource* handle, int index) {
    void** slot = slotAddress(object, getOffset(), index);
    *slot = 0;
    if (handle) {
        const cFxString8& name = static_cast<cGameScriptResource*>(handle)->mName;
        char* buf = (char*)__alloca(name.length() + 1);
        name.copyTo(buf, name.length() + 1);
        *slot = gScriptManager.mManager.createThread(buf);
    } else {
        *slot = 0;
    }
}

void** cGameScriptResource::slotAddress(void* object, int offset, int index) {
    return (void**)((char*)object + offset + index * 4);
}

RESOURCE_CLASS_TAIL(cGameScriptResource)

// cTequilaEffectResource
RESOURCE_CLASS_HEAD(cTequilaEffectResource)

REFLECT_PROPERTIES(cTequilaEffectResource, cResource)

void cTequilaEffectResource::setHandle(void* object, cResource* handle, int index) {
    void** slot = slotAddress(object, getOffset(), index);
    *slot = 0;
    if (handle) {
        const cFxString8& name = static_cast<cTequilaEffectResource*>(handle)->mName;
        char* buf = (char*)__alloca(name.length() + 1);
        name.copyTo(buf, name.length() + 1);
        *slot = cResourceManager::get()->findEffect(cFxString8(buf));
    } else {
        *slot = 0;
    }
}

void** cTequilaEffectResource::slotAddress(void* object, int offset, int index) {
    return (void**)((char*)object + offset + index * 4);
}

RESOURCE_CLASS_TAIL(cTequilaEffectResource)

#include "game/cResourceTypesImpl.h"

RESOURCE_CLASS_DATA(cNodeHierarchyResource)
RESOURCE_CLASS_DATA(cTextureResource)
RESOURCE_CLASS_DATA(cAnimationResource)
RESOURCE_CLASS_DATA(sSampleResource)
RESOURCE_CLASS_DATA(cGameScriptResource)
RESOURCE_CLASS_DATA(cTequilaEffectResource)

cAnimationResource::~cAnimationResource() {
}

sSampleResource::~sSampleResource() {
}

cGameScriptResource::~cGameScriptResource() {
}
