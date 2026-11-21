// cTequilaTexture, a texture of the effect engine made from a file name, and a zero vector.
#include "game/cTequilaTexture.h"
#include "game/sVector4.h"
#include "game/gamefile_calls.h"
#include "game/texture_layer_calls.h"
#include "game/textureLayer.h"
#include "game/cGameFile.h"

extern "C" {
unsigned long strlen(const char*);
int stricmp(const char*, const char*);
}

extern sTexture* gDefaultTexture;                  // the texture "none selected" stands for
extern sTexture* gBoundTextures[8];               // the textures bound last

inline void cTequilaTexture::operator delete(void* block) {
    tequilaFree(block);
}

cTequilaTexture::cTequilaTexture(const char* path) {
    char name[0x100];
    char directory[0x100];
    splitGamePath(directory, name, path);
    for (int i = strlen(name) - 1; i >= 0; i--) {
        if (name[i] == '.') {
            name[i] = 0;
            break;
        }
    }
    mpTexture = textureFindByName(name);
    if (!mpTexture) {
        if (stricmp(name, "none selected") == 0) {
            mpTexture = gDefaultTexture;
        }
    }
}

cTequilaTexture::~cTequilaTexture() {
    mpTexture = 0;
}

void cTequilaTexture::bind() {
    if (gBoundTextures[0] != mpTexture) {
        if (mpTexture) {
            textureBindToSlot(mpTexture, 0);
        } else {
            gBoundTextures[0] = mpTexture;
        }
    }
    textureSetWrapModesIfChanged(mpTexture, 1, 1);
}

static sVector4 sZero4(0.0f, 0.0f, 0.0f, 0.0f);     // set by the unit's static initialiser
