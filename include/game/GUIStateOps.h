// The operations that lay a widget's own state over the state its sources gave (cGUIWidget's state
// functions and the widgets' draws). Static inlines.
#ifndef GAME_GUISTATEOPS_H
#define GAME_GUISTATEOPS_H

#include "game/cGUIWidget.h"
#include "game/kuju_ps.h"
#include "game/cFrontendDrawItem.h"

static inline sVec2 operator+(const sVec2& a, const sVec2& b) {
    sVec2 sum;
    sum.x = a.x + b.x;
    sum.y = a.y + b.y;
    return sum;
}

// colour *= by / 255 per channel
static inline void modulateBy(sU8Color& colour, const sU8Color& by) {
    psModulateColour(&colour, &by);
}

// The product of two colours by value.
static inline sU8Color modulated(const sU8Color& a, const sU8Color& b) {
    sU8Color product;
    product = a;
    modulateBy(product, b);
    return product;
}

// The position and colour laid over.
static inline void layOwnPlacement(const sGUIState& own, sGUIState& state) {
    state.position = state.position + own.position;
    state.colour.rgba = modulated(state.colour.rgba, own.colour.rgba);
}

// The widget's own position, colour and flags laid over the state its sources gave.
static inline void layOwnState(cGUIWidget* widget, sGUIState& state) {
    sGUIState& own = widget->mState;
    layOwnPlacement(own, state);
    state.zDepth = own.zDepth;
    if (!state.visible) {
        own.visible = 0;
    } else {
        state.visible = own.visible;
    }
    state.disabled = own.disabled;
}

// A script object's own position and colour laid over the state the script gave
static inline void layObjectState(const cFrontendDrawItem& object, sGUIState& state) {
    state.position = state.position + object.mPos;
    state.colour.rgba = modulated(state.colour.rgba, object.mColour);
}

#endif
