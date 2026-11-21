// The compound file loader: reads a level's resource file chunk by chunk and hands each chunk to its manager.
// Own file: the cScopedAllocation destructor copy ends it (vtable_pass_file_end), then
// cResourceManager.cpp and cResourceTypes.cpp.
#include "game/cNodeHierarchy.h"
#include "game/cEffectManager.h"
#include "game/cCompoundFileLoader.h"
#include "game/cScopedAllocation.h"
#include "game/net/cLoadProgressScope.h"
#include "game/cFxString8Buf.h"
#include <stdio.h>
#include <string.h>
#include "game/sScriptManagerHolder.h"
#include "game/cGameFile.h"
#include "game/texture_layer_calls.h"
#include "game/animKeyTracks.h"
#include "game/textureLayer.h"
#include "game/cHardwarePad.h"

extern "C" {
void soundBankConstruct(void* sound, int file);
}
static inline int nextChunk(int file, cChunkHeader* header) {
    return gameFileReadChunkHeader(&file, header);
}
class cFreelist;
extern cFreelist* gSampleBankFreelist;  // the "Sample Banks" freelist

cCompoundFileLoader::cCompoundFileLoader() {
}

cCompoundFileLoader::~cCompoundFileLoader() {
}

bool cCompoundFileLoader::load(const cFxString8* directory, const cFxString8* name, void* buffer, int size) {
    cChunkHeader header;
    cFxString8Counted path(16);
    cFxString8 chunkName;
    int nameSize;
    cLoadProgressScope scope;
    path = cFxString8Counted(directory);
    path.append(*name);
    if (path.mLength) {
        bool isPack = fxString8EndsWith(path.toString(), ".res", 4) || fxString8EndsWith(path.toString(), ".res.gz", 7);
        if (isPack) {
            mManager = getManager(name);
            if (mManager) {
                char directoryChars[0x100];
                char nameChars[0x80];
                directory->copyTo(directoryChars, 0xFF);
                name->copyTo(nameChars, 0x7F);
                mFile = openGameFile(directoryChars, nameChars, 1);
                if (mFile != -1) {
                    mEndPosition = getGameFileSize(mFile);
                    if (buffer) {
                        scope.begin(reinterpret_cast<cProgressSink*>(buffer), size, mEndPosition);
                    }
                    u32 position = getGameFilePosition(mFile);
                    while (position != mEndPosition) {
                        if (position > mEndPosition) {
                            break;
                        }
                        if (!nextChunk(mFile, &header)) {
                            break;
                        }
                        if (readChunkName(&chunkName, &nameSize)) {
                            int dataSize = header.mSize - nameSize;
                            if (header.mTag == 0x54455852) {            // 'TEXR'
                                loadTexture(&chunkName, dataSize);
                            } else if (header.mTag == 0x534F4E44) {     // 'SOND'
                                loadSound(&chunkName, dataSize);
                            } else if (header.mTag == 0x4D4F444C) {     // 'MODL'
                                loadModel(chunkName, dataSize);
                            } else if (header.mTag == 0x414E494D) {     // 'ANIM'
                                loadAnimation(&chunkName, dataSize);
                            } else if (header.mTag == 0x53435250) {     // 'SCRP'
                                loadScript(&chunkName, dataSize);
                            } else if (header.mTag == 0x54514546) {     // 'TQEF'
                                loadEffect(&chunkName, dataSize);
                            }
                        }
                        position = getGameFilePosition(mFile);
                    }
                    closeGameFile(mFile);
                    if (position == mEndPosition) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

bool cCompoundFileLoader::readChunkName(cFxString8* name, int* chunkSize) {
    char buffer[0x100];
    int length;
    readGameFileWords(mFile, &length, 4);
    *chunkSize = length + 4;
    readGameFile(mFile, buffer, length);
    buffer[length] = 0;
    name->assign(buffer);
    return true;
}

bool cCompoundFileLoader::loadTexture(const cFxString8* name, int size) {
    textureGroupLoadFromFile(mFile, name->chars(), 0, 1);
    return true;
}

bool cCompoundFileLoader::loadSound(const cFxString8* name, int size) {
    void* sound = freelistTake(gSampleBankFreelist, 0);
    if (sound) {
        soundBankConstruct(sound, mFile);
    }
    return true;
}

bool cCompoundFileLoader::loadModel(cFxString8 name, int size) {
    cChunkHeader header;
    if (nextChunk(mFile, &header) && header.mTag == 0x4D4F444C) {     // 'MODL'
        cNodeHierarchy* model = new cNodeHierarchy(mFile, 0, 0);
        if (model) {
            strncpy(model->mName, (const char*)name.mpRep->mpChars, 15);
            model->mName[15] = 0;
            if (strchr(model->mName, '.')) {
                *strchr(model->mName, '.') = 0;
            }
            mManager->addNodeHierarchy(model, name);
        }
        return true;
    }
    return false;
}

bool cCompoundFileLoader::loadAnimation(const cFxString8* name, int size) {
    void* data = heapAlloc(size, 1, 4);
    readGameFile(mFile, data, size);
    cAnimationData* animation = animationDataSetup(data);
    mManager->addAnimation(animation, cFxString8(animation->mName));
    return true;
}

bool cCompoundFileLoader::loadScript(const cFxString8* name, int size) {
    cScopedAllocation holder(size);
    if (holder.mBuffer && readGameFile(mFile, holder.mBuffer, size) && gScriptManager.mManager.runBuffer(holder.mBuffer, size, name->chars())) {
        return true;
    }
    return false;
}

cResourceManager* cCompoundFileLoader::getManager(const cFxString8* name) {
    return cResourceManager::get();
}

int cCompoundFileLoader::loadEffect(const cFxString8* name, int size) {
    return gEffectManager->loadEffect(mFile, size, name->chars(), 0);
}

inline cFxString8 cFxString8Counted::toString() const {
    return fxString8Substring(*this, 0, mLength);
}

inline cScopedAllocation::~cScopedAllocation() {
    arenaPopBlock(mKey, 10);
}
