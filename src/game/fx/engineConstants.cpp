// The engine's constant vectors (origin, axes, bounding-box limits, luminance weights) and its 12-colour palette,
// kept as bytes (sbss), words and float vectors; all built by this unit's static initialiser.
#include "game/sVector4.h"
#include "game/sVector3.h"
#include "game/sQuaternion.h"
#include "game/net/sVec2.h"

// sU8Color.h declares gProbeColour as u8[4]; this unit defines it (as an sU8Color) below, so the declaration is renamed away.
#define gProbeColour gProbeColourDeclaration
#include "game/sU8ColorInit.h"
#undef gProbeColour

// One colour per channel word.
struct sColourWord {
    sColourWord(u32 pr, u32 pg, u32 pb, u32 pa) : r(pr), g(pg), b(pb), a(pa) {}
    u32 r, g, b, a;
};

// constant data
extern const sQuaternion kQuaternionIdentity = {0.0f, 0.0f, 0.0f, 1.0f};
extern const sVector3 kVec3Zero = {0.0f, 0.0f, 0.0f};
extern const sVec2 kVec2Zero = {0.0f, 0.0f};

sVector4 gZeroVector4(0.0f, 0.0f, 0.0f, 0.0f);
sVector4 gOrigin(0.0f, 0.0f, 0.0f, 1.0f);
sVector4 gAxisX(1.0f, 0.0f, 0.0f, 0.0f);                  // x axis
sVector4 gAxisY(0.0f, 1.0f, 0.0f, 0.0f);
sVector4 gAxisZ(0.0f, 0.0f, 1.0f, 0.0f);                  // z axis
sVector4 gAxisW(0.0f, 0.0f, 0.0f, 1.0f);
sVector4 gEmptyBoundsMin(1000000.0f, 1000000.0f, 1000000.0f, 1.0f);        // empty-bounds minimum
sVector4 gEmptyBoundsMax(-1000000.0f, -1000000.0f, -1000000.0f, 1.0f);    // empty-bounds maximum
sVector4 gLuminanceWeights(0.299f, 0.587f, 0.114f, 0.0f);            // luminance weights of r, g, b
sVector4 gLuminanceWeightsByte(0.299f * (1.0f / 255.0f), 0.587f * (1.0f / 255.0f), 0.114f * (1.0f / 255.0f), 0.0f);    // luminance weights for byte channels (0..255)

// float palette: black, three greys, white, translucent grey, red, green, blue, yellow, magenta, cyan
static sVector4 sColourFloatBlack(0.0f, 0.0f, 0.0f, 1.0f);
static sVector4 sColourFloatDarkGrey(0.25f, 0.25f, 0.25f, 1.0f);
static sVector4 sColourFloatGrey(0.5f, 0.5f, 0.5f, 1.0f);
static sVector4 sColourFloatLightGrey(0.75f, 0.75f, 0.75f, 1.0f);
static sVector4 sColourFloatWhite(1.0f, 1.0f, 1.0f, 1.0f);
static sVector4 sColourFloatTranslucentGrey(0.5f, 0.5f, 0.5f, 0.25f);
static sVector4 sColourFloatRed(1.0f, 0.0f, 0.0f, 1.0f);
static sVector4 sColourFloatGreen(0.0f, 1.0f, 0.0f, 1.0f);
static sVector4 sColourFloatBlue(0.0f, 0.0f, 1.0f, 1.0f);
static sVector4 sColourFloatYellow(1.0f, 1.0f, 0.0f, 1.0f);
static sVector4 sColourFloatMagenta(1.0f, 0.0f, 1.0f, 1.0f);
static sVector4 sColourFloatCyan(0.0f, 1.0f, 1.0f, 1.0f);

// byte palette (sbss): the same twelve colours; kColourByteBlack is the clear colour, gProbeColour is white
sU8ColorInit kColourByteBlack(0, 0, 0, 255);
sU8ColorInit kColourByteDarkGrey(64, 64, 64, 255);
sU8ColorInit kColourByteGrey(128, 128, 128, 255);
sU8ColorInit kColourByteLightGrey(192, 192, 192, 255);
sU8ColorInit gProbeColour(255, 255, 255, 255);
sU8ColorInit kColourByteTranslucentGrey(128, 128, 128, 64);
sU8ColorInit kColourByteRed(255, 0, 0, 255);
sU8ColorInit kColourByteGreen(0, 255, 0, 255);
sU8ColorInit kColourByteBlue(0, 0, 255, 255);
sU8ColorInit kColourByteYellow(255, 255, 0, 255);
sU8ColorInit kColourByteMagenta(255, 0, 255, 255);
sU8ColorInit kColourByteCyan(0, 255, 255, 255);

// word palette
static sColourWord sColourWordBlack(0, 0, 0, 255);
static sColourWord sColourWordDarkGrey(64, 64, 64, 255);
static sColourWord sColourWordGrey(128, 128, 128, 255);
static sColourWord sColourWordLightGrey(192, 192, 192, 255);
static sColourWord sColourWordWhite(255, 255, 255, 255);
static sColourWord sColourWordTranslucentGrey(128, 128, 128, 64);
static sColourWord sColourWordRed(255, 0, 0, 255);
static sColourWord sColourWordGreen(0, 255, 0, 255);
static sColourWord sColourWordBlue(0, 0, 255, 255);
static sColourWord sColourWordYellow(255, 255, 0, 255);
static sColourWord sColourWordMagenta(255, 0, 255, 255);
static sColourWord sColourWordCyan(0, 255, 255, 255);

// second float palette
static sVector4 sColourFloat2Black(0.0f, 0.0f, 0.0f, 1.0f);
static sVector4 sColourFloat2DarkGrey(0.25f, 0.25f, 0.25f, 1.0f);
static sVector4 sColourFloat2Grey(0.5f, 0.5f, 0.5f, 1.0f);
static sVector4 sColourFloat2LightGrey(0.75f, 0.75f, 0.75f, 1.0f);
static sVector4 sColourFloat2White(1.0f, 1.0f, 1.0f, 1.0f);
static sVector4 sColourFloat2TranslucentGrey(0.5f, 0.5f, 0.5f, 0.25f);
static sVector4 sColourFloat2Red(1.0f, 0.0f, 0.0f, 1.0f);
static sVector4 sColourFloat2Green(0.0f, 1.0f, 0.0f, 1.0f);
static sVector4 sColourFloat2Blue(0.0f, 0.0f, 1.0f, 1.0f);
static sVector4 sColourFloat2Yellow(1.0f, 1.0f, 0.0f, 1.0f);
static sVector4 sColourFloat2Magenta(1.0f, 0.0f, 1.0f, 1.0f);
static sVector4 sColourFloat2Cyan(0.0f, 1.0f, 1.0f, 1.0f);
