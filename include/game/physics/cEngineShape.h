// The engine (PhysX) shape as the game sees it: a cAgeiaShape's mpShape, the actor's first shape,
// the shapes of a contact stream pair. Its own header so cAgeiaBody.cpp needs no cPhysHandle.h.
#ifndef GAME_PHYSICS_CENGINESHAPE_H
#define GAME_PHYSICS_CENGINESHAPE_H

#include "game/gtypes.h"
#include "game/sVector3.h"

class cEngineActor;

struct sMat33 {
    f32 m[9];
};

// an engine shape
class cEngineShape {
public:
    virtual void s0();
    virtual cEngineActor* getActor();
    virtual void s2();
    virtual void s3();
    virtual void s4();
    virtual void setFlag(u32 flag, int on);
    virtual void s6();
    virtual void s7();
    virtual void s8();
    virtual void s9();
    virtual void s10();
    virtual void s11();
    virtual void s12();
    virtual void s13();
    virtual void setGlobalPosition(const sVector3* v);
    virtual void setGlobalOrientation(const sMat33* m);
    virtual void s16();
    virtual sVector3 getGlobalPosition() const;
    virtual sMat33 getGlobalOrientation() const;
    virtual void s19();
    virtual void s20();
    virtual void setSkinWidth();

    void setUserData(int value);
    int getUserData();

  void* mpUserData;          // the shape interface's userData: cAgeiaShape's value, a height tile's record
};

#endif
