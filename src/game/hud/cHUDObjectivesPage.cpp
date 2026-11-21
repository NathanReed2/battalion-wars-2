// HUD components that fade (cHUDMenuPage and the classes built on it), a list holder (cHUDModalList), the list classes.

// class order: cHUDModalListItems, cHUDModalList
#include "game/cHUDMenuPage.h"
#include "game/cHUDModalListItems.h"
#include "game/cHUDModalList.h"
#include "game/cHUDObjectivesPage.h"
#include "game/version.h"
#include "game/cHUDClickableTextInl.h"
#include "game/cObjective.h"
#include "game/net/cGame.h"
#include "game/net/cNetGame.h"
#include "game/cHUD.h"
#include "game/cPanelSprites.h"
#include "game/cHUDVariables.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/net/cPlayerController.h"
#include "game/net/sVec2.h"
#include "game/startup_calls.h"
#include "game/gNoObject.h"
#include "game/cHUDMessageBox.h"
#include "game/cSprite.h"
#include "game/cFontTable.h"
#include "game/cSizeClassPool.h"
#include "game/cSceneRenderer.h"
#include "game/cHUDFramedText.h"
#include "game/sSpriteBounds.h"
#include "game/net/cMissionData.h"
#include "game/net/sFont.h"
#include "game/engine_unit_calls.h"
#include "game/msl_math_calls.h"
#include "game/scalar_ops.h"
#include "game/cFont.h"
#include "game/cLog.h"

extern f32 gFrameTime;                // time of one frame
extern s32 gDrawLayerCount;                // number of draw layers
extern cSizeClassPool gHUDPool;     // the pool of the HUD items

static f32 sObjectiveBarOffsetY = -170.0f;      // offset of the objective bar under the component's position
#if BUILD_VERSION >= BW2_EU
static f32 sHeadingTextOffsetX = -243.0f;      // EU: the panel is wider (room for the translations)
#else
static f32 sHeadingTextOffsetX = -188.0f;      // x offset of the heading text
#endif
static sVec2 sObjectiveBarShift;              // added to the component's x; never written here

extern const sVec2 gPanelRightItemOffset;    // cHUDMenuPage.cpp
extern const s32 gPanelItemTextId[1];        // cHUDMenuPage.cpp
extern sVec2 gPanelLeftItemOffset;           // cHUDMenuPage.cpp

static inline sGUIColour colourOf(const u8* bytes) {
    sGUIColour colour;
    colour.packed = *(const u32*)bytes;
    return colour;
}

static inline void* operator new(unsigned long size, cSizeClassPool& pool) {
    return pool.alloc(size);
}

static inline sVec2 operator-(const sVec2& a, const sVec2& b) {
    sVec2 difference;
    difference.x = a.x - b.x;
    difference.y = a.y - b.y;
    return difference;
}

static inline sVec2 operator+(const sVec2& a, const sVec2& b) {
    sVec2 sum;
    sum.x = a.x + b.x;
    sum.y = a.y + b.y;
    return sum;
}

cHUDObjectivesPage::cHUDObjectivesPage(int value, cHUD* hud)
    : cHUDMenuPage(value, hud), mItem640(false, kColourByteBlack),
      mItem688(0x118, 2, 8, true, colourOf(gProbeColour)) {   // both inlined here
    mpHUD = hud;
    for (int i = 0; i < 8; i++) {
        mLines[i][0] = 0;
    }
    mItem640.mpHud = hud;
    mItem640.mTextId = gPanelItemTextId[0];
    mItem640.mConfirmTextId = kNoConfirmTextId;
    mItem688.mpHud = hud;
}

cHUDObjectivesPage::~cHUDObjectivesPage() {}

void cHUDObjectivesPage::updatePage() {
    if (isShown()) {
        item640()->update();
        item688()->update();
    }
}

// an item placed at a position passed by value
static inline void placeItem(cHUDFramedText* item, sVec2 pos) {
    item->mPos = pos;
}

void cHUDObjectivesPage::render() {
    drawFrame(0, 576.0f, 360.0f, 0);
    objectiveBarDrawHeadingsAndObjectives(this);
    sVec2 pos = *getShownPosition() + gPanelLeftItemOffset;
    placeItem(&mItem640, pos);
    item640()->draw();
    pos = *getShownPosition() + gPanelRightItemOffset;
    placeItem(&mItem688, pos);
    item688()->draw();
}

extern "C" void objectiveBarDrawHeadingsAndObjectives(cHUDObjectivesPage* self) {
    sVec2 pos = *self->getShownPosition();
    sTextEntry entry;
    wchar_t text[64];
    const sVec2* center = self->getShownPosition();
    pos.x = center->x;
    pos.y = center->y + sObjectiveBarOffsetY;
    pos.x += sObjectiveBarShift.x;
    hudDrawThreeSpriteBar(self, &pos);
    pos.x = sHeadingTextOffsetX + self->getShownPosition()->x;
#if BUILD_VERSION >= BW2_JP
    pos.y = pos.y - 13.0f;              // JP: headings 1 px higher
#else
    pos.y = pos.y - 12.0f;
#endif
    entry = *gMissionData->getTextAux(4);
    wideStrCopy(text, entry.mpText);
    textDrawAligned(gFontTable.mpFonts[3], text, &pos, (sU8Color*)gProbeColour, &kColourByteBlack.rgba, 0, gDrawLayerCount);
    pos.y += 33.0f;
    objectiveBarDrawObjectives(self, &pos, 1);
    if (objectiveBarHasSecondaryObjectives(self)) {
        pos.x = sObjectiveBarShift.x + self->getShownPosition()->x;
        pos.y += 20.0f;
        hudDrawThreeSpriteBar(self, &pos);
        pos.x = sHeadingTextOffsetX + self->getShownPosition()->x;
#if BUILD_VERSION >= BW2_JP
        pos.y = pos.y - 13.0f;
#else
        pos.y = pos.y - 12.0f;
#endif
        entry = *gMissionData->getTextAux(5);
        wideStrCopy(text, entry.mpText);
        textDrawAligned(gFontTable.mpFonts[3], text, &pos, (sU8Color*)gProbeColour, &kColourByteBlack.rgba, 0, gDrawLayerCount);
        pos.y += 33.0f;
        objectiveBarDrawObjectives(self, &pos, 0);
    }
}

extern "C" void hudDrawThreeSpriteBar(cHUDObjectivesPage* self, sVec2* pos) {
#if BUILD_VERSION >= BW2_EU
    static f32 sObjectiveBarWidth = 510.0f;       // EU: wider
#else
    static f32 sObjectiveBarWidth = 400.0f;       // width of the objective bar
#endif
    sVec2 scale = {1.0f, 1.0f};
    f32 width = sObjectiveBarWidth;
#if BUILD_VERSION >= BW2_JP
    scale.y = 1.2f;                     // JP: taller bar
#else
    scale.y = 1.0f;
#endif
    sU8Color colour;

    cSprite* right = self->mpHUD->getWidget(0x10F);
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    right->setScale(scale);
    right->setColour(colour);
    pos->x = 0.5f * sObjectiveBarWidth + self->getShownPosition()->x;
    right->setPos(*pos);
    right->draw(1, 1, 0);
    width = width - 0.5f * right->getSize().x;

    cSprite* left = self->mpHUD->getWidget(0x10E);
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    left->setScale(scale);
    left->setColour(colour);
    pos->x = 0.25f + (self->getShownPosition()->x - 0.5f * sObjectiveBarWidth);
    left->setPos(*pos);
    left->draw(1, 1, 0);
    width = width - 0.5f * left->getSize().x;

    cSprite* middle = self->mpHUD->getWidget(0x110);
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    scale.x = width / middle->getSize().x;
    middle->setScale(scale);
    middle->setColour(colour);
    pos->x = self->getShownPosition()->x;
    middle->setPos(*pos);
    middle->draw(1, 1, 0);
}

static f32 sObjectiveMarkerScale = 0.8f;         // scale of the marker beside an objective

// the text's indent from the bar's centre (its second word is never read)
#if BUILD_VERSION >= BW2_EU
extern const sVec2 sObjectiveTextIndent = {223.0f, 0.0f};   // EU: wider
#else
extern const sVec2 sObjectiveTextIndent = {168.0f, 0.0f};
#endif

extern "C" void objectiveBarDrawObjectives(cHUDObjectivesPage* self, sVec2* pos, int flag) {
    cObjective* objective = objectiveCursorBegin(0);
    u32 fontHeight = fontGetScaledHeight(gFontTable.mpFonts[3]);
    cFontTable* fonts = &gFontTable;
    while (objective) {
        bool wanted = false;
        if (flag && !(objective->mFlags & 4)) {
            wanted = true;
        }
        if (!flag && (objective->mFlags & 4)) {
            wanted = true;
        }
        if (wanted) {
            bool visible = true;
            if (gGame.mIsNetworkGame) {
                visible = objectiveHasPlayerBit(objective, gGame.mpSession->getLocalPlayer());
            }
            if (visible) {
                int textBase = objective->mText;
                int index = textBase + gMissionData->getTextCount();
                sTextEntry entry = *gMissionData->getTextAux(index);
                const wchar_t* source = entry.mpText;
                if (source && source[0]) {
                    pos->x = self->getShownPosition()->x - sObjectiveTextIndent.x;
                    sU8Color colour = objective->mColour;
                    if (objective->mFlags & 2) {
                        colour.a = 190;
                    } else {
                        colour.a = 255;
                    }
                    cSprite* marker;
                    if (!(objective->mFlags & 2)) {
                        if (!(objective->mFlags & 4)) {
                            marker = self->mpHUD->getWidget(0xB0);
                        } else {
                            marker = self->mpHUD->getWidget(0xB1);
                        }
                    } else {
                        marker = self->mpHUD->getWidget(0xB2);
                    }
                    pos->x -= 25.0f;
#if BUILD_VERSION >= BW2_JP
                    pos->y += 12.0f;            // JP: the marker 2 px lower
#else
                    pos->y += 10.0f;
#endif
                    marker->setScale(sObjectiveMarkerScale);
                    marker->setPos(*pos);
                    marker->setColour(colour);
                    marker->draw(1, 1, 0);
                    pos->x += 25.0f;
#if BUILD_VERSION >= BW2_JP
                    pos->y -= 12.0f;
#else
                    pos->y -= 10.0f;
#endif
                    wchar_t text[256];
                    const sTextEntry* shown = &entry;
                    if (source) {
                        wideStrCopy(text, shown->mpText);
                    } else {
                        text[0] = 0;
                    }
#if BUILD_VERSION >= BW2_EU
                    textLayoutWrapLines(text, (sFont*)fonts->mpFonts[3], 490, self->mLines);   // EU: wider wrap for the longer translations
#else
                    textLayoutWrapLines(text, (sFont*)fonts->mpFonts[3], 380, self->mLines);
#endif
                    for (int i = 0; self->mLines[i][0]; i++) {
                        textDrawAligned(fonts->mpFonts[3], self->mLines[i], pos, &colour, &kColourByteBlack.rgba, 0, gDrawLayerCount);
                        sFont* lineFont = (sFont*)fonts->mpFonts[3];
                        s16 lineHeight = (s16)((f32)lineFont->mHeight * lineFont->mScale);
                        pos->y = pos->y + (f32)(lineHeight - 5);
                    }
                }
                sFont* endFont = (sFont*)fonts->mpFonts[3];
                s16 endHeight = (s16)((f32)endFont->mHeight * endFont->mScale);
                pos->y -= (f32)(endHeight - 5);
                pos->y += (f32)(fontHeight + 5);
            }
        }
        objective = objectiveCursorNext(0);
    }
}

// the caller passes the component, which is not read
extern "C" bool objectiveBarHasSecondaryObjectives(cHUDObjectivesPage*) {
    cObjective* objective = objectiveCursorBegin(0);
    while (objective) {
        bool visible = true;
        if (gGame.mIsNetworkGame) {
            visible = objectiveHasPlayerBit(objective, gGame.mpSession->getLocalPlayer());
        }
        if (visible && (objective->mFlags & 4)) {
            return true;
        }
        objective = objectiveCursorNext(0);
    }
    return false;
}

cHUDModalList::cHUDModalList(cHUD* hud, int value) {
    cHUDFramedText* item = new (gHUDPool) cHUDFramedText(false, kColourByteBlack);
    mpText = item;
    mList.setItems((void**)&mpText, 0, true, false);
    sVec2 spot;
    sVec2 offset;
    offset.x = 0.0f;
    offset.y = 40.0f;
    sVec2 offsetCopy = offset;
    spot.x = 320.0f;
    spot.y = 240.0f;
    mList.mPos.x = spot.x;
    mList.mPos.y = spot.y;
    mList.mRowOffsetY = -20.0f;
    mList.mCellSpacing = offsetCopy;
    mList.mColumns = 1;
    itemListComponentSetAlpha(this, 1.0f);
    mTextId = 0xCE;
    mbActive = 0;
    mList.setOwner(value, hud);
}

void cHUDModalList::update() {
    if (mbActive) {
        mList.update();
    }
}

void cHUDModalList::render() {
    if (mbActive) {
        sU8Color background;
        background.r = 60;
        background.g = 60;
        background.b = 60;
        background.a = 160;
        sVec2 temp;
        sVec2 pos = mList.mPos;
        sVec2 size;
        size.x = 300.0f;
        size.y = 100.0f;
        gSceneRenderer.pauseRendering();

        cSprite* fill = mList.mpHud->getWidget(0xAD);
        fill->mOrder = gDrawLayerCount - 5;
        fill->setPos(pos);
        temp.x = size.x / fill->getSize().x;
        temp.y = size.y / fill->getSize().y;
        fill->setScale(temp);
        fill->setColour(background);
        fill->draw(1, 1, 0);

        cSprite* top = mList.mpHud->getWidget(0xA9);
        top->mOrder = gDrawLayerCount - 5;
        temp.x = pos.x;
        temp.y = 10.0f + (pos.y - size.y / 2.0f);
        top->setPos(temp);
        top->drawFrame();
        temp.x = (size.x - 38.0f) / top->getSize().x;
        temp.y = 1.0f;
        top->setScale(temp);
        top->draw(1, 1, 0);

        cSprite* bottom = mList.mpHud->getWidget(0xAA);
        bottom->mOrder = gDrawLayerCount - 5;
        temp.x = pos.x;
        temp.y = size.y / 2.0f + pos.y - 10.0f;
        bottom->setPos(temp);
        bottom->drawFrame();
        temp.x = (size.x - 38.0f) / bottom->getSize().x;
        temp.y = 1.0f;
        bottom->setScale(temp);
        bottom->draw(1, 1, 0);

        cSprite* left = mList.mpHud->getWidget(0xAB);
        left->mOrder = gDrawLayerCount - 5;
        temp.x = 7.0f + (pos.x - size.x / 2.0f) - 3.5f;
        temp.y = pos.y;
        left->setPos(temp);
        left->drawFrame();
        temp.x = 1.0f;
        temp.y = (size.y - 52.0f) / left->getSize().y;
        left->setScale(temp);
        left->draw(1, 1, 0);

        cSprite* right = mList.mpHud->getWidget(0xAC);
        right->mOrder = gDrawLayerCount - 5;
        temp.x = size.x / 2.0f + pos.x - 7.0f;
        temp.y = pos.y;
        right->setPos(temp);
        right->drawFrame();
        temp.x = 1.0f;
        temp.y = (size.y - 52.0f) / right->getSize().y;
        right->setScale(temp);
        right->draw(1, 1, 0);

        cSprite* topLeft = mList.mpHud->getWidget(0xA5);
        topLeft->mOrder = gDrawLayerCount - 5;
        temp.x = 7.0f + (pos.x - size.x / 2.0f);
        temp.y = 10.0f + (pos.y - size.y / 2.0f);
        topLeft->setPos(temp);
        topLeft->drawFrame();
        temp.x = 1.0f;
        temp.y = 1.0f;
        topLeft->setScale(temp);
        topLeft->draw(1, 1, 0);

        cSprite* bottomLeft = mList.mpHud->getWidget(0xA7);
        bottomLeft->mOrder = gDrawLayerCount - 5;
        temp.x = 7.0f + (pos.x - size.x / 2.0f);
        temp.y = size.y / 2.0f + pos.y - 10.0f;
        bottomLeft->setPos(temp);
        bottomLeft->drawFrame();
        temp.x = 1.0f;
        temp.y = 1.0f;
        bottomLeft->setScale(temp);
        bottomLeft->draw(1, 1, 0);

        cSprite* topRight = mList.mpHud->getWidget(0xA6);
        topRight->mOrder = gDrawLayerCount - 5;
        temp.x = size.x / 2.0f + pos.x - 7.0f;
        temp.y = 49.5f + (pos.y - size.y / 2.0f);
        topRight->setPos(temp);
        topRight->drawFrame();
        temp.x = 1.0f;
        temp.y = 1.0f;
        topRight->setScale(temp);
        topRight->draw(1, 1, 0);

        cSprite* bottomRight = mList.mpHud->getWidget(0xA8);
        bottomRight->mOrder = gDrawLayerCount - 5;
        temp.x = size.x / 2.0f + pos.x - 7.0f;
        temp.y = 30.0f + (size.y / 2.0f + pos.y);
        bottomRight->setPos(temp);
        bottomRight->drawFrame();
        temp.x = 1.0f;
        temp.y = 1.0f;
        bottomRight->setScale(temp);
        bottomRight->draw(1, 1, 0);

        mList.render();
        pos.x = mList.mPos.x;
        pos.y = mList.mPos.y;
        sTextEntry entry;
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
        colour.a = (u8)(255.0f * mList.mAlpha);
        shadow.a = (u8)(255.0f * mList.mAlpha);
        entry = *gMissionData->getTextAux(mTextId);
        wchar_t text[64];
        wideStrCopy(text, entry.mpText);
        sFont* font = (sFont*)gFontTable.mpFonts[3];
        s16 height = (s16)((f32)font->mHeight * font->mScale);
        f32 halfHeight = 0.5f * (f32)height;
        pos.y = pos.y - halfHeight;
        textDrawWideOutlined(font, text, &pos, (int)(0.5f * size.x + pos.x - 30.0f), &colour, &shadow, 1, gDrawLayerCount);
        gSceneRenderer.resumeRendering();
    }
}

extern "C" void itemListComponentSetAlpha(cHUDModalList* self, f32 value) {
    self->mList.setAlpha(value);
}

cHUDModalList::~cHUDModalList() {}

bool cHUDModalListItems::activateSelection() {
    return true;
}

void cHUDModalListItems::resetSelection() {}
