// The movie player: plays a movie from "data/video" through the movie object
// and loads its subtitle and caption strings. Lua PlayVideo starts it, cGame::waitForMission runs it.
#ifndef GAME_CVIDEOPLAYER_H
#define GAME_CVIDEOPLAYER_H

#include "game/gtypes.h"

struct cVideoPlayer {
    cVideoPlayer();
    ~cVideoPlayer() {}
    void load(const char* name);            // the movie's name; loads its subtitles and captions
    void setPaused(u32 paused);
    void update(u32 paused);                // one frame; starts the movie, ends it when it is over
    void draw();                            // the debug string frame, while a movie plays
    void setMode(int mode);                 // 0 stops the movie and frees the strings; 1 plays it once, 2 loops it

  s32 mMode;                  // 0 off, 1 play once, 2 loop (update() restarts it when it ends; PlayVideo
                                            // passes 1 or 2); IsVideoFinished tests it, the front end shows no
                                            // overlay while it is set (cSceneRenderer)
  s32 mTestMovie;             // 0-6: testMovie1-6 (debug), 8: the movie named by load()
  char mName[0x100];
  u8 mPaused;
};

extern cVideoPlayer gVideoPlayer;

#endif
