// The movie player (cMoviePlayer): plays a THP movie through the THPPlayer library, fitted to the
// screen. The global is made by create() and freed by destroy().
#ifndef GAME_CMOVIEPLAYER_H
#define GAME_CMOVIEPLAYER_H

#include "game/gtypes.h"

class cMoviePlayer {
public:
    cMoviePlayer();
    static void* operator new(u32);
    static void operator delete(void*);
    static void setVolume(f32);                                             // volume, 0..1
    static f32 getVolume();
    static void create();
    static void destroy();
    int open();
    int isOpen();
    void close();
    int play(const char*, const char*, s8, u8);                             // folder, name, audio track, letterbox
    int stopMovie();
    void stop();
    int isStopped();                                                        // closed or open, not playing
    void update();
    void draw();
    void pause();
    void resume();
    void suspend();
    void restartSuspendTimer();

  s32 mMode;               // 0 closed, 1 open, 2 playing
  u8 pad_04[4];
  void* mBuffer;           // THPPlayer's work memory, key 'VDRB' of the scoped allocator
  u32 mX;                  // the picture's rectangle on the screen (fitted by fitToScreen)
  u32 mY;
  u32 mWidth;
  u32 mHeight;
  u8 mPlaying;             // set when play() has started the movie, cleared by stopMovie()
  u8 pad_1D[3];
  s32 mFrame;              // frame drawn last (-1 before the first); Lua GetFrameNum returns it
  s32 mTotalFrames;        // GetTotalFrames
  f32 mSecondsPerFrame;    // 1 / frame rate
  u8 mLetterbox;           // play()'s last argument: 1 fits a 16:9 picture into a 4:3 screen by its height
  u8 pad_2D[3];
  s64 mSuspendTime;        // OSGetTick when suspend() (or restartSuspendTimer()) last ran
  u8 mSuspended;           // set by suspend(); draw() resumes the movie a second later
  u8 mPaused;              // THPPlayer is paused by pause()
  u8 pad_3A[6];

private:
    u32 buildPath(char*, u32, const char*, const char*);                    // path, size, folder, name
    void fitToScreen(u8, u32);                                              // letterbox, frame rate
    void restoreVideo();
};

extern cMoviePlayer* gMoviePlayer;

#endif
