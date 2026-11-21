// Cheat code reader (a singleton; the cheat files are
// "Data/CompoundFiles/%s_Cheat%d.btf"): watches the controller for the code sequences.
#ifndef GAME_CCHEATCODEREADER_H
#define GAME_CCHEATCODEREADER_H

#include "game/cCheatCodeReaderBase.h"
#include "game/cObjectId.h"

class cCheatCodeReader;
class cCheatPadReader;
class gcncHardwarePad;
typedef int (*cCheatHandler)();

// One cheat code: the button letters to press in order, and what runs when the whole pattern was entered.
struct cCheatSequence {
    const char* mName;
    const char* mPattern;                   // +4, zero-terminated button letters
    u32 mFlags;                             // bit 1: also valid while a game state flag is set
    s16 mPosition;                          // how much of the pattern has been entered
    cCheatHandler mHandler;                 // returns the value stored with the code
};

class cCheatCodeReader : public cCheatCodeReaderBase {
public:
    cCheatCodeReader();
    virtual ~cCheatCodeReader();
    virtual void initialise();
    virtual void resetCheatState();
    virtual void scanButtons(void* view);         // reads the buttons and advances the code sequence
    virtual void updateFreeCamera();
    virtual void drawOverlay();
    virtual bool isFreeCameraActive();
    virtual int isGameFrozen();
    virtual void loadSpecialDayCheatFileIfRequested();
    virtual void loadSpecialDayCheatFile();                  // loads the cheat file of the special day

    void reset();
    static void matched(cCheatCodeReader* reader, cCheatHandler code, int value);
    static void restartSequence();
    void sendToUnit(const s32* id);
    static int getLastCode();
    static void getEasterDate(u32 year, u32* month, u32* day);
    static int getSpecialDay();             // 0 none, 1 Christmas, 2 Easter, 3 Halloween

    static cCheatSequence sSequences[1];                    // the cheat codes (one: 'WUZZY')
    static char sButtonLetters[20];                         // letter of each button number, 0 for none
    static cCheatCodeReader* sInstance;                         // set by the constructor
    static int (*sScanHook)(cCheatPadReader* source);          // replaces the button scan while set
    static u8 sShowStringIds;                               // the message box draws its text's string id
    static u8 sLoadSpecialDay;                              // makes the reader load the special day's cheat file
    static int sSpecialDay;                                 // set by the reader
    static s16 sBestSequence;                               // sequence furthest along, -1 none
    static const char* sLastCode;                           // what getLastCode returns
    static float sButtonValues[20];                         // button values of the last scan

  s16 mCode;                   // -1: none
  int mValue;
  float mTime;
  int mField24;
  u8 mField28;
  int mField2C;
  int mState;                  // 0 idle, 1 reading, 2 done
  u8 mField34;
  int mId;                     // gNoObject word 0
  int mField3C;
  int mField40;
  float mField44;
  int mField48;
  u8 mField4C;
  u8 mField4D;
};

// Reads buttons for the cheat reader; the hook gets one to replace the normal scan.
class cCheatPadReader {
public:
    virtual float read(int index);          // analog value of button number index, 0 inside the dead zone

  gcncHardwarePad* mpController;
  cCheatCodeReader* mpReader;
};

#endif
