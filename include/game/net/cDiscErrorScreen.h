// The disc-error screen (cDiscErrorScreen): the one instance is global. The main thread calls update()
// every wait loop; while the drive reports no disc, an open cover or a fatal error, it takes over the frame and
// shows the message of the console's language until the drive is fine again.
#ifndef GAME_CDISCERRORSCREEN_H
#define GAME_CDISCERRORSCREEN_H

#include "game/gtypes.h"

struct sLanguageText;
struct DVDCommandBlock;

class cDiscErrorScreen {
public:
    cDiscErrorScreen();
    virtual ~cDiscErrorScreen();
    const sLanguageText* getLanguageText() const;   // the messages of the language in use
    void showStatus(s32);                           // reports the drive status to the callback and draws its message
    s32 update();                                   // services the drive; returns its status
    void drawSpinner();                             // dims the screen and draws the spinning disc icon
    static void onDiskChecked(s32, DVDCommandBlock*);   // DVDCheckDiskAsync callback, keeps the result
    static void onSpeakerControlled(s32, s32);      // WPADControlSpeaker callback, asks again while the controller is busy

  void (*mpStatusCallback)(s32);       // told of every status the screen shows; the movie player clears it when it stops a movie
  s32 mLanguage;                       // -1: the console's
  void* mpFontData;                        // the OS font data
  u8 mHoldClock;                       // set when the screen was shown; the boot and load screens read and clear it to hold their clock
};

extern cDiscErrorScreen* gDiscErrorScreen;

#endif
