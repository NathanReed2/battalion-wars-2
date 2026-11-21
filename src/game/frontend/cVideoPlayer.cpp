// The movie player.
#include "game/version.h"
#include "game/net/cGame.h"
#include "game/net/cVideoPlayer.h"
#include "game/net/cMoviePlayer.h"
#include "game/net/cSaveData.h"
#include "game/net/libc.h"
#include <stdio.h>
#include "game/cSceneRenderer.h"
#include "game/cFontTable.h"

// ---- the movie player ----

cVideoPlayer::cVideoPlayer() {
    mTestMovie = 0;
    mMode = 0;
    mPaused = 0;
}

#if BUILD_VERSION == BW2_EU
#define ENGLISH_STRINGS "UK"         // EU: the PAL disc's English movie strings are <name>_*_UK.str
#else
#define ENGLISH_STRINGS "English"
#endif

// the strings of a movie are "<name>_subtitles_<language>.str" and "<name>_captions_<language>.str"
void cVideoPlayer::load(const char* name) {
    char language[16];
    char path[256];
    strcpy(mName, name);
    mTestMovie = 8;
    switch (gGame.mLanguage) {
        case 0:
            sprintf(language, ENGLISH_STRINGS);
            break;
        case 1:
            sprintf(language, "French");
            break;
        case 2:
            sprintf(language, "German");
            break;
        case 3:
            sprintf(language, "Spanish");
            break;
        case 4:
            sprintf(language, "Italian");
            break;
        case 5:
            sprintf(language, "Japanese");
            break;
        default:
            sprintf(language, ENGLISH_STRINGS);
            break;
    }
    sprintf(path, "%s_subtitles_%s.str", name, language);
    loadStrings(path, 0);
    sprintf(path, "%s_captions_%s.str", name, language);
    loadStrings(path, 1);
#if BUILD_VERSION == BW2_JP
    sprintf(path, "%s.str", name);
    cFontTable::loadMovieFont(path, 1);             // JP: the font for the movie's Japanese text
#endif
}

void cVideoPlayer::setPaused(u32 paused) {
    if (mPaused == paused || mMode == 0) {
        return;
    }
    if (paused) {
        gMoviePlayer->pause();
    } else {
        gMoviePlayer->resume();
    }
    mPaused = paused;
}

void cVideoPlayer::update(u32 paused) {
    if (mMode == 0) {
        if (gMoviePlayer->isOpen()) {
            gMoviePlayer->stop();
            gMoviePlayer->close();
#if BUILD_VERSION == BW2_JP
            cFontTable::releaseMovieFont();
#endif
        }
        return;
    }
    if (!gMoviePlayer->isOpen()) {
        gMoviePlayer->open();
        if (gMoviePlayer->isOpen()) {
            switch (mTestMovie) {
                case 0:
                    strcpy(mName, "testMovie1");
                    break;
                case 1:
                    strcpy(mName, "testMovie1");
                    break;
                case 2:
                    strcpy(mName, "testMovie2");
                    break;
                case 3:
                    strcpy(mName, "testMovie3");
                    break;
                case 4:
                    strcpy(mName, "testMovie4");
                    break;
                case 5:
                    strcpy(mName, "testMovie5");
                    break;
                case 6:
                    strcpy(mName, "testMovie6");
                    break;
                case 7:
                case 8:
                    break;
            }
            u32 volume = gSaveData.mOptions.mVolume0;
            cMoviePlayer::setVolume((f32)volume / 31.0f);
            strcmp(mName, "BW_Title");  // result unused
            gMoviePlayer->play("data/video", mName, -1, 1);
        } else {
            return;
        }
    }
    if (paused && !mPaused) {
        gMoviePlayer->pause();
        mPaused = 1;
    } else if (!paused && mPaused) {
        gMoviePlayer->resume();
        mPaused = 0;
    }
    gMoviePlayer->update();
    if (!gMoviePlayer->isStopped()) {
        return;
    }
    if (mMode == 1) {
        gMoviePlayer->stop();
        gMoviePlayer->close();
        mMode = 0;
#if BUILD_VERSION == BW2_JP
        cFontTable::releaseMovieFont();
#endif
    } else {
        gMoviePlayer->stop();
        strcmp(mName, "BW_Title");  // result unused
        gMoviePlayer->play("data/video", mName, -1, 1);
        gMoviePlayer->update();
    }
}

void cVideoPlayer::draw() {
    if (mMode != 0 && gMoviePlayer->isOpen()) {
        gSceneRenderer.drawStringDebugFrame();
    }
}

void cVideoPlayer::setMode(int mode) {
    mMode = mode;
    if (mode == 0) {
        gMoviePlayer->stop();
        gMoviePlayer->close();
#if BUILD_VERSION == BW2_JP
        cFontTable::releaseMovieFont();
#endif
        freeStrings();
    }
}

cVideoPlayer gVideoPlayer;
