// The font table: loads the mission's fonts and releases them, and its static initialiser.
#include "game/cFont.h"
#include "game/cFontTable.h"
#include "game/net/cGame.h"
#include "game/cLevelLoader.h"
#if BUILD_VERSION >= BW2_JP
#include "game/net/sFont.h"
#include "game/net/game_calls.h"
#include "MSL/string.h"
#endif

cFontTable gFontTable;
static cFont sFonts[5];
static cFont sFontExtra;

static const char* sFontPaths[2] = {"data/font", 0};
#if BUILD_VERSION >= BW2_JP
static bool sMovieFontLoaded;

// JP: one font file, named after the mission; the other slots are copies of it
void cFontTable::load(const char* name, bool frontend) {
    strlen(name);                       // its length is not used
    fontLoadFiles(&sFonts[0], sFontPaths[0], name, 0, 1, 1);
    mpFonts[0] = sFonts[0].mpData;
    for (int i = 1; i < 5; i++) {
        if (!mpFonts[i]) {
            mpFonts[i] = new sFont(*static_cast<sFont*>(mpFonts[0]));
        }
    }
}

// JP
sFont* cFontTable::getMovieFont() {
    return static_cast<sFont*>(sFontExtra.mpData);
}

// JP
void cFontTable::releaseMovieFont() {
    if (sMovieFontLoaded) {
        fontRelease(&sFontExtra);
    }
}

// JP: the font named as the movie's .str file, without the extension
void cFontTable::loadMovieFont(char* path, bool) {
    if (sMovieFontLoaded) {
        releaseMovieFont();
    }
    int i = strlen(path);
    path[--i] = 0;
    path[--i] = 0;
    path[--i] = 0;
    path[--i] = 0;
    if (fontLoadFiles(&sFontExtra, sFontPaths[0], path, 0x33000, 1, 1)) {
        sMovieFontLoaded = true;
    }
}

// JP: the mission's name, without its ".out"
void cFontTable::loadForMission(cLevelDescription* mission, bool frontend) {
    char name[0x40];
    strcpy(name, levelGetMissionName(mission).chars());
    char* extension = strstr(name, ".out");
    extension[0] = 0;
    extension[1] = 0;
    extension[2] = 0;
    extension[3] = 0;
    load(name, frontend);
}
#else
static const char* sFontNamesA[5] = {"Chisel_CN", "Chisel_CN_O", "Chisel_CN_L", "Techno_HB", 0};
static const char* sFontNamesB[5] = {"Chisel_CN", 0, 0, "Techno_HB", 0};

void cFontTable::load() {
    const char** names;
    switch (gGame.mpMissionInfo->mKind) {
    case 0:
    case 1:
        names = sFontNamesA;
        break;
    case 2:
    case 3:
    default:
        names = sFontNamesB;
        break;
    }
    for (int i = 0; i < 5; i++) {
        if (names[i]) {
            fontLoadFiles(&sFonts[i], sFontPaths[0], names[i], 0, 1, 0);
            mpFonts[i] = sFonts[i].mpData;
        } else {
            mpFonts[i] = 0;
        }
    }
    if (mpFonts[4] == 0 && mpFonts[0] != 0) {
        mpFonts[4] = mpFonts[0];
    }
}
#endif

void cFontTable::unload() {
    for (int i = 0; i < 5; i++) {
        fontRelease(&sFonts[i]);
        mpFonts[i] = 0;
    }
}
