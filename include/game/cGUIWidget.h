// Reflected class. Base of the GUI widgets; the members are its registered
// properties and what the constructor sets.
#ifndef GAME_CGUIWIDGET_H
#define GAME_CGUIWIDGET_H

#include "game/cEntity.h"
#include "game/sGUIState.h"

class cGUIEventHandler;
class cTypeList;
class cGUIMetaVector;
class cGUIMetaColour;
class cGUIMetaBool;
struct lua_State;

class cGUIWidget : public cEntity {
public:
    REFLECT_DECLARE(cGUIWidget)
    REFLECT_DECLARE_SUPER(cGUIWidget)
    // Inlined in the constructors of the button, the list box and the custom widget.
    cGUIWidget()
        : mpPos(0), mpColour(0), meZDepth(1), mpActive(0), mState(), mBounds(), mpParent(0), mpEventHandler(0) {
        mFlag0 = 0;
        mFlag1 = 0;
        mFlag2 = 0;
        mFlag3 = 0;
    }
    virtual ~cGUIWidget() {}
    virtual void onOpen(void*);                     // event 1 to the handler
    virtual void onUpdate(void* context);             // event 3
    virtual void onRender(void*);                     // event 4; returns nothing
    virtual void onClose(void*);                     // event 2
    virtual void renderOffscreen(void*) {}
    virtual int handlePointer(void* context);
    virtual void setText(const cFxStringBuf*) {}     // the text box sets its text, the list box passes it a column
    virtual void onChildEvent(void*, cGUIWidget*, int) {} // a child's event (context, child, event kind), the list box tests the slider's
    static cTypeList sBaseTypes;
    static int getPool();
    static void endCreate();
    void evaluateState(lua_State*, sGUIState*);

  cGUIMetaVector* mpPos;               // property mpPos
  cGUIMetaColour* mpColour;            // property mpColour
  int meZDepth;                        // property meZDepth (eGUIZPlane)
  cGUIMetaBool* mpActive;              // property mpActive
  sGUIState mState;                    // defaults from the constructor; 18/19/21 hand it down to the children
  sGUIBounds mBounds;
  cGUIWidget* mpParent;                // set by cGUIAdvancedWidget::setChildrenParent on its children
  cGUIEventHandler* mpEventHandler;    // property mpEventHandler
  u32 mFlag0 : 1;                      // stores the hit test here
  u32 mFlag1 : 1;                      // cleared by onOpen
  u32 mFlag2 : 1;
  u32 mFlag3 : 1;
  u32 mFlagsRest : 28;
};

#endif
