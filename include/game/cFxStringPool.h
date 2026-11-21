// The shared string pool behind cFxString, cFxString8 and cFxStringBuf: 0x2000 representations (cFxStringRep),
// a hash table of them by 8-bit content (0x1000 buckets) and 0x4B000 bytes of character storage.
#ifndef GAME_CFXSTRINGPOOL_H
#define GAME_CFXSTRINGPOOL_H

#include "game/cFxStringRep.h"

extern u8 gFxStringsPermanent;                              // new reps are kept for the whole run (main clears it)

void initFxStringPool();                                    // allocates and clears the three tables
void fxStringAllocateChars(cFxStringRep*, int);             // gives the rep a block of that many bytes
int fxStringPoolHasRoom(int, int);                          // room for that many strings of that size
void fxStringCompactPool();                                 // slides the live blocks together
int fxStringLockPool(int, int, int);                        // makes room for a batch, then stops compaction
void fxStringUnlockPool();
void fxStringFreeChars(cFxStringRep*);                      // gives the rep's block back
void fxStringAddToHashTable(cFxStringRep*);
void fxStringRemoveFromHashTable(cFxStringRep*);
cFxStringRep* fxStringFindRep(const char*, int);            // the rep holding exactly these characters
int fxStringHashChars(const char*, int);
cFxStringRep* fxStringNewRep(int);                          // a new rep with room for that many bytes
void fxStringReleaseRep(cFxStringRep*);                     // drops one reference
void fxStringAddRefRep(cFxStringRep*);                      // takes one reference
void fxStringFreeTransientReps();                           // frees every rep not kept for the whole run

#endif
