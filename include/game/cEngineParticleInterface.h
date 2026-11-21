// The effect engine's middle class: the engine's
// services on this platform: its memory (a Doug Lea heap), time, text files, the camera's matrices and the objects it
// loads by name. It overrides most of the root's virtuals and adds its own; the leaf (cEffectPlatform) overrides some again.
#ifndef GAME_CENGINEPARTICLEINTERFACE_H
#define GAME_CENGINEPARTICLEINTERFACE_H

#include "game/cParticleInterface.h"
#include "game/sVector4.h"
#include "game/sTequilaAxes.h"

class cTequilaModel;
class cTequilaVertexBuffer;
class cTequilaTexture;
struct sTequilaHeap;

class cEngineParticleInterface : public cParticleInterface {
public:
    cEngineParticleInterface();
    // The class's operators remember the size of the object and hand it back to the heap
    static void* operator new(unsigned long);
    static void operator delete(void*);

    virtual ~cEngineParticleInterface();
    virtual int init();                            // initialises the engine (heap, time, root), 0 when the root fails
    virtual void shutdown();                           // shuts it down
    virtual bool update(f32, int);                  // adds the time since the last call, then the root's update
    virtual void render();
    virtual void beginParticleDraw();
    virtual void beginMeshDraw();
    virtual void endMeshDraw();
    virtual cTequilaTexture* createTexture(const char*);      // makes a texture-like object from a file name
    virtual cTequilaModel* createModel(const char*);      // makes another from a file name
    virtual void reloadTextures();                          // empty
    virtual void destroyTexture(cTequilaTexture*);             // delete
    virtual void destroyModel(cTequilaModel*);
    virtual cTequilaVertexBuffer* createVertexBuffer(int);
    virtual void destroyVertexBuffer(cTequilaVertexBuffer*);
    virtual int getVertexBufferSize() { return 0x80; }
    virtual void setAdditiveBlend();
    virtual void setAlphaBlend();
    virtual void applyEffectMode(int);
    virtual sVector4* getCameraPosition();                     // the camera position
    virtual sTequilaAxes* getCameraAxesByColumn();                 // the camera axes by columns
    virtual sTequilaAxes* getCameraAxesByRow();                 // the camera axes by rows
    virtual int getViewIndex() { return mViewId; }        // the view id
    virtual f32 getTerrainHeight(const sVector4*);            // terrain height at x, z
    virtual int openFile(const char*);                // opens a text file
    virtual int isEndOfFile();
    virtual int readLine(char*, int);                 // reads a line
    virtual void rewindFile();                          // empty
    virtual void closeFile();                          // closes the text file
    virtual const char* getParticleDirectory();
    virtual int findCommand(const char*);
    virtual int startNamedCommand(void*, const sVector4*, const sTequilaAxes*);  // (object, position, rotation) a matrix for the engine
    virtual int startCommand(void*, const sVector4*, const sTequilaAxes*);  // the same for the other command
    virtual void stopCommand(int);                       // empty
    virtual f32 getTime();
    virtual f32 getInterpolationAlpha();
    virtual void* alloc(u32);
    virtual void free(void*);
    virtual void* allocDynamic(u32);
    virtual void freeDynamic(void*);
    virtual int getParticlesPerBlock() { return 0x200; }
    virtual int getBlockCount() { return 4; }
    virtual void reportError(const char*);
    virtual void logMessage(const char*);
    virtual int isSpawnBlocked();
    virtual int loadParticleFile(int, int);                   // (file, size) loads an effect file
    virtual int getHeapSize();
    virtual int getHeapUsed();
    virtual int getDrawBufferSize();
    virtual int executeNamedCommand(void*, void*);
    virtual int executeCommand(void*, void*);
    virtual void updateCamera();
    virtual void endRender();
    virtual void endParticleDraw();

  s32 mFile;                           // text file handle, -1 none
  u32 mFileSize;
  s32 mMemoryFile;                     // a file read into memory by openMemoryFile, -1 none; the text file functions take it over
  sTequilaAxes mAxesByColumn;          // set from the view's camera
  sTequilaAxes mAxesByRow;
  sVector4 mPosition;
  sTequilaHeap* mpHeap;
  u32 mHeapUsed;                       // bytes of the live blocks of the heap
  f32 mTime;                           // seconds, summed by update
  u32 mLastTick;
  s32 mViewId;                         // getViewIndex answers with it; set from the current view
};

#endif
