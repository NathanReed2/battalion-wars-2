// The strap screen: the animated start-up screen with the file names built from the console's
// aspect ratio and language.
#ifndef GAME_CSTRAPSCREEN_H
#define GAME_CSTRAPSCREEN_H

#include "game/cAnimatedStartupScreen.h"

class cStrapScreen : public cAnimatedStartupScreen {
public:
    cStrapScreen();
    ~cStrapScreen();

    virtual void assignQuad(const sScreenDescQuad*);   // the base's, then localize()

    void localize();                                    // appends the layout and language to the three names
};

#endif
