// Reflected class: the base of every object placed in the world. Bases: cObject, then cHitTestInterface,
// cRenderableInterface, cHandleOwner and cMsgQueue.
#ifndef GAME_CWORLDOBJECT_H
#define GAME_CWORLDOBJECT_H

#include "game/cObject.h"
#include "game/cAnimatedModel.h"
#include "game/cHandleOwner.h"
#include "game/cHitTestInterface.h"
#include "game/cRenderableInterface.h"
#include "game/net/cMsgQueue.h"
#include "game/sVector4.h"
#include "game/sU8ColorInit.h"

class cCheckpointVisitor;

struct cProbeHit;

class cAnimatedModel;
class cGroundProbe;
class cNodeHierarchy;
class cWorldObjectPoolEntry;
class cAttachedWeapon;
struct cObjectId;
struct sVector2;
struct sVector3;
struct sAreaCylinder;
struct sSegment;
struct sSphere;
class cTypeList;
struct sProbeQuery;

struct sMatrix;
class cWorldObject : public cObject, public cHitTestInterface, public cRenderableInterface, public cHandleOwner, public cMsgQueue {
public:
    REFLECT_DECLARE(cWorldObject)
    REFLECT_DECLARE_SUPER(cWorldObject)
    static cTypeList sBaseTypes;
    static sU8ColorInit sLightColour;       // the light colour a new object starts with (127, 127, 127, 255)
    cWorldObject();

    // overrides of cObject's virtuals
    virtual ~cWorldObject();
    virtual sProbeBody* getTransformBody() { return reinterpret_cast<sProbeBody*>(this); }           // returns this
    virtual sProbeBody* getBody();          // the object itself
    virtual cHitTestInterface* getHitTestInterface() { return this; }         // the hit-test base
    virtual int isTankCrushable();                   // the model's shape flag 0x01000000

    // new virtuals
    virtual int getId();                   // returns mId
    virtual cRenderableInterface* findRenderable() { return this; }         // the renderable base, null-tested
    virtual cRenderableInterface* getRenderableBase() { return this; }         // the same
    virtual cRenderableInterface* getRenderable() { return this; }         // the renderable base, null-tested
    virtual cAnimatedModel* getCollisionModel() { return mpModel; }       // mpModel; its radius adds to the reach
    virtual cAnimatedModel* getModel();     // mpModel
    virtual void setModel(cAnimatedModel* model) { mpModel = model; }   // sets mpModel
    virtual void draw();                  // draws the model unless the current view excludes it
    virtual void setPolynodeDisplayListCommand(int);  // passes the model node's display list command to polynodeSetDisplayListCommand
    virtual int onUpdate();                   // returns 1
    virtual int getDrawKey();                   // the type code 0x10000000
    virtual int getUpdateKey();                   // the type code 0x10000000
    virtual void clearChangedFlags();                  // mFlags &= ~0x280
    virtual bool hasChanged();                  // mFlags bit 0x80
    virtual u8 getLifeState() { return 0; }                    // returns 0
    virtual f32 getModelRadius();                   // the model's radius
    virtual u8 getLodLevel();                    // the smaller of the model's two LOD bytes
    // distances to something (the length, then its square; the XZ forms measure on the ground plane)
    virtual f32 getDistanceToId(const cObjectId*) const; // the object with the id, -1 if none
    virtual f32 getDistanceToObject(cWorldObject*) const;
    virtual f32 getDistanceToPoint(const sVector4*) const;
    virtual f32 getDistanceToPoint3(const sVector3*) const;
    virtual f32 getDistanceXZToPoint(const sVector4*) const;
    virtual f32 getDistanceXZToPoint2D(const sVector2*) const;
    virtual f32 getDistanceSqToId(const cObjectId*) const;
    virtual f32 getDistanceSqToObject(cWorldObject*) const;
    virtual f32 getDistanceSqToPoint(const sVector4*) const;
    virtual f32 getDistanceSqToPoint3(const sVector3*) const;
    virtual f32 getDistanceSqXZToPoint(const sVector4*) const;
    virtual f32 getDistanceSqXZToPoint2D(const sVector2*) const;
    virtual int alignToGround(cGroundProbe*);      // writes the probe's start and aim
    virtual void updateLighting();                  // empty
    virtual void applyExplosionLight();                  // empty
    virtual int isLineClearTo(sVector4*, u32);       // nothing in the way from the object to the point (the groups' mask)
    virtual f32 getRayHitHeight(sProbeQuery*);               // the ray's hit height in the object, -1 if none (sProbeBody::rayDistance)
    virtual void setPlacement(const sMatrix*);            // takes the placement matrix
    virtual int getModelCentre(sVector4*);
    virtual int getAimPoint(sVector4* position, cAttachedWeapon*, int) { return getModelCentre(position); }    // writes the model centre to the vector
    virtual f32 getBoundingRadius() {
        if (getModel()) {
            return getModel()->mBoundingRadius;
        }
        return 0.0f;
    }                           // the model's radius through getModel, 0 without one
    virtual bool reachesCylinder(const sAreaCylinder*, const void*, f32*);
    virtual bool touchesSphere(const sSphere*, const sVector4* hit);   // the sphere touches the model
    virtual bool hitsSegment(const sSegment*, const void*, bool, sVector4*);   // the segment hits the model
    virtual void vanish();
    virtual int saveCheckpoint(s8) { return 1; }                // returns 1 (checkpoint save; checkpointSave walks the object lists)
    virtual int restoreCheckpoint(s8) { return 1; }                // returns 1 (checkpoint restore; checkpointRestore)
    virtual u8* getGroundLightColour();                  // returns kColourByteGrey
    virtual int blocksPathfinding() { return 0; }                  // returns 0
    virtual void refreshPathBlocking() {}                 // empty
    virtual int drawsReflection();                  // miWorldObjFlags & 1

    // called by cIncidental
    f32 traceGround(cGroundProbe*);                 // starts the probe at mPosition, then traces (cGroundProbe::trace)
    f32 getGroundHeight();                          // a probe at mPosition's x and z; its hit height, -1 if none
    void setModelFromResource(const cNodeHierarchy*);     // builds the model of the resource, replaces the old one

    const sVector4& getPosition() const { return mPosition; }

  u8 pad_2C[0x4];
  sVector4 mRight;             // the placement matrix is mRight, mUp, mForward, mPosition (passed to the world with the model); reflected "Mat" sMatrix4x4
  sVector4 mUp;
  sVector4 mForward;           // the facing
  sVector4 mPosition;          // the range, area and teleport bindings; y is added to the ground
  u8 mLightColour[4];       // objectSetLightColourFromColour stores the ground light's colour here
  s8 mCheckpointId;
  u8 mbTileGridStale;                 // when set (and the zone set's flag is), it is cleared and tileGridVisitObject runs
  u8 pad_76[0x2];
  u32 miWorldObjFlags;       // "miWorldObjFlags"; bit 0 is eWORLDOBJ_FLAG_DRAW_REFLECTION
  cAnimatedModel* mpModel;   // the animated model (getModel's)
  cWorldObjectPoolEntry* mpPoolItem;  // worldObjectSetPoolItem makes it (on) or deletes it (off)
};

extern "C" {
f32 objectProbeGroundHeight(cWorldObject* object);
void renderApplySunAmbient();
void objectSetLightColourFromProbeHit(cWorldObject* object, f32 strength, f32 blend, cProbeHit* hit);
void worldObjectSetPoolItem(cWorldObject* object, int on);
f32 objectProbeTerrainHeight(cWorldObject* object, cProbeHit* hit);
void objectSetDefaultLightColour(cWorldObject* object);  // cWorldObject
bool checkpointVisitObjects(cCheckpointVisitor* visitor);
void colourMakeShadeAndTint(u8* out, const u8* colour, f32 strength, f32 blend);  // cWorldObject
int checkpointSave(s8 checkpoint);
void checkpointRestore(s8 checkpoint);
void objectVisitTileGridIfFlagged(cWorldObject* object);
}

#endif
