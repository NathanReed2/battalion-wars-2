// Reflected class.
#ifndef GAME_CGUI3DWIDGET_H
#define GAME_CGUI3DWIDGET_H

#include "game/cGUITextureWidget.h"

class cGUI3DEntityData;
struct lua_State;
struct sGUI3DState;

class cTextureRenderTarget;
class cTypeList;
class cGUIMetaBool;
class cGUIMetaColour;
class cGUIMetaNumber;

class cGUI3DWidget : public cGUITextureWidget {
public:
    REFLECT_DECLARE(cGUI3DWidget)
    REFLECT_DECLARE_SUPER(cGUI3DWidget)
    static cTypeList sBaseTypes;
    cGUI3DWidget();
    virtual ~cGUI3DWidget();
    virtual void drawTexturedRect(sGUIRectState*);

  int meBlendMode;                     // property meBlendMode (eGUI3DBlendMode), 1 to start
  int meTextureFormat;                 // property meTextureFormat (eGUI3DTextureFormat), 5 (RGB5A3) to start
  int meModXMode;                          // property meModXMode (eGUIModXMode); second argument of gui3dWidgetModXModeToGX
  int miRenderFlags;                   // property miRenderFlags (eGUIRendFlags), 1 to start
  cTextureRenderTarget* mpRenderTarget;        // makes its texture, onClose releases it
  cGUIMetaBool* mpFilterCopy;          // property mpFilterCopy
  cGUIMetaColour* mpClearColour;       // property mpClearColour
  cGUIMetaNumber* mpDownSamples;       // property mpDownSamples
  u8 mbClosed;                           // 0 after onOpen, 1 after onClose
  u8 pad_95[0x98 - 0x95];
};

extern "C" {
void gui3dEntityDataEvaluateTransform(cGUI3DEntityData* data, lua_State* context);
void gui3dWidgetEvaluateState(cGUI3DWidget* widget, lua_State* context, sGUI3DState* state);
int gui3dWidgetModXModeToGX(cGUI3DWidget* widget, int mode);
}

#endif
