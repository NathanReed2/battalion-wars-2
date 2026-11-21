// Reflected class. A 3D widget that draws up to four tequila effects
// (cGUITequilaData) into its render target.
#ifndef GAME_CGUITEQUILAWIDGET_H
#define GAME_CGUITEQUILAWIDGET_H

#include "game/cGUI3DWidget.h"

struct sGUI3DState;

class cGUITequilaData;
class cTypeList;
struct sGUIRectState;

class cGUITequilaWidget : public cGUI3DWidget {
public:
    REFLECT_DECLARE(cGUITequilaWidget)
    REFLECT_DECLARE_SUPER(cGUITequilaWidget)
    cGUITequilaWidget();
    virtual ~cGUITequilaWidget();
    virtual void onOpen(void*);             // gives the widget a number and starts the effects
    virtual void onClose(void*);             // releases the render target, stops the effects
    virtual void renderOffscreen(void*);             // draws the effects into the render target
    virtual void drawTexturedRect(sGUIRectState*);

    static cReflect* create(const cObjectCreateArgs*);
    static cReflect* create2(const cObjectCreateArgs*);    // the same code, unreferenced
    static cTypeList sBaseTypes;

  cGUITequilaData* mpTequilaEffects[4];    // property mpTequilaEffects
  int mNumber;                                // from the counter gGUIWidgetCounter (onOpen); the effect manager's update argument
};

extern "C" {
void tequilaDataAttachTransform(cGUITequilaData* self);
void tequilaDataRestartEffect(cGUITequilaData* self, void*, int);
void tequilaDataStopEffect(cGUITequilaData* self, void*);
void tequilaWidgetDrawEffects(cGUITequilaWidget* self, sGUI3DState* state);
void tequilaWidgetUpdateEffects(cGUITequilaWidget* self);
}

#endif
