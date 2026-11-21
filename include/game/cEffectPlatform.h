// The effect engine's platform class: cEffectManager makes one and
// calls it through the middle class. It answers the engine's questions about the game: how many views there are, which
// camera each has, where the effect files are, how much memory it may use.
#ifndef GAME_CEFFECTPLATFORM_H
#define GAME_CEFFECTPLATFORM_H

#include "game/cEngineParticleInterface.h"

extern void** gEffectCameraSlot;                         // &mpCamera of the engine

class cEffectPlatform : public cEngineParticleInterface {
public:
    cEffectPlatform() : mpCamera(0) {
        gEffectCameraSlot = &mpCamera;
        *gEffectCameraSlot = 0;
    }
    virtual ~cEffectPlatform();
    virtual int getBlockCount();
    virtual int getParticlesPerBlock();
    virtual int getHeapSize();
    virtual void stopAllCommands();
    virtual f32 getWaterLevel();
    virtual int getViewIndex();
    virtual void* getViewPosition(u32);
    virtual u32 getViewCount();
    virtual void logMessage(const char*);
    virtual void reportError(const char*);
    virtual const char* getParticleDirectory();
    virtual void stopCommand(int);
    virtual int findCommand(const char*);
    virtual int executeNamedCommand(void*, void*);
    virtual int executeCommand(void*, void*);
    virtual int getDrawBufferSize();

    void* mpCamera;                      // answers with its own view instead of a view's; cGUITequilaWidget sets it
};

#endif
