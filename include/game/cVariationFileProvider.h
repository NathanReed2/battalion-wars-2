// Builds the names of the files of a split sample: directory "/" and "<base>NN.adp" for the part NN.
#ifndef GAME_CVARIATIONFILEPROVIDER_H
#define GAME_CVARIATIONFILEPROVIDER_H

#include "game/gtypes.h"

class cVariationFileProvider {
public:
    cVariationFileProvider();
    virtual ~cVariationFileProvider();
    virtual int getDirectory(char* directory, const char* base, int index);
    virtual int getFileName(char* file, const char* base, int index);
    virtual int getPath(char* directory, char* file, const char* base, int index);
    virtual int countVariations(const char* base, int* largest);                      // counts the parts that exist
};

#endif
