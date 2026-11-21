// A zero vector and the seed of the effect engine's random numbers (a multiply-add generator, cTequilaNode), both set by the
// static initialiser.
#include "game/sVector4.h"

static sVector4 sZero4(0.0f, 0.0f, 0.0f, 0.0f);

// cTequilaNode reads and writes the seed as a u32 (tequilaCalls.h)
struct sRandomSeed {
    sRandomSeed() { mValue = 0; }
    u32 mValue;
};
sRandomSeed gTequilaRandomSeed;
