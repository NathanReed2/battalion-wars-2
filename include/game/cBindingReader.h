#ifndef GAME_CBINDINGREADER_H
#define GAME_CBINDINGREADER_H

#include "game/gtypes.h"

class cObject;

// Source of the value a bound effect follows.
class cBindingReader {
public:
    virtual f32 getValue(cObject* object) = 0;  // pure; the effect's update passes its object
    virtual int bind(void* source) { return 0; }
};
cBindingReader* getBindingReader(unsigned char type);

#endif
