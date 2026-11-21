// cHomeButtonSoundBlock: the sounds played for the HOME Button Menu, controller volume and controller connect events.
// Reflected entity; 22 cSoundBase references from the level data.
// The members follow the RVL SDK HBM sound events in order; onHomeButtonEvent passes the event number as the
// member index (playSound tag 'HBM0').
#ifndef GAME_NET_CHOMEBUTTONSOUNDBLOCK_H
#define GAME_NET_CHOMEBUTTONSOUNDBLOCK_H

#include "game/cEntity.h"
#include "game/cClassDescriptor.h"
#include "game/cPropertyDef.h"
#include "game/cTypeList.h"

class cSoundBase;
class cHomeButtonSoundBlock;

class cHomeButtonSoundBlock : public cEntity {
public:
    cHomeButtonSoundBlock();
    virtual ~cHomeButtonSoundBlock();
    virtual const cClassDescriptor* getClass() const;
    virtual const cFxString* getClassName() const;
    virtual cFxStringBuf getProperty(const cFxString& name, int index);
    virtual bool setProperty(const cFxString& name, const cFxString& value, int index);
    virtual void save(cWriter* writer);
    virtual bool setPropertyInt(const cFxString& name, u32 value, int index);
    virtual bool setPropertyHandle(const cFxString& name, u32 handle, int index);
    virtual bool resolve();
    virtual bool isKindOf(const cClassDescriptor* descriptor) const;
    virtual void onLevelLoaded();
    virtual void write16(cHomeButtonSoundBlock* object, cWriter* writer);

    static cReflect* create(const cObjectCreateArgs* args);
    static void registerProperty(cPropertyDef* property);
    static int getPool();
    static void endCreate();
    static int onHomeButtonEvent(int event);
    void play(int index, const void* param0);
    int playSound(int index, const void* param0, int param1, int param2);

    static cFxString sClassName;
    static cTypeList sBaseTypes;
    static cClassDescriptor sClass;
    static cHomeButtonSoundBlock* sInstance;

  cSoundBase* mHomeButton;
  cSoundBase* mReturnApp;
  cSoundBase* mGotoMenu;
  cSoundBase* mResetApp;
  cSoundBase* mFocus;
  cSoundBase* mSelect;
  cSoundBase* mCancel;
  cSoundBase* mOpenController;
  cSoundBase* mCloseController;
  cSoundBase* mVolumePlus;
  cSoundBase* mVolumeMinus;
  cSoundBase* mVolumePlusLimit;
  cSoundBase* mVolumeMinusLimit;
  cSoundBase* mNothingDone;
  cSoundBase* mVibeOn;
  cSoundBase* mVibeOff;
  cSoundBase* mStartConnectWindow;
  cSoundBase* mConnected;                  // HOME Menu connect window, Wii Remote 1 to 4
  cSoundBase* mConnected2;
  cSoundBase* mConnected3;
  cSoundBase* mConnected4;
  cSoundBase* mEndConnectWindow;
};

#endif
