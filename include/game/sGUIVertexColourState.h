// The state of the vertex coloured rectangle: the shape state plus the colour of each corner.
#ifndef GAME_SGUIVERTEXCOLOURSTATE_H
#define GAME_SGUIVERTEXCOLOURSTATE_H

#include "game/sGUIShapeState.h"

struct sGUIVertexColourState : public sGUIShapeState {
    // Every corner starts with the default colour.
    sGUIVertexColourState() {
        topLeft.r = gProbeColour[0];
        topLeft.g = gProbeColour[1];
        topLeft.b = gProbeColour[2];
        topLeft.a = gProbeColour[3];
        topRight = topLeft;
        bottomRight = topLeft;
        bottomLeft = topLeft;
    }
  sU8Color topLeft;
  sU8Color topRight;
  sU8Color bottomRight;
  sU8Color bottomLeft;
};

#endif
