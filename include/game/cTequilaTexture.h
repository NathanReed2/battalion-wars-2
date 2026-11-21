// An object of the effect engine made from a file name by cEngineParticleInterface: a texture.
// Its constructor splits the path and loads the texture by the name.
#ifndef GAME_CTEQUILATEXTURE_H
#define GAME_CTEQUILATEXTURE_H

#include "game/gtypes.h"
#include "game/tequilaAlloc.h"

struct sTexture;

class cTequilaTexture : public sTequilaAllocated {
public:
    cTequilaTexture(const char* path);
    virtual ~cTequilaTexture();
    virtual void bind();                           // binds the texture; called by the sets
    static void operator delete(void*);             // the destructor calls the engine's free

  sTexture* mpTexture;                 // the texture for the name
};

#endif
