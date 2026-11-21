// Loader of a resource pack file: reads the file chunk by
// chunk and files what each chunk holds with the resource manager or the engine's other managers.
#ifndef GAME_CCOMPOUNDFILELOADER_H
#define GAME_CCOMPOUNDFILELOADER_H

#include "game/cFxString8.h"
#include "game/cResourceManager.h"

// What the chunk reader returns for the next chunk.
struct cChunkHeader {
    u32 mTag;
    u32 mSize;      // the chunk's length from its name on
};

// An animation as the pack loader sees it: the name follows a word.
struct sKeyTrack;
struct cAnimationData {
  u32 mKeySource;                  // 1: the key set follows the tracks in the file (keySourceStoreKeySet makes its own copy)
  char mName[1];                   // zero-terminated
  u8 pad_05[0x43];
  u32 mTrackCount;
  sKeyTrack* mpTracks;             // behind the file's header
};

class cCompoundFileLoader {
public:
    cCompoundFileLoader();
    virtual ~cCompoundFileLoader();

    bool load(const cFxString8* directory, const cFxString8* name, void* buffer, int size);
    bool readChunkName(cFxString8* name, int* chunkSize);
    bool loadTexture(const cFxString8* name, int size);                     // chunk 'TEXR'
    bool loadSound(const cFxString8* name, int size);                       // chunk 'SOND'
    bool loadModel(cFxString8 name, int size);                      // chunk 'MODL'
    bool loadAnimation(const cFxString8* name, int size);                   // chunk 'ANIM'
    bool loadScript(const cFxString8* name, int size);                      // chunk 'SCRP'
    cResourceManager* getManager(const cFxString8* name);
    int loadEffect(const cFxString8* name, int size);                      // chunk 'TQEF'

  u8 pad_04[0x100];
  u32 mEndPosition;
  int mFile;
  cResourceManager* mManager;
};

extern "C" {
int gameFileReadChunkHeader(int* reader, cChunkHeader* header);
}

#endif
