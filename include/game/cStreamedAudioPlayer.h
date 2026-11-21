// Streamed audio player: forwards to the global stream object; file names end in "_L.ADP"
// and live under "@os:Data/CompoundFiles/".
#ifndef GAME_CSTREAMEDAUDIOPLAYER_H
#define GAME_CSTREAMEDAUDIOPLAYER_H

#include "game/cStreamedAudioPlayerBase.h"

class cStreamedAudioPlayer : public cStreamedAudioPlayerBase {
public:
    cStreamedAudioPlayer();
    static void operator delete(void*) {}                   // no deleting destructor: instances are globals
    virtual ~cStreamedAudioPlayer();
    virtual float getVolumeScale();
    virtual float getVolume();
    virtual void setVolume(float volume);
    virtual void pauseAll();
    virtual void pauseStereoA();
    virtual void pauseMonoAndStereoA();
    virtual void resumeAll();
    virtual void pauseStereoAndStopMono();
    virtual void resumeStereo();
    virtual int pushPauseAll();
    virtual int pushPauseStereoA();
    virtual int pushPauseMonoAndStereoA();
    virtual int pushResumeAll();
    virtual int pushPauseStereoAndStopMono();
    virtual int pushResumeStereo();
    virtual void removePausedState(s8 value);
    virtual bool playStereoStream(const char* path, const char* name);
    virtual void startStereoVoices();
    virtual void stopStereo();
    virtual int isStereoReady();
    virtual int isStereoFinished();

  char mPath[0x80];
  char mName[0x40];              // file name, then "_L.ADP"
  float mVolume;
};

#endif
