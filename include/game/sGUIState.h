// The two blocks of a GUI widget that are passed around as a unit: the state its sources evaluate to, which a widget
// keeps and hands down to its children by struct assignment, and the area it takes.
#ifndef GAME_SGUISTATE_H
#define GAME_SGUISTATE_H

#include "game/net/sVec2.h"
#include "game/sU8Color.h"

extern const sVec2 kVec2Zero;
extern sVec2 gPointerPosition;                          // the pointer's screen position

// An RGBA colour that is stored by bytes and copied as one word (the state is copied by struct assignment).
union sGUIColour {
    u32 packed;
    sU8Color rgba;
};

// cGUIWidget::evaluateState fills it from the widget's sources.
struct sGUIState {
    // The state a widget starts with.
    sGUIState() {
        colour.rgba.r = gProbeColour[0];
        colour.rgba.g = gProbeColour[1];
        colour.rgba.b = gProbeColour[2];
        colour.rgba.a = gProbeColour[3];
        zDepth = 1;
        visible = 1;
        disabled = 0;
        position.y = 0.0f;
        position.x = 0.0f;
    }
  sVec2 position;
  sGUIColour colour;
  int zDepth;                          // the widget's meZDepth
  u8 visible;                          // the mpActive source
  u8 disabled;
};

// The area the widget takes. guiUpdateBoundsHit tests the cursor against it
// and stores the answer in mHit; the advanced widget grows it to hold its children's.
struct sGUIBounds {
    sGUIBounds() : mEnabled(0), min(kVec2Zero), max(kVec2Zero), mHit(0) {}
  u8 mEnabled;
  sVec2 min;
  sVec2 max;
  u8 mHit;
};

// Takes the area.
inline void setBounds(sGUIBounds& bounds, const sVec2& min, const sVec2& max) {
    bounds.min = min;
    bounds.max = max;
    bounds.mEnabled = 1;
}

#endif
