// Base of the streamed-audio player; only the virtuals cStreamedAudioPlayer overrides or defines
// are typed.
#ifndef GAME_CSTREAMEDAUDIOPLAYERBASE_H
#define GAME_CSTREAMEDAUDIOPLAYERBASE_H

#include "game/gtypes.h"

class cStreamedAudioPlayerBase {
public:
    cStreamedAudioPlayerBase();
    virtual ~cStreamedAudioPlayerBase();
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
    virtual void setValue(int value);       // defined in cStreamedAudioPlayer
    virtual int getValue();                 // defined in cStreamedAudioPlayer
    virtual bool playStereoStream(const char* path, const char* name);
    virtual void startStereoVoices();
    virtual void stopStereo();
    virtual int isStereoReady();
    virtual int isStereoFinished();

  int mValue;
};

#endif
