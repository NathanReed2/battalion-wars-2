// A 2D screen sprite (HUD, menus): position,
// size, rotation and scale. Its look comes from an sSpriteBasetype.
#ifndef GAME_CSPRITE_H
#define GAME_CSPRITE_H

#include "game/cEntity.h"
#include "game/sU8Color.h"
#include "game/sU8ColorInit.h"
#include "game/net/sVec2.h"
#include "game/msl_math_calls.h"
#include "game/cObjectCreateArgs.h"
#include "game/sSpriteBasetype.h"

class cTexture;
struct sSpriteBounds;
class cTypeList;
class cViewer;
class sSpriteBasetype;
class sVector4;
struct sSprite;                                                     // the renderer object

// Defined by cSprite, read by other classes
extern const sVec2 kSpriteNoScale;                                    // (1, 1): no scale
extern const sVec2 kSpriteNoRotation;                                    // (0, 1): sin and cos of no rotation

class cSprite : public cEntity {
public:
    REFLECT_DECLARE(cSprite)

    cSprite();
    virtual ~cSprite();
    virtual void onLevelLoaded();                                          // init()

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    f32 setPosition(const sVector4& point, u32 view);               // projects the point into the view; its perspective scale
    void setPosition2D(const sVector4& point, u32 view);            // the same without the depth
    static void destroyBaseType(sSpriteBasetype* base);
    static void shutdown();                                         // frees the basetypes, clears the list

    static void animateAll(f32);                                    // animate() of every listed sprite
    void init();                                                    // lists the sprite, then setup(mBase's texture, 0)
    void setBase(int);                                              // mBase = &sBaseTypeTable[index]; init()
    void setup(cTexture*, int);                                     // sprite object, sizes and animation from the basetype
    void copyFrom(const cSprite*);
    void prepare();                                                 // spriteBindWithTevColour3 on the sprite object
    void draw(int, int, sSpriteBounds*);                            // (squeezed, viewScaled, bounds or 0)
    void getCorners(sVec2*, sVec2*, sVec2*, sVec2*);                // UV corners top left, top right, bottom left, bottom right
    void setUVCorners(sVec2*, sVec2*);
    void getUVCorners(sVec2*, sVec2*);                              // top left, bottom right
    void crop(sVec2*, sVec2*, sVec2*, sVec2*);                      // UV top left / bottom right, screen min / max
    void animate(f32);
    void setBlendMode();
    void drawFrame();                                               // textureSetFilters on the sprite object's texture
    static void setViewTransform(const sVec2*, const sVec2*);

    void setScale(const sVec2& scale) {
        mScale = scale;
        if (mScale.x == kSpriteNoScale.x && mScale.y == kSpriteNoScale.y) {
            mFlags &= ~SPRPROP_SCALED;
        } else {
            mFlags |= SPRPROP_SCALED;
        }
    }
    // the scale by reference
    void setScale(const f32& scale) {
        sVec2 uniform;
        uniform.x = scale;
        uniform.y = scale;
        setScale(uniform);
    }
    void setRotation(const sVec2& rotation) {
        mRotation = rotation;
        if (mRotation.x == kSpriteNoRotation.x && mRotation.y == kSpriteNoRotation.y) {
            mFlags &= ~SPRPROP_ROTATED;
        } else {
            mFlags |= SPRPROP_ROTATED;
        }
    }
    // the turn by an angle
    void setRotation(const f32& angle) {
        sVec2 rotation;
        rotation.x = (f32)sin(angle);
        rotation.y = (f32)cos(angle);
        setRotation(rotation);
    }
    void setColour(sU8Color colour) {
        mColour = colour;
    }
    void setPos(const sVec2& pos) {
        mPos = pos;
    }
    sVec2 getSize() const {
        return mSize;
    }
    u8 getFrame() const {
        return mFrame;
    }

    static cTypeList sBaseTypes;

    static cSprite* sSprites[0x400];                                // the listed sprites (init(), at most 0x3FF)
    static s32 sNumSprites;                                         // signed
    static void* sBaseTypeList;                                     // the list that owns the basetypes (shutdown())
    static sSpriteBasetype* sBaseTypeTable;                         // its entries (setBase())
    static sU8ColorInit sDefaultColour;                             // (255, 255, 255, 255)
    static sVec2 sViewScale;                                        // (1, 1); only its y is read (the x scale is 1.0)
    static sVec2 sViewOffset;

  sVec2 mPos;                          // the projected x, y
  sVec2 mSize;                         // pixels, or the UV corners' difference
  sVec2 mRotation;                     // (sin, cos); the constructor sets (0, 1)
  sVec2 mScale;                        // the constructor sets (1, 1); SPRPROP_SCALED when not
  sSprite* mpSprite;                   // renderer object made from the texture's name
  sU8Color mColour;                    // from the basetype; the constructor copies sDefaultColour
  u32 mFlags;                          // the basetype's SPRPROP_ flags; bit 31 set by the constructor
  u16 mWidth;                          // the texture's size in pixels
  u16 mHeight;
  u16 mOrder;                          // draw order; the constructor sets gDrawLayerCount - 5; the depth
  u8 pad_46[2];
  f32 mCrop[4];
  f32 mFrameTime;                      // seconds per animation frame
  f32 mTimer;                          // animation time, wrapped at mLoopTime
  sVec2 mTopLeftUV;                    // the basetype's UV corners
  sVec2 mBottomRightUV;
  u8 mFrame;                           // current animation frame
  u8 mTotalFrames;
  u8 mNumRows;
  u8 mNumColumns;
  u8 mStartLoop;
  u8 mEndLoop;
  u8 mFrameWidth;                      // mWidth / mNumColumns
  u8 mFrameHeight;                     // mHeight / mNumRows
  bool mForward;                        // ping-pong direction; the constructor sets 1
  u8 pad_79[3];
  f32 mLoopTime;                       // mFrameTime * mTotalFrames
  s8 mBaseIndex;                       // index of mBase in sBaseTypeTable; the constructor sets -1
  u8 pad_81[3];
  sSpriteBasetype* mBase;              // deleted by the destructor
};

#endif
