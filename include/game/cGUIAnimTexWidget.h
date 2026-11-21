// Reflected class. A texture widget that shows one of 50 textures.
#ifndef GAME_CGUIANIMTEXWIDGET_H
#define GAME_CGUIANIMTEXWIDGET_H

#include "game/cGUITextureWidget.h"

class cGUIMetaNumber;
class cTypeList;

class cGUIAnimTexWidget : public cGUITextureWidget {
public:
    REFLECT_DECLARE(cGUIAnimTexWidget)
    REFLECT_DECLARE_SUPER(cGUIAnimTexWidget)
    static cTypeList sBaseTypes;
    // Inlined in both factories.
    cGUIAnimTexWidget() : mpRate(0), mpFrame(0), mFraction(0.0f), mFrame(0) {
        for (int i = 0; i < 50; i++) {
            mpTextureArray[i] = 0;
            mSprites[i] = 0;
        }
    }
    virtual ~cGUIAnimTexWidget() {}
    virtual void onOpen(void*);                     // makes the 50 sprite objects
    virtual void onUpdate(void*);                     // steps the frame
    virtual void onClose(void*);

    static cReflect* create(const cObjectCreateArgs*);
    static cReflect* create2(const cObjectCreateArgs*);
    void selectFrame();                             // mpSprite / mpTexture of the current frame

  cTexture* mpTextureArray[50];        // property mpTextureArray
  sSprite* mSprites[50];              // their sprite objects, made on demand
  cGUIMetaNumber* mpRate;             // property mpRate: frames per second
  cGUIMetaNumber* mpFrame;            // property mpFrame: a frame to show, else the widget steps by mpRate
  f32 mFraction;                      // the part of a frame the rate has accumulated
  int mFrame;                         // the current frame
};

#endif
