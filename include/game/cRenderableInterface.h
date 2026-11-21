// The renderable interface of the world objects: cWorldObject's second base.
#ifndef GAME_CRENDERABLEINTERFACE_H
#define GAME_CRENDERABLEINTERFACE_H

#include "game/gtypes.h"

class cAnimatedModel;

// The renderable root.
class cRenderable {
public:
    virtual void draw();
    virtual void setModel(cAnimatedModel*);
    virtual int getDrawKey();
    virtual cAnimatedModel* getCollisionModel();
    virtual cAnimatedModel* getModel();
    virtual int getId();
    virtual bool isIndestructible();
    virtual int drawsReflection();
};

class cRenderableInterface : public cRenderable {
public:
    virtual void setModel(cAnimatedModel*);       // cWorldObject's stores it (mpModel)
    virtual int getDrawKey();                       // a type code in bits 28-31
    virtual cAnimatedModel* getModel();         // cWorldObject's returns mpModel
    virtual cAnimatedModel* getCollisionModel();           // cWorldObject's returns mpModel
    virtual int getId();                       // the default returns -1
    virtual bool isIndestructible();                      // false by default
    virtual int drawsReflection();                      // the default returns 0
};

#endif
