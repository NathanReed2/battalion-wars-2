#ifndef GAME_CFONTTABLE_H
#define GAME_CFONTTABLE_H

#include "game/gtypes.h"
#include "game/version.h"

struct sFont;
#if BUILD_VERSION == BW2_JP
struct cLevelDescription;
#endif

class cFontTable {
public:
#if BUILD_VERSION == BW2_JP
    void load(const char* name, bool frontend);        // JP: one font file, the other slots copies of it
    void loadForMission(cLevelDescription* mission, bool frontend);  // JP: the fonts named after the mission
    static void loadMovieFont(char* path, bool);       // JP: a movie's own font, named as its .str file
    static void releaseMovieFont();                    // JP
    static sFont* getMovieFont();                      // JP
#else
    void load();
#endif
    void unload();
    sFont* getFont(u32 index) const { return static_cast<sFont*>(mpFonts[index]); }

  void* mpFonts[5];
};

extern cFontTable gFontTable;

#endif
