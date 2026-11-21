// An object of the effect engine made from a file name by cEngineParticleInterface: a model with
// its resource. Its constructor splits the path and loads by
// the name.
#ifndef GAME_CTEQUILAMODEL_H
#define GAME_CTEQUILAMODEL_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/tequilaAlloc.h"

class cModelInstance;
class cNodeHierarchy;
struct sTequilaAxes;

class cTequilaModel : public sTequilaAllocated {
public:
    cTequilaModel(const char* path);
    virtual ~cTequilaModel();
    virtual const char* getName();                    // the name; cTequilaMesh::writeProperties writes its result as property 0x88
    virtual f32 getSize();                            // the size of the resource, 0 without
    virtual sVector4* getCenter();                      // the point the constructor took from the resource
    virtual void draw(const sVector4*, const sTequilaAxes*, const void*);  // (position, rotation, ?) places the model and draws it
    static void operator delete(void*);             // the destructor calls the engine's free

  cModelInstance* mpModel;               // made from the resource; 0 without one
  cNodeHierarchy* mpResource;          // the resource for the name
  char mName[0x20];                    // getName hands its address out
  sVector4 mPoint;                     // the resource's first three floats, w 0
};

extern "C" {
void tequilaBeginModelDraw();  // cTequilaModel
void tequilaEndModelDraw();  // cTequilaModel
}

#endif
