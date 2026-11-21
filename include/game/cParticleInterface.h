// The root of the effect engine classes.
#ifndef GAME_CPARTICLEINTERFACE_H
#define GAME_CPARTICLEINTERFACE_H

#include "game/gtypes.h"

class cEffectHandle;
class cEffectPlatform;
class cEngineParticleInterface;

class cTequilaModel;
class cTequilaVertexBuffer;
class cTequilaTexture;
struct sTequilaAxes;
struct sVector4;

class cParticleInterface {
public:
    cParticleInterface();
    virtual ~cParticleInterface();
    virtual int init();
    virtual void shutdown();
    virtual bool update(f32, int);                   // (amount, flag); true while instances run
    virtual void render();
    virtual void beginParticleDraw();
    virtual void endParticlePass() {}
    virtual void beginMeshDraw();
    virtual void endMeshDraw();
    virtual void advanceFrame();
    virtual void sortParticles();
    virtual void beginFrame() {}
    virtual cTequilaTexture* createTexture(const char*) = 0;  // the objects made from a file name (cEngineParticleInterface)
    virtual cTequilaModel* createModel(const char*) = 0;
    virtual void reloadTextures() = 0;
    virtual void destroyTexture(cTequilaTexture*) = 0;
    virtual void destroyModel(cTequilaModel*) = 0;
    virtual cTequilaVertexBuffer* createVertexBuffer(int) = 0;
    virtual void destroyVertexBuffer(cTequilaVertexBuffer*) = 0;
    virtual int getVertexBufferSize();
    virtual void setAdditiveBlend() = 0;
    virtual void setAlphaBlend() = 0;
    virtual void applyEffectMode(int) = 0;
    virtual sVector4* getCameraPosition() = 0;
    virtual sTequilaAxes* getCameraAxesByColumn() = 0;
    virtual sTequilaAxes* getCameraAxesByRow() = 0;
    virtual u32 getViewCount() = 0;
    virtual void* getViewPosition(u32) = 0;
    virtual f32 getNearestViewDistanceSq(const sVector4*);
    virtual int getViewIndex() = 0;
    virtual f32 getWaterLevel() = 0;
    virtual f32 getTerrainHeight(const sVector4*) = 0;
    virtual int openFile(const char*) = 0;
    virtual int isEndOfFile() = 0;
    virtual int readLine(char*, int) = 0;
    virtual void rewindFile() = 0;
    virtual void closeFile() = 0;
    virtual const char* getParticleDirectory();
    virtual int findCommand(const char*);
    virtual int startNamedCommand(void*, const sVector4*, const sTequilaAxes*);
    virtual int startCommand(void*, const sVector4*, const sTequilaAxes*);
    virtual void stopCommand(int);
    virtual void stopAllCommands() {}
    virtual f32 getTime() = 0;
    virtual f32 getInterpolationAlpha() = 0;
    virtual void* alloc(u32) = 0;
    virtual void free(void*) = 0;               // frees the block
    virtual void* allocDynamic(u32);
    virtual void freeDynamic(void*);
    virtual int getParticlesPerBlock();
    virtual int getBlockCount();
    virtual void reportError(const char*);
    virtual void logMessage(const char*) = 0;         // shows the message
    virtual int isSpawnBlocked() = 0;
    virtual int isDrawEnabled() { return 1; }
    virtual int getStripVertexCapacity() { return 0x32; }
  u8 mbDrawParticleLists;                   // set by cEffectManager's constructor
  u8 mbAdvanceFrame;                   // cleared by the constructor
  u8 mbSortParticles;                   // cleared by the constructor
  u8 pad_07;
  u32 mpStripVerticesA;                  // cleared by the constructor and by shutdown
  u32 mpStripVerticesB;
  u32 mStripCountA;                  // cleared by the constructor
  u32 mStripCountB;
};

extern "C" {
const char* tequilaGetDefinitionName(cEffectPlatform*, int index);
f32 tequilaGetDefinitionLength(cEffectPlatform*, int index);
int tequilaCountDefinitions(cEngineParticleInterface*);
int tequilaFindDefinition(cEffectPlatform*, const char* name);
int tequilaGetFirstDefinition(cEffectPlatform*);
int tequilaLoadParticleFile(cEngineParticleInterface*, const char* name, int flag);
void particleInterfaceSetModeFilter(int a, int b);
void tequilaInterpolateEffects(cEffectPlatform* engine);
void tequilaSetDrawMode(int mode);
void tequilaSetFlaggedNodesOnly(int value);
void tequilaStartEffect(cEffectPlatform*, int index, cEffectHandle* handle, const sVector4* position, int a, int b);
}

#endif
