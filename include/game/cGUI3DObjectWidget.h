// Reflected class. A widget that renders up to eight 3D models into
// the render target of its base (cGUI3DWidget) and shows the result as its texture.
#ifndef GAME_CGUI3DOBJECTWIDGET_H
#define GAME_CGUI3DOBJECTWIDGET_H

#include "game/cGUI3DWidget.h"
#include "game/cObjectCreateArgs.h"

class cGUI3DModelData;
class cTypeList;

class cGUI3DObjectWidget : public cGUI3DWidget {
public:
    REFLECT_DECLARE(cGUI3DObjectWidget)
    REFLECT_DECLARE_SUPER(cGUI3DObjectWidget)
    static cTypeList sBaseTypes;
    cGUI3DObjectWidget();
    virtual ~cGUI3DObjectWidget();
    virtual void onOpen(void*);                     // resets the models
    virtual void onClose(void*);                     // releases the render target and stops
    virtual void renderOffscreen(void*);                     // updates the models and renders them

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cGUI3DModelData* mpModelArray[8];    // property mpModelArray
};

#endif
