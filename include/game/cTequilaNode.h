// The abstract base of the Tequila effect graph's nodes (the particle editor's building blocks).
// The 15 leaf classes answer getTypeName and getTypeShortName with the node's
// name and short name ("Emitter" / "EMIT", ...) and getType with its type (1-15). The base itself is never
// constructed: the leaves' constructors set the members below.
#ifndef GAME_CTEQUILANODE_H
#define GAME_CTEQUILANODE_H

#include "game/gtypes.h"
#include "game/tequilaAlloc.h"
#include "game/sTequilaParticle.h"

class cTequilaTrail;
struct sTequilaFrame;
struct sTequilaParam;
struct sTequilaParticle;
struct sVector4;

struct sTequilaReader;
struct sTequilaWriter;
struct sTequilaNodeList;

extern sTequilaNodeList* gTequilaDefaultNodeSet;             // the manager the nodes register with

class cTequilaNode;
extern "C" void tequilaNodeSetMode(cTequilaNode*, int);
extern "C" bool tequilaNodeIsEmitterTimelineOrFrame(cTequilaNode*);
extern "C" bool tequilaNodeIsDrawnInCurrentMode(const cTequilaNode*);
extern "C" void tequilaSetModeFilter(int, int);              // (compare, mode): stores them in gTequilaModeFilterCompare and gTequilaModeFilterMode
extern "C" void tequilaNodeAppendParticle(cTequilaNode*, sTequilaParticle*);
extern "C" void tequilaNodeRemoveParticle(cTequilaNode*, sTequilaParticle*);

class cTequilaNode : public sTequilaAllocated {
public:
    cTequilaNode();                                                 // the start of every leaf constructor
    virtual ~cTequilaNode() {}
    virtual int getType() = 0;                                                   // the node's type: 1 sprite ... 15
    virtual const char* getTypeName() = 0;                                           // the node's name
    virtual const char* getTypeShortName() = 0;                                           // its short name
    virtual void removeReferenceTo(cTequilaNode*) {}                                       // forget a node (clears the references to it)
    virtual cTequilaNode* getReferencedNode(int) { return 0; }                             // the nth node it refers to
    virtual u32 getDrawFlags();
    virtual void setMode(int mode);
    virtual void markRenderInReflection();
    virtual int readProperties(sTequilaReader*) = 0;                                    // reads the node's properties from a file
    virtual void writeProperties(sTequilaWriter*) = 0;                                  // writes them
    virtual void startParticle(sTequilaParticle*) = 0;                                // starts a particle
    virtual int updateParticle(sTequilaParticle* p);                   // updates a particle
    virtual void drawParticle(sTequilaParticle*) = 0;
    virtual void modifyParticle(sTequilaParticle*);
    virtual void moveParticle(sTequilaParticle*, f32);                             // the emitter calls it with the particle and 0.0
    virtual int releaseUserData(sTequilaParticle*) { return 1; }
    virtual void cullParticle(sTequilaParticle*);
    virtual cTequilaNode* pickChild();
    virtual int getNumParticles();
    virtual void placeParticle(sTequilaParticle*, int, int, f32);
    virtual void addPoint(sTequilaParticle*, const sVector4*, const sVector4*, f32) {}   // the trail adds a point: particle, position, optional second vector, the particle's size scale
    virtual void dropOldestPoint(sTequilaParticle*) {}
    virtual void stopParticle(sTequilaParticle* p);
    virtual f32 getVelocityYChange(sTequilaParticle*);
    virtual int getPointCount(sTequilaParticle*) { return 0; }
    virtual void convertFromVersion1() {}
    virtual void finishLoading() {}
    virtual sTequilaNodeList* getNodeList();
    virtual void updateParticles();                                    // updates the particles, ORs the results
    virtual void drawParticles(int dueOnly);                           // calls drawParticle for the particles that are due
    virtual void drawDebug() {}

    static void operator delete(void* block) { tequilaFree(block); }

  char mName[0x32];            // the writers store a reference to a node as this name (tequilaWriteNodeName)
  u8 mFlags;
  u8 pad_37;
  cTequilaNode* mpNext;        // the chain of definitions sorted by name
  cTequilaNode* mpSetPrev;     // the chain inside a node list
  cTequilaNode* mpSetNext;
  cTequilaNode* mpIterNext;
  u32 mMarkFlags;
  u32 mLiveCount;
  sTequilaParticle* mpTail;    // the particle list: added at the tail, removed anywhere
  sTequilaParticle* mpHead;
  sTequilaParticle* mpUpdateTail;   // updateParticles starts here and follows the prev links
  u32 mSorted;                  // bit 0 read and written as property 0x4E, "Sorted" (tequilaGetParameterName)
  int mMode;
  u32 mDrawFlags;              // 1 << mode; the bit of gDrawMode is tested
};

extern "C" {
bool tequilaFrameIsStopping(sTequilaFrame* frame);
f32 tequilaComputeClampedFraction(f32 x, f32 lo, f32 hi);
f32 tequilaComputeVec3Length(const sVector4* v);
f32 tequilaEvaluateParam(sTequilaParam* param, sTequilaParticle* particle, f32 time);  // cTequilaNode
f32 tequilaFastSqrt(f32 x);
s32 tequilaFrameGetCount(sTequilaFrame* frame);
sVector4* tequilaVec4Make(sVector4* v, f32 x, f32 y, f32 z, f32 w);
sVector4* tequilaVec4MakeXyz(sVector4* v, f32 x, f32 y, f32 z);
u16 tequilaFrameGetFlags(sTequilaFrame* frame);
u8* tequilaFrameGetSegment(sTequilaFrame* frame, int index);
u8* tequilaFrameGetSegments(sTequilaFrame* frame);
void tequilaClearVec4(sVector4* v);
void tequilaCopyRows3(sVector4* dst, const sVector4* src);
void tequilaCopyVec4(sVector4* a, const sVector4* b);
void tequilaCopyVec4Pairs(sVector4* a, const sVector4* b);
void tequilaFrameSetTranslation(sTequilaFrame* frame, sVector4* position);
void tequilaLookupSinCos(f32* sine, f32* cosine, f32 angle);
void tequilaRowsInvert(sVector4* out, const sVector4* in);
void tequilaRowsTransformVector(sVector4* out, const sVector4* rows, const sVector4* v);
void tequilaTrailComputeRatios(cTequilaTrail* trail);
void tequilaTrailFreeReusedSegments(cTequilaTrail* trail, sTequilaParticle* particle, int back);
void tequilaVec3AddInPlace(sVector4* a, const sVector4* b);
void tequilaVec3Cross(sVector4* out, const sVector4* a, const sVector4* b);
void tequilaVec3DivideInPlace(sVector4* v, f32 s);
void tequilaVec3Scale(sVector4* d, const sVector4* v, f32 s);
void tequilaVec3ScaleInPlace(sVector4* v, f32 s);
void tequilaVec3Sub(sVector4* d, const sVector4* a, const sVector4* b);
void tequilaVec3SubInPlace(sVector4* a, const sVector4* b);
void vec4DefaultConstructTequila(sVector4*);
}

#endif
