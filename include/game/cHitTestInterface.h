// Interface with five virtuals: cWorldObject's first inner base. Its virtuals carry the names of
// cWorldObject's overriders.
#ifndef GAME_CHITTESTINTERFACE_H
#define GAME_CHITTESTINTERFACE_H

#include "game/gtypes.h"

struct sSphere;
struct sSegment;
struct sAreaCylinder;
struct sVector4;
class cHitTestInterface;

// The hit-test root: the five virtuals, none defined.
class cHitTest {
public:
    virtual cHitTestInterface* getHitTestInterface();
    virtual bool touchesSphere(const sSphere*, const sVector4* hit);
    virtual bool hitsSegment(const sSegment*, const void*, bool, sVector4*);
    virtual bool reachesCylinder(const sAreaCylinder*, const void*, f32*);
    virtual int getHitTestFlags();
};

// Redeclares hitsSegment, touchesSphere, getHitTestInterface and getHitTestFlags (reachesCylinder stays the root's).
class cHitTestInterface : public cHitTest {
public:
    virtual bool hitsSegment(const sSegment*, const void*, bool, sVector4*);   // the segment hits the model
    virtual bool touchesSphere(const sSphere*, const sVector4* hit);   // the sphere touches the model; the caller's hit is not read
    virtual cHitTestInterface* getHitTestInterface();             // cWorldObject's returns this base (null-tested)
    virtual int getHitTestFlags();                        // returns 0
    // reachesCylinder: the cylinder reaches the model
};

// The same table as a sphere query's callbacks call it: they pass the reported sphere as a second argument, which
// cWorldObject::touchesSphere does not read
class sSphereTest {
public:
    virtual void getHitTestInterface();
    virtual bool touchesSphere(const sVector4* sphere, const sVector4* hit);
};

#endif
