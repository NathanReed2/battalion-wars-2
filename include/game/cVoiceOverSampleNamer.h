// The voice-over file provider: the directory of a sample comes from
// its name ("Data/Audio/Voiceover/%s/"); the file names and the count of variations are the base class's.
#ifndef GAME_CVOICEOVERSAMPLENAMER_H
#define GAME_CVOICEOVERSAMPLENAMER_H

#include "game/cVariationFileProvider.h"

class cVoiceOverSampleNamer : public cVariationFileProvider {
public:
    virtual ~cVoiceOverSampleNamer();
    virtual int getDirectory(char* directory, const char* base, int index);       // "CV_" names only
};

#endif
