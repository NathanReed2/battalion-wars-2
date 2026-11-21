// cGUIWidgetSlot: a slot that holds one GUI widget and the context it is run with. The screen class of cGUIPage keeps
// eight of them and one more; the widget's virtuals are called through it.
#ifndef GAME_CGUIWIDGETSLOT_H
#define GAME_CGUIWIDGETSLOT_H

#include "game/cGUIWidget.h"

class cGUIWidgetSlot {
public:
    cGUIWidgetSlot();
    bool holds(const cGUIWidget* widget) const;             // (0: the slot is free)
    void assign(void* context, cGUIWidget* widget);
    void apply(sGUIState& state);
    int evaluate();
    void notify();
    void update(sGUIState& state);
    void release();
    cGUIWidget* getWidget() const { return mpWidget; }

  cGUIWidget* mpWidget;                         // the live widget
  cGUIWidget* mpPending;                        // the widget the slot was assigned
  void* mpContext;
};

#endif
