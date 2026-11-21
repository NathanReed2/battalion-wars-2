// The state the 3D widgets evaluate to: sGUIRectState plus the view of the scene the widget draws into the
// texture.
#ifndef GAME_SGUI3DSTATE_H
#define GAME_SGUI3DSTATE_H

#include "game/sGUIRectState.h"

struct sGUI3DState : public sGUIRectState {
    sGUI3DState();                          // (cGUI3DWidget)
  int mBlendMode;                  // second argument of spriteSetKind on the texture's sprite
  u8 mFilterCopy;                   // stored in the render target before end()
  u8 pad_3D[3];
  u8 mClearColour[4];          // passed to the render target's clear()
  int mTextureFormat;                  // the texture's format
  int mDownSamples;                  // pass count of begin(); 0 = single
  u8 mDstAlpha;                // sets the destination alpha to 0xFF when set
  u8 pad_4D[3];
};

#endif
