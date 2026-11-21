// The data sources a GUI property can be bound to (booleans, numbers, events), with only the
// virtual functions the button widget calls (cGUIButtonWidget).
#ifndef GAME_CGUIVALUESOURCE_H
#define GAME_CGUIVALUESOURCE_H

#include "game/cEntity.h"

class cGUIValueSource : public cEntity {
public:
    virtual void bind();
    virtual void unbind();
    virtual void update(void* context);
    virtual void reset();
    virtual void setValue();
    virtual float evaluate(void* context);          // the current value
};

// The same functions, the value is a boolean.
class cGUIBoolSource : public cEntity {
public:
    virtual void bind();
    virtual void unbind();
    virtual void update(void* context);
    virtual void reset();
    virtual void setValue();
    virtual int evaluate(void* context);
};

#endif
