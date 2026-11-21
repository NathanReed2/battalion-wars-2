// Reflected class. Draws a texture into the widget's rectangle.
#ifndef GAME_CGUITEXTUREWIDGET_H
#define GAME_CGUITEXTUREWIDGET_H

#include "game/cGUIRectWidget.h"
#include "game/cObjectCreateArgs.h"

class cTexture;
class cTypeList;
class cGUIMetaVector;
struct sSprite;
struct sGUIRectState;

class cGUITextureWidget : public cGUIRectWidget {
public:
    REFLECT_DECLARE(cGUITextureWidget)
    REFLECT_DECLARE_SUPER(cGUITextureWidget)
    static cTypeList sBaseTypes;
    // Inlined in both factories and in the animated widget's.
    cGUITextureWidget() : mpTexture(0), mpSprite(0), mpUVPos(0), mpUVSize(0) {}
    virtual ~cGUITextureWidget() {}
    virtual void onLevelLoaded();                          // frees the sprite object
    virtual void onOpen(void*);
    virtual void onRender(void*);
    virtual void onClose(void*);
    virtual void drawTexturedRect(sGUIRectState*);            // draws the state's rectangle

    static cReflect* create(const cObjectCreateArgs*);
    static cReflect* create2(const cObjectCreateArgs*);
    void evaluate(lua_State*, sGUIRectState*);      // the rectangle and the UV window of the texture
    void createSprite();                            // makes the sprite object from mpTexture (frees it without a texture)

  cTexture* mpTexture;                 // property mpTexture
  sSprite* mpSprite;                   // the renderer object made from it
  cGUIMetaVector* mpUVPos;             // property mpUVPos
  cGUIMetaVector* mpUVSize;            // property mpUVSize
};

#endif
