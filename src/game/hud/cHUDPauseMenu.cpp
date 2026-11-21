// HUD item lists (cItemList, the group cItemListGroup / cHUDPauseMenuGroup, the two-item list), the fading component that
// switches between them (cHUDPausePage) and the HUD's menu (cHUDPauseMenu).
#include "game/cHUDPauseMenu.h"
#include "game/cHUDPauseMenuGroup.h"
#include "game/cHUDPausePage.h"
#include "game/cHUDMap.h"
#include "game/cHUDFramedText.h"
#include "game/cHUDMessagesPage.h"
#include "game/cSizeClassPool.h"
#include "game/net/game_globals.h"
#include "game/cHUDTextLine.h"
#include "game/startup_calls.h"
#include "game/cHUDSpriteText.h"
#include "game/cHUDTitleSpriteText.h"
#include "game/cHUDPageTitle.h"
#include "game/cLevelSettings.h"
#include "game/net/cGame.h"
#include "game/net/cNetGame.h"
#include "game/net/cSaveData.h"
#include "game/net/cPlayerInput.h"
#include "game/net/cControlBindingList.h"
#include "game/cViewer.h"
#include "game/cFontTable.h"
#include "game/net/cMissionData.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cPlayerControllerViewClass.h"
#include "game/cSprite.h"
#include "game/cHUD.h"
#include "game/cHUDObjectivesPage.h"
#include "game/cHUDControllerScreenPage.h"
#include "game/cControllerTable.h"
#include "game/net/cPlayerController.h"
#include "game/cSceneRenderer.h"
#include "game/cSKUSpecificData.h"
#include "game/cHUDVariables.h"
#include "game/cCameraFade.h"
#include "game/cFrontendPageStack.h"
#include "game/net/cControllerWatcher.h"
#include "game/scalar_ops.h"
#include "game/cPlayerAim.h"
#include "game/cViewControls.h"
#include "game/cFont.h"
#include "game/cGUIControllerBlip.h"
#include "game/video.h"
#include "game/cHUDCursor.h"
#include "game/cLog.h"

extern "C" {
void controllerDeselect();
int hudIsListComponentActiveNoCheck(cHUD* hud);
#if BUILD_VERSION >= BW2_EU
void driverSetNextMode(cGameLoop*, int, int = 0);
#else
void driverSetNextMode(cGameLoop*, int);
#endif
}
extern cViewer* gFullScreenView;      // the full-screen view
extern const sVec2 kPauseGroupHeaderWidth;        // (80, 0): the pause group's slot width
#if BUILD_VERSION < BW2_JP
extern const sVec2 kPauseTitleWidth;        // (270, 0): the title's width
#endif
extern const sVec2 kGroupDividerSize;        // (600, 4): the divider's size
extern const sVec2 kGroupDividerFirstLineOffset;        // (0, 45): the divider below the group
extern cSizeClassPool gHUDComponentPool;     // the HUD components' pool
extern f32 gSfxVolume;                // the menu's volume, kept between openings
extern f32 gNoPauseTime;                // the game time the controller blip compares with
extern const sVec2 gPanelRightItemOffset;        // (180, 155): the group's third list (cHUDObjectivesPage)
extern f32 gFrameTime;                // time of one frame

// frames since the menu opened (its sound plays on the second)
static int sOpenSoundFrames;

// (0, -145): the divider above the group
sVec2 kGroupDividerSecondLineOffset = {0.0f, -145.0f};

// (80, 0): the pause group's slot width
const sVec2 kPauseGroupHeaderWidth = {80.0f, 0.0f};

static const sVec2 sPauseGroupHeaderOffset = {0.0f, -170.0f};

static inline sVec2 vec2Of(sVec2 value) {
    return value;
}

static inline sVec2 sumOf(const sVec2& a, const sVec2& b) {
    sVec2 result = {a.x + b.x, a.y + b.y};
    return result;
}

static inline sVec2 differenceOf(const sVec2& a, const sVec2& b) {
    sVec2 result = {a.x - b.x, a.y - b.y};
    return result;
}

static inline sGUIColour colourOf(u32 packed) {
    sGUIColour colour;
    colour.packed = packed;
    return colour;
}

static inline void* operator new(unsigned long size, cSizeClassPool& pool) {
    return pool.alloc(size);
}

inline cItemListBase::cItemListBase() {
    mpHud = 0;
    mpOwner = 0;
    mbInactive = 0;
}

cItemList::cItemList() {
    mbOwnsItems = 0;
    mIdleTimer = 0.0f;
    mItemCount = 0;
    mpItems = 0;
    mbInactive = 0;
    mAlpha = 1.0f;
    mbCursorSelect = 1;
}

cItemList::~cItemList() {
    if (mbOwnsItems) {
        freeItems();
    }
}

void cItemList::setOwner(int a, cHUD* hud) {
    mpHud = hud;
    mpOwner = a;
    for (int i = 0; i < (s8)mItemCount; i++) {
        ((cHUDTextLine*)mpItems[i])->mpHud = mpHud;
    }
}

void cItemList::setItems(void** items, s8 count, u8 owned, bool keepOld) {
    if (mbOwnsItems && !keepOld) {
        freeItems();
    }
    mpItems = items;
    mItemCount = count;
    mbOwnsItems = owned;
}

void cItemList::freeItems() {
    for (u32 i = 0; i < (s8)mItemCount; i++) {
        ::operator delete(mpItems[i]);
        mpItems[i] = 0;
    }
}

// updates the items (alpha from mAlpha) and selects the one the cursor is on; a new selection plays sound 0x13
// and fires the menu's controller blip
void cItemList::update() {
    bool changed = false;
    bool hovered = false;
    for (int i = 0; i < (s8)mItemCount; i++) {
        cHUDTextLine* item = (cHUDTextLine*)mpItems[i];
        if (item) {
            item->update();
            ((cHUDTextLine*)mpItems[i])->mAlpha = mAlpha;
            if (canUseCursor() && ((cHUDTextLine*)mpItems[i])->updateHover()) {
                if ((s8)mSelected != i) {
                    mSelected = i;
                    mbCursorSelect = 1;
                    changed = true;
                }
                hovered = true;
            }
        }
    }
    if (mbCursorSelect && !hovered) {
        *(s8*)&mSelected = -1;   // setSelectedIndex(-1) stored as an s8 (the member is u8, see its header note)
    }
    f32 dt = gFrameTime;
    mIdleTimer += dt;
    if (changed) {
        if (!mbCursorSelect) {
            if ((s8)mSelected == (s8)mItemCount) {
                mSelected = 0;
            }
            if ((s8)mSelected < 0) {
                mSelected = mItemCount - 1;
            }
        }
        mIdleTimer = 0.0f;
        hudPlaySoundAtCamera(mpHud, 0x13, 0, 0);
        ((cHUDPauseMenu*)mpOwner)->mBlip.mPending = 1;
    }
}

// lays the items out in mColumns columns mCellSpacing apart about mPos (rows mCellSpacing.y apart from mRowOffsetY above it) and
// draws them
void cItemList::render() {
    u32 column = 0;
    u32 first = 0;
    sVec2 pos = mPos;
    u32 rows = ((u32)mColumns + (s8)mItemCount - 1) / (u32)mColumns;
    pos.y = pos.y - mRowOffsetY;
    for (; column < (u32)mColumns; column++) {
        pos.x = mCellSpacing.x * ((f32)column - 0.5f * (f32)((u32)mColumns - 1)) + mPos.x;
        for (u32 row = 0; row < rows; row++) {
            u32 index = row + first;
            if (index >= (u32)(s8)mItemCount) {
                break;
            }
            pos.y = (f32)row * mCellSpacing.y + (mPos.y - mRowOffsetY);
            ((cHUDTextLine*)mpItems[index])->mPos = vec2Of(pos);
            ((cHUDTextLine*)mpItems[index])->draw();
        }
        first += rows;
    }
}

cItemListGroup::cItemListGroup(sListEntry* entries, u32 count) {
    mpEntries = entries;
    mCount = count;
    mPos.y = 0.0f;
    mPos.x = 0.0f;
}

// the items take their constructors' default colour
// the pause group: list 0 the three items 0x11D / 0x11C / 0x11B (texts 0x16, 0x14, 0x17), list 1 the two text
// items 7 and 9 (restart, greyed in a network or multi-player game; 9 is a sprite item 299 there), list 2 the title item
// 0x118 (text 8); the slot 0x21 80 wide 170 above the group
cHUDPauseMenuGroup::cHUDPauseMenuGroup(cHUD* hud) : cItemListGroup(mEntries, 3), mSlot(hud, 0x21, sumOf(mPos, sPauseGroupHeaderOffset), false,
                                                                          kPauseGroupHeaderWidth.x) {
    mEntries[0].mpList = &mLists[0];
    mEntries[1].mpList = &mLists[1];
    mEntries[2].mpList = &mLists[2];
    mpItems[0] = 0;
    mpItems[1] = 0;
    mpItems[2] = 0;
    mpItems[3] = 0;
    mpItems[4] = 0;
    mpItems[5] = 0;
    cHUDSpriteText* resume = new (gHUDPool) cHUDSpriteText(0x11C, 0, false);
    resume->mWidth = 140.0f;
    mpItems[4] = resume;
    cHUDSpriteText* options = new (gHUDPool) cHUDSpriteText(0x11B, 0, false);
    options->mWidth = 140.0f;
    mpItems[5] = options;
    cHUDSpriteText* objectives = new (gHUDPool) cHUDSpriteText(0x11D, 0, false);
    objectives->mWidth = 140.0f;
    mpItems[3] = objectives;
    cHUDTitleSpriteText* title = new (gHUDPool) cHUDTitleSpriteText(0x118, 2, 0, true, colourOf(*(u32*)gProbeColour));
    mpItems[0] = title;
    mpItems[0]->mHoverable = false;
    mpItems[1] = new (gHUDPool) cHUDFramedText(false);
    cHUDFramedText* quit;
    if (gGame.mIsNetworkGame || (gLevelSettings && gLevelSettings->mNumPlayers > 1)) {
        quit = new (gHUDPool) cHUDSpriteText(299, 2, false);
    } else {
        quit = new (gHUDPool) cHUDFramedText(false);
    }
    mpItems[2] = quit;
    mLists[0].setItems((void**)&mpItems[3], 3, true, false);
    mLists[1].setItems((void**)&mpItems[1], 2, true, false);
    mLists[2].setItems((void**)&mpItems[0], 1, true, false);
    mEntries[0].mFirst = 3;
    mEntries[1].mFirst = 1;
    mEntries[2].mFirst = 0;
    mpItems[0]->mTextId = 8;
    title->mConfirmTextId = kNoConfirmTextId;
    mpItems[1]->mTextId = 7;
    if (gGame.mIsNetworkGame || (gLevelSettings && gLevelSettings->mNumPlayers > 1)) {
        mpItems[1]->mDimmed = true;
    }
    mpItems[2]->mTextId = 9;
    if (gGame.mIsNetworkGame || (gLevelSettings && gLevelSettings->mNumPlayers > 1)) {
        if (gLevelSettings && gLevelSettings->mLevelType == 4) {
            quit->mConfirmTextId = 0xE;
        } else {
            quit->mConfirmTextId = 10;
        }
    }
    objectives->mTextId = 0x16;
    objectives->mConfirmTextId = kNoConfirmTextId;
    resume->mTextId = 0x14;
    resume->mConfirmTextId = kNoConfirmTextId;
    options->mTextId = 0x17;
    options->mConfirmTextId = kNoConfirmTextId;
    setSelectedIndex(0);
}

// The current profile's record notes that its map was played (endMission does the same)
static inline void markMapPlayed() {
    cSaveProfile* player = &gSaveData.mpFile->mProfiles[gSaveData.mCurrentProfile];
    int map = player->mMap;
    if (map < 0x18) {
        player->mMissionsAttempted |= 1 << map;
    }
}

// the pause group's choice: 1 restarts the mission (not in a network game), 2 quits it (the session's slot 3
// in a network game), 3 / 4 / 5 open the menu pages 4 / 1 / 3
bool cHUDPauseMenuGroup::activateSelection() {
    switch (getSelectedIndex()) {
    case 1:
        if (!gGame.mIsNetworkGame) {
            gFrameCopyEnabled = 1;
            markMapPlayed();
            gMissionComplete = 1;
            gMissionWon[3] = 0;
            gMissionWon[2] = 0;
            gMissionWon[1] = 0;
            gMissionWon[0] = 0;
            gGame.beginLoad(gGame.mMissionId);
            ((cHUDPauseMenu*)mpOwner)->mbLeaving = 1;
            viewSetClearColour(gFullScreenView, &kColourByteBlack);
            controlsClearOutputs(gPlayerViews[0]);
            gPlayerViews[0]->mpBindings->refillAgain(0);
        }
        break;
    case 2:
        ((cHUDPauseMenu*)mpOwner)->mbLeaving = 1;
        if (gGame.mIsNetworkGame) {
            gGame.mpSession->quitMatch();
        } else {
            markMapPlayed();
            gGame.endMission();
        }
        break;
    case 3:
        hudMenuSwitchToPage((cHUDPauseMenu*)mpOwner, 4);
        break;
    case 4:
        hudMenuSwitchToPage((cHUDPauseMenu*)mpOwner, 1);
        break;
    case 5:
        hudMenuSwitchToPage((cHUDPauseMenu*)mpOwner, 3);
        break;
    }
    return true;
}

void cHUDPauseMenuGroup::resetSelection() {
    if (getSelectedIndex() >= 0 && getSelectedIndex() < 6) {
        cHUDFramedText* item = ((cHUDTextLine*)getSelectedItem())->getFramedText();
        if (item) {
            item->mHover = false;
        }
    }
    setSelectedIndex(0);
}

inline cHUDFramedText* cHUDTextLine::getFramedText() {
    return 0;
}

void cHUDPauseMenuGroup::setAlpha(f32 value) {
    cItemListGroup::setAlpha(value);
    int i = 6;
    while (--i >= 0) {
        mpItems[i]->mAlpha = value;
    }
    mSlot.mAlpha = value;
}

cHUDYesNoList::cHUDYesNoList(cHUD* hud) {
    for (u32 i = 0; i < 2; i++) {
        mpTexts[i] = new (gHUDPool) cHUDFramedText(false, kColourByteBlack);
    }
    setItems((void**)mpTexts, 2, true, false);
    mSelected = 1;
    mpTexts[0]->mTextId = 12;
    mpTexts[1]->mTextId = 13;
    mpTexts[0]->mpHud = hud;
    mpTexts[1]->mpHud = hud;
}

bool cHUDYesNoList::activateSelection() {
    bool result = false;
    switch ((s8)mSelected) {
    case 0:
        result = true;
        break;
    case 1:
        result = false;
        break;
    }
    return result;
}

// the two items (cItemList's layout), then the list's title 155 above it and half a line higher, in the
// clear colour on the probe colour, faded with the list
void cHUDYesNoList::render() {
    cItemList::render();
    sVec2 pos = mPos;
    sU8Color shadow;
    shadow.r = gProbeColour[0];
    shadow.g = gProbeColour[1];
    shadow.b = gProbeColour[2];
    shadow.a = gProbeColour[3];
    sU8Color colour;
    colour.r = kColourByteBlack.rgba.r;
    colour.g = kColourByteBlack.rgba.g;
    colour.b = kColourByteBlack.rgba.b;
    colour.a = kColourByteBlack.rgba.a;
    shadow.a = (u8)(255.0f * mAlpha);
    colour.a = (u8)(255.0f * mAlpha);
    sTextEntry entry = *gMissionData->getTextAux(mTitleId);
    pos.y = pos.y - 155.0f;
    u32 half = fontGetScaledHeight(gFontTable.mpFonts[0]) >> 1;
#if BUILD_VERSION >= BW2_JP
    pos.y = pos.y - (f32)half;
    f32 right = 270.0f + pos.x;         // JP: the title 3 px right
    pos.x += 3.0f;
#else
    f32 right = kPauseTitleWidth.x + pos.x;
    pos.y = pos.y - (f32)half;
#endif
    textDrawWideOutlined(gFontTable.mpFonts[0], entry.mpText, &pos, (int)right, &shadow, &colour, 1, gDrawLayerCount);
}

#if BUILD_VERSION < BW2_JP
// (270, 0): the title's width
const sVec2 kPauseTitleWidth = {270.0f, 0.0f};
#endif

void cHUDYesNoList::resetSelection() {
    s8 selected = mSelected;
    if (selected >= 0 && selected < (s8)mItemCount) {
        cHUDFramedText* item = mpTexts[selected]->getFramedText();
        if (item) {
            item->mHover = false;
        }
    }
    mSelected = 1;
}

void cHUDYesNoList::setAlpha(f32 value) {
    mAlpha = value;
    mpTexts[0]->mAlpha = value;
    mpTexts[1]->mAlpha = value;
}

void cItemListGroup::setAlpha(f32 alpha) {
    sListEntry* entry = mpEntries;
    mAlpha = alpha;
    if (entry) {
        while (entry != mpEntries + mCount) {
            entry->mpList->setAlpha(alpha);
            entry++;
        }
    }
}

void cItemListGroup::setOwner(int a, cHUD* hud) {
    sListEntry* entry = mpEntries;
    mpHud = hud;
    mpOwner = a;
    if (entry) {
        while (entry != mpEntries + mCount) {
            entry->mpList->setOwner(a, hud);
            entry++;
        }
    }
}

extern "C" void listGroupSetPositionData(cItemListGroup* self, u32 index, f32 value, const sVec2* pos, int number) {
    sListEntry* entries = self->mpEntries;
    if (entries && self->mCount > index) {
        sVec2 copy = *pos;
        cItemList* list = entries[index].mpList;
        list->mRowOffsetY = value;
        list->mCellSpacing = copy;
        list->mColumns = number;
    }
}

extern "C" void listGroupMoveToPos(cItemListGroup* self, const sVec2* pos) {
    sVec2 oldPos = self->mPos;
    self->mPos = *pos;
    if (self->mpEntries) {
        sVec2 delta = differenceOf(*pos, oldPos);
        sListEntry* entry = self->mpEntries;
        while (entry != self->mpEntries + self->mCount) {
            cItemList* list = entry->mpList;
            entry++;
            list->mPos = sumOf(list->mPos, delta);
        }
    }
}

extern "C" void listGroupPutListAtOffset(cItemListGroup* self, u32 index, const sVec2* offset) {
    sListEntry* entries = self->mpEntries;
    if (entries == 0 || index >= self->mCount) {
        return;
    }
    cItemList* list = entries[index].mpList;
    sVec2 pos = sumOf(self->mPos, *offset);
    list->mPos = pos;
}

void cItemListGroup::update() {
    sListEntry* entry = mpEntries;
    if (entry) {
        while (entry != mpEntries + mCount) {
            entry->mpList->update();
            entry++;
        }
    }
}

void cItemListGroup::render() {
    sListEntry* entry = mpEntries;
    if (entry) {
        while (entry != mpEntries + mCount) {
            entry->mpList->render();
            entry++;
        }
    }
}

void* cItemListGroup::getSelectedItemUnchecked() const {
    void* item;
    sListEntry* entry = mpEntries;
    if (entry == 0) {
        return 0;
    }
    while (entry != mpEntries + mCount) {
        item = entry->mpList->getSelectedItem();
        if (item) {
            return item;
        }
        entry++;
    }
    return 0;
}

void* cItemListGroup::getSelectedItem() {
    sListEntry* entry = mpEntries;
    if (entry == 0) {
        return 0;
    }
    while (entry != mpEntries + mCount) {
        void* item = entry->mpList->getSelectedItem();
        if (item) {
            return item;
        }
        entry++;
    }
    return 0;
}

void cItemListGroup::setSelectedIndex(s8 index) {
    int number;
    sListEntry* entry = mpEntries;
    if (entry) {
        number = index;
        while (entry != mpEntries + mCount) {
            u32 first = entry->mFirst;
            cItemList* list = entry->mpList;
            s8 size = list->mItemCount;
            if (number >= first && number < first + size) {
                list->setSelectedIndex((s8)(number - first));
            } else {
                list->setSelectedIndex(-1);
            }
            entry++;
        }
    }
}

s8 cItemListGroup::getSelectedIndex() const {
    sListEntry* entry = mpEntries;
    if (entry == 0) {
        return -1;
    }
    while (entry != mpEntries + mCount) {
        s8 selected = entry->mpList->getSelectedIndex();
        if (selected >= 0) {
            return (s8)(selected + entry->mFirst);
        }
        entry++;
    }
    return -1;
}

// A list's layout: its row offset, item spacing and columns
static inline void listSetPositionData(cItemList* list, f32 value, const sVec2* pos, int number) {
    sVec2 copy = *pos;
    list->mRowOffsetY = value;
    list->mCellSpacing = copy;
    list->mColumns = number;
}

// a list of the group placed / laid out from a position passed by value
static inline void groupPutListAt(cItemListGroup* group, u32 index, sVec2 offset) {
    listGroupPutListAtOffset(group, index, &offset);
}
static inline void groupSetListData(cItemListGroup* group, u32 index, sVec2 spacing, int number) {
    listGroupSetPositionData(group, index, 0.0f, &spacing, number);
}

// the pause component: the group (its three lists 50 above, 95 below and at 180 x 155, items 200 / 260 apart)
// shown, the two-item list (60 above, 100 apart) hidden
cHUDPausePage::cHUDPausePage(int value, cHUD* hud) : cHUDMenuPage(value, hud), mTexts(hud), mGroup(hud) {
    mpHUD = hud;
    mGroup.setOwner(value, hud);
    mTexts.setOwner(value, hud);
    sVec2 spacing0 = {200.0f, 0.0f};
    sVec2 spacing1 = {260.0f, 0.0f};
    sVec2 offset0 = {0.0f, -50.0f};
    sVec2 offset1 = {0.0f, 95.0f};
    sVec2 gap;
    groupPutListAt(&mGroup, 0, offset0);
    groupSetListData(&mGroup, 0, spacing0, 3);
    groupPutListAt(&mGroup, 1, offset1);
    groupSetListData(&mGroup, 1, spacing1, 2);
    groupPutListAt(&mGroup, 2, gPanelRightItemOffset);
    groupSetListData(&mGroup, 2, spacing1, 1);
    gap.x = 0.0f;
    gap.y = 100.0f;
#if BUILD_VERSION >= BW2_JP
    listSetPositionData(&mTexts, 40.0f, &gap, 1);       // JP: the two-item list 20 lower
#else
    listSetPositionData(&mTexts, 60.0f, &gap, 1);
#endif
    mGroup.setAlpha(1.0f);
    mTexts.setAlpha(0.0f);
    mpCurrent = &mGroup;
    mpNext = 0;
    mTimer = 0.0f;
    mSwitching = 0;
}

// follows the component's position, fades the switch; while shown and not switching: updates the
// lists, a press acts on the selection, the other press goes back (sound 0x12: to the group, or
// out of the menu, hudMenuClose)
void cHUDPausePage::updatePage() {
    slotGroupMoveToPos(&mGroup, getShownPosition());
    mTexts.mPos = *getShownPosition();
    mComponentPos = *getShownPosition();
    hudMenuUpdateListSwitch(this);
    if (isShown() && !mSwitching) {
        if (mpCurrent) {
            mpCurrent->update();
        }
        if (mpNext) {
            mpNext->update();
        }
        cPlayerControllerView* player = gPlayerControllers->mpPlayer[0];
        bool pressed;
        if (player->mbMenuSelectDisabled) {
            pressed = false;
        } else {
            pressed = (player->mMenuSelectState >> 1) & 1;
        }
        if (pressed) {
            if (hudMenuActOnSelection(this)) {
                hudPlaySoundAtCamera(mpHUD, 0x11, 0, 0);
            }
        } else {
            bool back;
            if (player->mbMenuBackDisabled) {
                back = false;
            } else {
                back = (player->mMenuBackState >> 1) & 1;
            }
            if (back) {
                hudPlaySoundAtCamera(mpHUD, 0x12, 0, 0);
                if (mpCurrent == &mTexts) {
                    select(&mGroup);
                } else {
                    hudMenuClose((sHUDMenu*)mpMenu, 0, 1);
                }
            }
        }
    }
}

void cHUDPausePage::render() {
    f32 x = 576.0f;
    cHUDMenuPage::drawFrame(0, x, 360.0f, 0);
    if (mpCurrent) {
        mpCurrent->render();
    }
    if (mpNext) {
        mpNext->render();
    }
}

sHUDTextBar::sHUDTextBar(cHUD* hud, int id, const sVec2& pos, bool flag, f32 value) : mPos(pos) {
    mId = id;
    mpHud = hud;
    mAlpha = 1.0f;
    mPadding = value;
    mFlag = flag;
}

// a slot's bar of three sprites (0x10E left, 0x110 stretched middle, 0x10F right) as wide as its text plus
// mPadding (at least mPadding with mFlag), with the text centred on it, faded with mAlpha
// the right sprite's x set, then += 0.25f as the left one's odd-width step
extern "C" void slotDrawThreeSpriteBarAndText(sHUDTextBar* slot) {
    sTextEntry entry = *gMissionData->getTextAux(slot->mId);
    wchar_t text[64];
    wideStrCopy(text, entry.mpText);
    sVec2 textSize;
    textSize.x = (f32)textMeasureWidth(gFontTable.mpFonts[0], text);
    textSize.y = (f32)fontGetScaledHeight(gFontTable.mpFonts[0]);
    sVec2 pos = slot->mPos;
    f32 width;
    if (slot->mFlag) {
        f32 measured;
        f32 least = slot->mPadding;
        measured = textSize.x;
        f32 diff = least - measured;
        width = (diff >= 0.0f) ? least : measured;
    } else {
        width = textSize.x + slot->mPadding;
    }
    sVec2 scale = {1.0f, 1.0f};
#if BUILD_VERSION >= BW2_JP
    scale.y = 1.2f;                     // JP: taller bar
#else
    scale.y = 1.0f;
#endif
    cSprite* right = slot->mpHud->getWidget(0x10F);
    sU8Color colour;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    colour.a = (u8)(colour.a * slot->mAlpha);
    right->setScale(scale);
    right->setColour(colour);
    pos.x = 0.5f * width + slot->mPos.x;
    pos.x += 0.25f;
    right->setPos(pos);
    right->draw(1, 1, 0);
    f32 rest = width - 0.5f * right->getSize().x;
    cSprite* left = slot->mpHud->getWidget(0x10E);
    left->setScale(scale);
    left->setColour(colour);
    pos.x = slot->mPos.x - 0.5f * width;
    f32 leftWidth = left->getSize().x;
    if ((int)leftWidth % 2 == 1) {
        pos.x += 0.25f;
    }
    left->setPos(pos);
    left->draw(1, 1, 0);
    f32 middleWidth = rest - 0.5f * leftWidth;
    cSprite* middle = slot->mpHud->getWidget(0x110);
    scale.x = middleWidth / middle->getSize().x;
    middle->setScale(scale);
    middle->setColour(colour);
    pos.x = slot->mPos.x;
    middle->setPos(pos);
    middle->draw(1, 1, 0);
    sVec2 at = slot->mPos;
    sU8Color textColour;
    textColour.r = gProbeColour[0];
    textColour.g = gProbeColour[1];
    textColour.b = gProbeColour[2];
    textColour.a = gProbeColour[3];
    sU8Color shadow;
    shadow.r = kColourByteBlack.rgba.r;
    shadow.g = kColourByteBlack.rgba.g;
    shadow.b = kColourByteBlack.rgba.b;
    shadow.a = kColourByteBlack.rgba.a;
    textColour.a = (u8)(255.0f * slot->mAlpha);
    shadow.a = (u8)(255.0f * slot->mAlpha);
    at.x -= textSize.x / 2.0f;
#if BUILD_VERSION >= BW2_JP
    at.y -= textSize.y / 2.0f + 2.0f;
#else
    at.y -= textSize.y / 2.0f + 1.0f;
#endif
    textDrawAligned(gFontTable.mpFonts[0], text, &at, &textColour, &shadow, 0, gDrawLayerCount);
}

extern "C" void slotGroupMoveToPos(cHUDPauseMenuGroup* self, const sVec2* pos) {
    self->mSlot.mPos = sumOf(*pos, sPauseGroupHeaderOffset);
    listGroupMoveToPos(self, pos);
}

const sVec2 kGroupDividerSize = {600.0f, 4.0f};      // the group divider's size
const sVec2 kGroupDividerFirstLineOffset = {0.0f, 45.0f};

f32 pauseMenuTwistOffset(f32 value) {
    return value * 14.0f;
}

// the group's divider (widget 0x11E, 600 x 4) above the first list and below the last, faded with the group
extern "C" void hudMenuDrawGroupDivider(cHUDPauseMenuGroup* self) {
    cSprite* line = self->mpHud->getWidget(0x11E);
    if (line) {
        sU8Color colour;
        colour.r = gProbeColour[0];
        colour.g = gProbeColour[1];
        colour.b = gProbeColour[2];
        colour.a = gProbeColour[3];
        colour.a = (u8)(colour.a * self->mAlpha);
        line->setColour(colour);
        sVec2 scale = kGroupDividerSize;
        line->mOrder = (u16)(gDrawLayerCount - 5);
        scale.x = scale.x / line->getSize().x;
        scale.y = scale.y / line->getSize().y;
        line->setScale(scale);
        line->mPos = sumOf(kGroupDividerFirstLineOffset, self->mPos);
        line->draw(1, 1, 0);
        line->mPos = sumOf(kGroupDividerSecondLineOffset, self->mPos);
        line->draw(1, 1, 0);
    }
}

void cHUDPauseMenuGroup::render() {
    slotDrawThreeSpriteBarAndText(&mSlot);
    hudMenuDrawGroupDivider(this);
    cItemListGroup::render();
}

// acts on the shown list's selection: in the group, an item with a page (mConfirmTextId) opens the two-item list with
// that title, else the group acts (activateSelection); in the two-item list, no (activateSelection false) goes back to the group, yes lets the
// group act. False while the list is busy or nothing is selected
extern "C" bool hudMenuActOnSelection(cHUDPausePage* self) {
    if (self->mpCurrent->mbInactive) {
        return false;
    }
    if (self->mpCurrent->getSelectedIndex() < 0) {
        return false;
    }
    if (self->mpCurrent == &self->mGroup) {
        const cHUDTextLine* chosen = (const cHUDTextLine*)self->mpCurrent->getSelectedItem();
        const cHUDFramedText* item = chosen ? chosen->getFramedText() : 0;
        if (item && (u32)item->mConfirmTextId != (u32)kNoConfirmTextId) {
            self->mTexts.mTitleId = item->mConfirmTextId;
            self->select(&self->mTexts);
        } else {
            self->mGroup.activateSelection();
        }
    } else if (self->mpCurrent->activateSelection()) {
        self->mGroup.activateSelection();
    } else {
        self->select(&self->mGroup);
    }
    return true;
}

inline const cHUDFramedText* cHUDTextLine::getFramedText() const {
    return 0;
}

void cHUDPausePage::hide(s8 flag, bool feedback) {
    if (!mpCurrent->mbInactive) {
        cHUDMenuPage::hide(flag, feedback);
        select(&mGroup);
    }
}

void cHUDPausePage::select(cItemListBase* list) {
    if (mpCurrent != list) {
        mpNext = list;
        list->resetSelection();
        if (mpCurrent) {
            mpCurrent->setInactive(1);
        }
        f32 time = 0.375f;
        mSwitching = 1;
        mTimer = time;
    }
}

// the larger of a and b (as maxSelect), the difference a - b left in the caller's d
static inline f32 maxSelectWithDifference(f32 a, f32 b, f32& d) {
    d = a - b;
    return d >= 0.0f ? a : b;
}

// the switch between the lists: the shown one fades out over the first half, the next one in over the second;
// when the time is up the next list is shown
extern "C" void hudMenuUpdateListSwitch(cHUDPausePage* self) {
    f32 left;
    f32 before = self->mTimer;
    f32 progress;
    if (self->mpNext) {
        left = before - gFrameTime;
        progress = left / 0.375f;
        self->mTimer = left;
        progress = clampByNamedDifferences(progress, 0.0f, 1.0f);
    } else {
        progress = 1.0f;
    }
    if (self->mpCurrent) {
        f32 fade = progress / 0.5f - 1.0f;
        f32 low;
        self->mpCurrent->setAlpha(maxSelectWithDifference(minSelect(fade, 1.0f), 0.0f, low));
    }
    if (self->mpNext) {
        f32 fade = (1.0f - progress) / 0.5f - 1.0f;
        f32 low;
        self->mpNext->setAlpha(maxSelectWithDifference(minSelect(fade, 1.0f), 0.0f, low));
    }
    if (self->mTimer <= 0.0f && before > 0.0f) {
        self->mpCurrent = self->mpNext;
        if (self->mpCurrent) {
            self->mpCurrent->setInactive(0);
        }
        self->mSwitching = 0;
        self->mpNext = 0;
    }
}

#if BUILD_VERSION >= BW2_JP
// JP
int cHUDPausePage::isListInactive() {
    if (mpCurrent) {
        return mpCurrent->mbInactive;
    }
    return 0;
}
#endif

cHUDPausePage::~cHUDPausePage() {}

void cItemList::resetSelection() {}

bool cItemList::activateSelection() {
    return true;
}

// the HUD's menu: page 2 first, no page queued, closed; the map page (0x13), the objectives (0x14), the pause
// component (0x15), the messages (0x16) and page 3 (0x17), all from the HUD pool
cHUDPauseMenu::cHUDPauseMenu(cHUD* hud, int variables) : mPage(2) {
    mpHUD = hud;
    mpVariables = variables;
    mFrameState = 0;
    mbMenuOpen = 0;
    mPage = 2;
    mPageChange = 0;
    mNextPage = -1;
    mbClosing = 0;
    mFadeTimer = 0.0f;
    mFrameFadeTimer = 0.0f;
    mbLeaving = 0;
    mSavedSfxVolume = -1.0f;
    mbOpenSoundPending = 0;
    mOpen = false;
    mbOpenedOnMap = 0;
    mbRequestPending = 0;
    mbRequestMap = 0;
    mBlank = 0;
    mpPages[0] = 0;
    mpPages[1] = 0;
    mpPages[2] = 0;
    mpPages[3] = 0;
    mpPages[4] = 0;
    mpMap = new (gHUDComponentPool) cHUDMap((int)this, mpHUD, (cHUDVariables*)mpVariables);
    mpPages[0] = mpMap;
    mpMap->mTitleTextId = 0x13;
    mpPages[1] = new (gHUDComponentPool) cHUDObjectivesPage((int)this, mpHUD);
    mpPages[1]->mTitleTextId = 0x14;
    mpPages[2] = new (gHUDComponentPool) cHUDPausePage((int)this, mpHUD);
    mpPages[2]->mTitleTextId = 0x15;
    mpPages[4] = new (gHUDComponentPool) cHUDMessagesPage((int)this, mpHUD);
    mpPages[4]->mTitleTextId = 0x16;
    mpPages[3] = new (gHUDComponentPool) cHUDControllerScreenPage((int)this, mpHUD);
    mpPages[3]->mTitleTextId = 0x17;
}

void cHUDPauseMenu::releaseTargets() {
    mpMap->releaseTargets();
    for (int i = 0; i < 5; i++) {
        mpPages[i]->releaseTargets();
    }
}

// opens the menu: the controls cleared and rebound for it, the HUD's components hidden, the page shown, the
// driver in mode 3, the volume of the options
extern "C" void hudMenuOpen(cHUDPauseMenu* self, int flag, int) {
    self->mOpen = true;
    gFrameCopyEnabled = 0;
    gControllerTable.resetStates();
    controlsClearOutputs(gPlayerViews[0]);
    gPlayerViews[0]->mpBindings->refillAgain(1);
    hudSetComponentsRenderEnabled(self->mpHUD, 0, 1);
    if (self->mbOpenedOnMap) {
        self->mpPages[0]->show(flag, false);
    } else {
        self->mpPages[self->mPage]->show(flag, false);
    }
    self->mbOpenSoundPending = 1;
    self->mFadeTimer = 0.3f;
    hudPauseMenuSetFrameState(self, 1);
    driverSetNextMode(gGame.mpGameLoop, 3);
    self->mSavedSfxVolume = gSfxVolume;
    gSaveData.mOptions.applyVolume1();
}

// closes the menu: the controls rebound, the page hidden, the volume kept for the next time; the selection
// ends unless item 0x1D is held
extern "C" void hudMenuClose(sHUDMenu* menu, int flag, int) {
    cHUDPauseMenu* self = reinterpret_cast<cHUDPauseMenu*>(menu);
    if (self->mOpen) {
        self->mOpen = false;
        controlsClearOutputs(gPlayerViews[0]);
        gPlayerViews[0]->mpBindings->refillAgain(0);
        if (self->mbOpenedOnMap) {
            self->mpPages[0]->hide(flag, true);
        } else {
            self->mpPages[self->mPage]->hide(flag, true);
        }
        self->mbClosing = 1;
        self->mFadeTimer = 0.3f;
        if (self->mSavedSfxVolume < 0.0f) {
            self->mSavedSfxVolume = 1.0f;
        }
        gSfxVolume = self->mSavedSfxVolume;
        cPlayerController* controller = self->mpHUD->mpController;
        bool held;
        if (controller->mItemDisabled[0x1D]) {
            held = false;
        } else {
            held = controller->mItemStateBits[0x1D] & 1;
        }
        if (!held) {
            controllerDeselect();
        }
    }
}

// the menu's frame: the controls, every page's step; once the shown page has hidden itself after a
// close, the HUD's components come back (only the cursor while the skip prompt shows it) and the menu fades out
// (state 4); a queued page change shows the next or previous page; the open sound once, the controller blip
void cHUDPauseMenu::update() {
    hudMenuUpdateControls(this);
    for (int i = 0; i < 5; i++) {
        if (mpPages[i]) {
            mpPages[i]->step();
        }
    }
    if (!mPageChange && mbClosing && mpPages[mPage]->isHidden()) {
        if (!hudSkipPromptGetShowCursor(mpHUD)) {
            hudSetComponentsRenderEnabled(mpHUD, 1, -1);
        } else {
            hudSetComponentsRenderEnabled(mpHUD, 0, 2);
            hudSetComponentRenderEnabled(mpHUD, 1, true);
        }
        mbClosing = 0;
        gSceneRenderer.resumeRendering();
        hudPauseMenuSetFrameState(this, 4);
        mFrameFadeTimer = 0.1f;
    }
    if (mpPages[mPage]->isHidden()) {
        if (mPageChange == 2) {
            menuGoToNextPage(this);
            mpPages[mPage]->show(mPageChange, true);
            mPageChange = 0;
        } else if (mPageChange == 1) {
            menuGoToPreviousPage(this);
            mpPages[mPage]->show(mPageChange, true);
            mPageChange = 0;
        }
    }
    f32 dt = gFrameTime;
    f32 zero = 0.0f;
    f32 time = mFadeTimer - dt;
    f32 above = time - zero;
    mFadeTimer = (above >= 0.0f) ? time : zero;
    if (mbOpenSoundPending && sOpenSoundFrames++ == 1) {
        hudPlaySoundAtCamera(mpHUD, 0x10, 0, 0);
        mbOpenSoundPending = 0;
        sOpenSoundFrames = 0;
    }
    controllerBlipUpdate(&mBlip, gNoPauseTime);
}

extern "C" void hudPauseMenuSetFrameState(cHUDPauseMenu* self, int value) {
    self->mFrameState = value;
}

// the menu's state
template <class T> static inline int stateOf(const T* menu) {
    return menu->mFrameState;
}

// the paused frame behind the menu: state 1 copies the frame (or waits for a lost controller), 2 pauses the
// renderer, 4 fades the frame out over 0.1 s; then the shown page (or only the map) or, without the full pause menu,
// the text 0x48, and the pointer
void cHUDPauseMenu::render() {
    f32 one;
    f32 zero;
    u32 alpha = 0xFF;
    if (mFrameState == 0) {
        return;
    }
    if (mFrameState == 1) {
        if (gGame.controllerLost()) {
            hudPauseMenuSetFrameState(this, 2);
        } else {
            gFrameCopyEnabled = 0;
            videoCopyFrameRepeated(4);
            hudPauseMenuSetFrameState(this, 2);
            return;
        }
    }
    if (stateOf(this) == 2) {
        gSceneRenderer.pauseRendering();
        hudPauseMenuSetFrameState(this, 3);
    }
    if (mFrameState == 4) {
        f32 dt = gFrameTime;
        f32 left = mFrameFadeTimer - dt;
        one = 1.0f;
        zero = 0.0f;
        f32 under;
        f32 fade = left / 0.1f;
        mFrameFadeTimer = left;
        under = fade - zero;
        f32 clamped = under < 0.0f ? zero : fade;
        f32 over = one - clamped;
        if (over < 0.0f) {
            clamped = one;
        }
        alpha = (int)(clamped * (f32)alpha);
        if (left <= 0.0f) {
            hudPauseMenuSetFrameState(this, 0);
            return;
        }
    }
    if (gGame.controllerLost() && mFrameState != 4) {
        gFrameCopyEnabled = 0;
        videoCopyFrameRepeated(4);
    }
    videoDrawTextureOverOutput((u8)alpha);
    sVec2 textPos;
    if (mFrameState == 4) {
        if (mPage == 0) {
            sGUIColour colour;
            colour.packed = *(u32*)gProbeColour;
            sVec2 pos = variables()->mRadarScreenPos;
            f32 scale = 1.2f;
            hudDrawCursorAt(mpHUD, &pos, &colour, scale);
        }
    } else if (!mBlank) {
        if (gLevelSettings->mpSkuSpecificData && !gLevelSettings->mpSkuSpecificData->mbFullPauseMenu) {
            textPos.x = 300.0f;
            textPos.y = 200.0f;
            hudMenuDrawText(this, &textPos, 0x48, 0, 0);
        } else {
            for (int i = 0; i < 5; i++) {
                if (mbOpenedOnMap) {
                    if (i != 0) {
                        continue;
                    }
                } else if (i == 0) {
                    continue;
                }
                if (mpPages[i]) {
                    mpPages[i]->render();
                }
            }
        }
        if (canUseCursor() && mPage != 0) {
            guiDrawPointer();
        }
    }
}

// a text of the string table at pos (its right end there when right), faded in while the menu opens and out
// while it closes
extern "C" void hudMenuDrawText(cHUDPauseMenu* self, const sVec2* pos, u32 textId, int right, int) {
    sTextEntry entry;
    sVec2 at = *pos;
    sU8Color colour;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    sU8Color shadow;
    shadow.r = kColourByteBlack.rgba.r;
    shadow.g = kColourByteBlack.rgba.g;
    shadow.b = kColourByteBlack.rgba.b;
    shadow.a = kColourByteBlack.rgba.a;
    f32 low = 0.0f;
    f32 span = 0.3f;
    f32 fade = self->mFadeTimer;
    fade /= span;
    f32 d = fade - low;
    fade = d >= 0.0f ? fade : low;
    d = 1.0f - fade;
    fade = d >= 0.0f ? fade : 1.0f;
    int level = (int)(255.0f * fade);
    if (self->mbClosing) {
        colour.a = level;
        shadow.a = level;
    } else {
        colour.a = 0xFF - (u8)level;
        shadow.a = 0xFF - (u8)level;
    }

    entry = *gMissionData->getTextAux(textId);
    wchar_t text[64];
    wideStrCopy(text, entry.mpText);
#if BUILD_VERSION >= BW2_JP
    // JP: centred on a fixed x (200 for the right-hand text, 432 for the other), 1 px higher
    if (right) {
        at.x = 200.0f - 0.5f * (f32)textMeasureWidth(gFontTable.mpFonts[3], text);
    } else {
        at.x = 432.0f - 0.5f * (f32)textMeasureWidth(gFontTable.mpFonts[3], text);
    }
    at.y -= (f32)((fontGetScaledHeight(gFontTable.mpFonts[3]) >> 1) + 1);
#else
    if (right) {
        at.x -= (f32)textMeasureWidth(gFontTable.mpFonts[3], text);
    }
    at.y -= (f32)(fontGetScaledHeight(gFontTable.mpFonts[3]) >> 1);
#endif
    textDrawAligned(gFontTable.mpFonts[3], text, &at, &colour, &shadow, 0, gDrawLayerCount);
}

extern "C" void menuForwardToMapPage(cHUDPauseMenu* self, int a, int b, int c) {
    if (self->mpPages[0]) {
        mapHudSetViewSprites(static_cast<cHUDMap*>(self->mpPages[0]), a, b, c);
    }
}

extern "C" void pauseMenuSetMapZoomFromLevel(cHUDPauseMenu* self) {
    if (self->mpPages[0]) {
        hudSetMapViewZoomFromLevel(static_cast<cHUDMap*>(self->mpPages[0]));
    }
}

// A menu button pressed this frame (item of the controller's state bits, unless it is disabled)
static inline bool menuButtonPressed(cPlayerController* controller, int item) {
    if (controller->mItemDisabled[item]) {
        return false;
    }
    return (controller->mItemStateBits[item] >> 1) & 1;
}

// the menu's controls: the pointer; with no fade running, item 0x60 opens the menu on the map, item 0x76 on
// the shown page; a request opens it (state 0, no prompt) or closes it (state 3) once the page has finished its fade;
// while open (full pause menu), items 0x6A / 0x69 and clicks on the two arrows turn the pages
extern "C" void hudMenuUpdateControls(cHUDPauseMenu* self) {
    if (self->mbLeaving) {
        return;
    }
    if (canUseCursor()) {
        guiUpdatePointer();
    }
#if BUILD_VERSION >= BW2_JP
    if (gCameraFade.mState == 1 && !self->mBlank && !cControllerWatcher::get().mPaused
        && !self->mpPages[self->mPage]->isListInactive()) {
#else
    if (gCameraFade.mState == 1 && !self->mBlank && !cControllerWatcher::get().mPaused) {
#endif
        cPlayerController* controller = (cPlayerController*)gPlayerControllers->mpPlayer[0];
        if (menuButtonPressed(controller, 0x60)) {
            self->mbRequestPending = 1;
            self->mbRequestMap = 1;
        } else if (menuButtonPressed(controller, 0x76)) {
            self->mbRequestPending = 1;
            self->mbRequestMap = 0;
        }
    }
    if (self->mbRequestPending) {
        if (gFrontendPageStack.mAction == 3 && self->mFrameState == 3) {
            self->mPageChange = 0;
            hudMenuClose((sHUDMenu*)self, 0, 1);
        }
        if (self->mpPages[self->mPage]->isShown() || self->mpPages[self->mPage]->isHidden()) {
            self->mPageChange = 0;
            int state = self->mFrameState;
            if (self->mBlank) {
                state = 0;
            }
            switch (state) {
            case 0:
                if (!hudIsListComponentActiveNoCheck(self->mpHUD)) {
                    self->mbOpenedOnMap = self->mbRequestMap;
                    hudMenuOpen(self, (s8)(u8)self->mPageChange, 1);
                    self->mbRequestPending = 0;
                }
                break;
            case 3:
                if (self->mbRequestMap == self->mbOpenedOnMap) {
                    self->mbRequestPending = 0;
                }
                hudMenuClose((sHUDMenu*)self, (s8)(u8)self->mPageChange, 1);
                break;
            }
        }
    }
    if ((!gLevelSettings->mpSkuSpecificData || gLevelSettings->mpSkuSpecificData->mbFullPauseMenu) && self->mFrameState == 3 &&
        (self->mpPages[self->mPage]->isShown() || self->mpPages[self->mPage]->isHidden())) {
        if (menuButtonPressed((cPlayerController*)gPlayerControllers->mpPlayer[0], 0x6A)) {
            self->mpPages[self->mPage]->hide(2, true);
            self->mPageChange = 2;
            self->mNextPage = -1;
        }
        if (menuButtonPressed((cPlayerController*)gPlayerControllers->mpPlayer[0], 0x69)) {
            self->mpPages[self->mPage]->hide(1, true);
            self->mPageChange = 1;
            self->mNextPage = -1;
        }
        if (canUseCursor()) {
            if (self->mBounds6C.mEnabled && guiUpdateBoundsHit(&self->mBounds6C)) {
                if (menuButtonPressed((cPlayerController*)gPlayerControllers->mpPlayer[0], 0x63)) {
                    self->mpPages[self->mPage]->hide(1, true);
                    self->mPageChange = 1;
                    self->mNextPage = -1;
                }
            } else {
                self->mBounds6C.mHit = 0;
            }
            if (self->mBounds84.mEnabled && guiUpdateBoundsHit(&self->mBounds84)) {
                if (menuButtonPressed((cPlayerController*)gPlayerControllers->mpPlayer[0], 0x63)) {
                    self->mpPages[self->mPage]->hide(2, true);
                    self->mPageChange = 2;
                    self->mNextPage = -1;
                }
            } else {
                self->mBounds84.mHit = 0;
            }
        }
    }
}

extern "C" void menuGoToNextPage(cHUDPauseMenu* self) {
    s8 next = self->mNextPage;
    if (next >= 0) {
        self->mPage = next;
        self->mNextPage = -1;
    } else {
        do {
            self->mPage = self->mPage + 1;
            menuWrapPageNumber(self);
        } while (self->mpPages[self->mPage] == 0);
    }
}

extern "C" void menuGoToPreviousPage(cHUDPauseMenu* self) {
    s8 next = self->mNextPage;
    if (next >= 0) {
        self->mPage = next;
        self->mNextPage = -1;
    } else {
        do {
            self->mPage = self->mPage - 1;
            menuWrapPageNumber(self);
        } while (self->mpPages[self->mPage] == 0);
    }
}

extern "C" void menuWrapPageNumber(cHUDPauseMenu* self) {
    if (self->mPage <= 0) {
        self->mPage = 4;
    }
    if (self->mPage >= 5) {
        self->mPage = 1;
    }
}

extern "C" void menuForwardToMessagePage(cHUDPauseMenu* self, u16 text, u32 style, void* emitter, int a) {
    if (self->mpPages[4]) {
        hudMessageListPush(static_cast<cHUDMessagesPage*>(self->mpPages[4]), text, style, emitter, a);
    }
}

extern "C" void pauseMenuRenderMapToTarget(cHUDPauseMenu* self) {
    mapHudRenderViewsToTarget(self->mpMap);
}

extern "C" void hudMenuSwitchToPage(cHUDPauseMenu* self, int page) {
    if (page != self->mPage) {
        self->mpPages[self->mPage]->hide(2, true);
        self->mNextPage = page;
        self->mPageChange = 2;
    }
}

extern "C" void hudMenuSetBlank(cHUDPauseMenu* self, bool on) {
    if (on) {
        if (self->mBlank) {
            return;
        }
        self->mbRequestPending = 1;
        self->mbRequestMap = 1;
        self->mBlank = 1;
    } else {
        if (!self->mBlank) {
            return;
        }
        self->mbRequestPending = 1;
        self->mbRequestMap = 1;
        self->mBlank = 0;
    }
}

cHUDPauseMenu::~cHUDPauseMenu() {}

// the static initialiser
cSizeClassPool gHUDComponentPool(&gLevelTag, 1);

