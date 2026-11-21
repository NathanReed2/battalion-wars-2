// HUD components: the controller screen page, the bar drawing helpers and the HUD list component.
#include "game/cHUDCursor.h"
#include "game/cHUDPopupBox.h"
#include "game/cHUDPageTitle.h"
#include "game/cHUDControllerScreenPage.h"
#include "game/cHUDCapturePointList.h"
#include "game/cLevelSettings.h"
#include "game/net/cGame.h"
#include "game/cHUD.h"
#include "game/cHUDVariables.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/net/cPlayerController.h"
#include "game/net/sVec2.h"
#include "game/cSprite.h"
#include "game/cCapturePoint.h"
#include "game/cHUDMap.h"
#include "game/cHUDMapObjectCollector.h"
#include "game/sMapView.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/net/cControllerWatcher.h"
#include "game/startup_calls.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetObject.h"
#include "game/net/cNetPlayerUnits.h"
#include "game/net/cObjectPoolList.h"
#include "game/sGUIState.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cPlayerControllerViewClass.h"
#include "game/net/cPlayerInput.h"
#include "game/net/cControlBindingList.h"
#include "game/gameLoop_calls.h"
#include "game/msl_math_calls.h"
#include "MSL/cmath"
#include "game/cViewer.h"
#include "game/gNoObject.h"
#include "game/cAirVehicle.h"
#include "game/cGroundVehicle.h"
#include "game/cWaterVehicle.h"
#include "game/cWaterVehicleBase.h"
#include "game/cHUDPauseMenu.h"
#include "game/cFontTable.h"
#include "game/cSceneRenderer.h"
#include "game/cArmyPageSource.h"
#include "game/cPage.h"
#include "game/sPageEntry.h"
#include "game/cSizeClassPool.h"
#include "game/cMemTag.h"
#include "game/net/cPageManager.h"
#include "game/findObject.h"
#include "game/cGridBlockerPoolEntry.h"
#include "game/cGridBlockerPool.h"
#include "game/cBuildingImp.h"
#include "game/net/sProbe.h"
#include "game/cHUDFramedText.h"
#include "game/engine_unit_calls.h"
#include "game/net/cMissionData.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "game/cViewControls.h"
#include "game/hudTargetMarker.h"
#include "game/drawState.h"
#include "game/cStrategicInstallation.h"

extern "C" {
extern f32 gFrameTime;
extern u8 gWideScreen;                         // wide screen
extern u32 gNumLocalViews;                        // number of local views
extern u8 kColourByteCyan[4];                      // the air bar colour
extern u8 kColourByteYellow[4];                      // the highlight colour of the control texts
extern const s32 gPanelItemTextId[1];               // text id of the clickable item (defined in cHUDObjectivesPage)
extern cViewer* gLocalViews[];            // the views of the local players
extern s32 gDrawLayerCount;                        // number of draw layers
extern const f32 kProjectileReachFactor;
u32 unitComputeArmyColour(cUnit* unit);                                       // (returns an sU8Color)
}

static inline f32 lowClamp(f32 value, f32 lo) {
    if (value < lo) {
        value = lo;
    }
    return value;
}

static inline f32 highClamp(f32 value, f32 hi) {
    if (value > hi) {
        value = hi;
    }
    return value;
}

extern cMemTag gLevelTag;                    // memory tag of the HUD
extern cSizeClassPool gHUDPool;                 // the pool of the HUD items
extern u8 kColourByteRed[4];                      // the colour of the capture marker
extern f32 gVideoFrameSeconds;                        // seconds per frame
extern u32 gRetracesPerFrame;                        // frames per update

// the time of one game update (cRenderParams has the same inline)
static inline f32 updateTime() {
    return gVideoFrameSeconds * (f32)gRetracesPerFrame;
}
extern sVec2 gPanelLeftItemOffset;                      // cHUDObjectivesPage
extern const sVec2 gPanelRightItemOffset;

static inline void* operator new(unsigned long size, cSizeClassPool& pool) {
    return pool.alloc(size);
}

#include "game/sVec2Ops.h"

static inline sGUIColour colourOf(const u8* bytes) {
    sGUIColour colour;
    colour.packed = *(const u32*)bytes;
    return colour;
}

// a colour returned by value (the word through a stack copy)
static inline sU8Color wordColour(u32 word) {
    union {
        u32 word;
        sU8Color colour;
    } colour;
    colour.word = word;
    return colour.colour;
}

cHUDControllerScreenPage::cHUDControllerScreenPage(int value, cHUD* hud)
    : cHUDMenuPage(value, hud), mbZooming(0), mPanOffset(kVec2Zero), mPanTarget(kVec2Zero), mbHighlight(0),
      mItem60(false, kColourByteBlack), mItemA8(0x118, 2, 8, true, colourOf(gProbeColour)) {
    mpHUD = hud;
    mZoom = 1.0f;
    mZoomTarget = 0.0f;
    mItem60.mpHud = hud;
    mItem60.mTextId = gPanelItemTextId[0];
    mItem60.mConfirmTextId = kNoConfirmTextId;
    mItemA8.mpHud = hud;
}

#include "game/cHUDClickableTextInl.h"
#include "game/cFont.h"
#include "game/cLog.h"

cHUDControllerScreenPage::~cHUDControllerScreenPage() {}

void cHUDControllerScreenPage::updatePage() {
    if (isShown()) {
        item60()->update();
        itemA8()->update();
    }
}

static inline void placeAt(sVec2& dst, sVec2 pos) { dst = pos; }

void cHUDControllerScreenPage::render() {
    drawFrame(0, 576.0f, 360.0f, 0);    // 576: the frame width
    hudDrawControlPictures(this);
    hudDrawControlTexts(this);
    sVec2 p = *getShownPosition() + gPanelLeftItemOffset;
    placeAt(mItem60.mPos, p);
    item60()->draw();
    p = *getShownPosition() + gPanelRightItemOffset;
    placeAt(mItemA8.mPos, p);
    itemA8()->draw();
}

static inline cHUDPauseMenu* pauseMenuOf(const cHUDControllerScreenPage* self) { return reinterpret_cast<cHUDPauseMenu*>(self->mpMenu); }

// the text of control line i (the vehicle's own text when the local unit is a vehicle), -1 when the line is
// off in this multiplayer mode
extern "C" int hudGetControlLineTextId(const cHUDControllerScreenPage* self, u32 i) {
    cNetObject* unit;
    int id = -1;
    if (pauseMenuOf(self) && pauseMenuOf(self)->variables()) {
        id = (&pauseMenuOf(self)->variables()->mControllerScreenTextIndexFake0)[i];
        unit = gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : self->mpHUD->mHUDNumber]->mpLocalUnit;
        if (unit) {
            if (unit->isKindOf(&cAirVehicle::sClass)) {
                id = (&pauseMenuOf(self)->variables()->mAVControllerScreenTextIndexFake0)[i];
            } else if (unit->isKindOf(&cGroundVehicle::sClass)) {
                id = (&pauseMenuOf(self)->variables()->mGVControllerScreenTextIndexFake0)[i];
            } else if (unit->isKindOf(&cWaterVehicle::sClass)) {
                id = (&pauseMenuOf(self)->variables()->mWVControllerScreenTextIndexFake0)[i];
            }
        }
        if (!gameMatchesMultiplayerMode(self, (&pauseMenuOf(self)->variables()->mMPOnlyControllerScreenTextFake0)[i])) {
            id = -1;
        }
    }
    return id;
}

extern "C" bool gameMatchesMultiplayerMode(const void*, int mode) {
    cLevelSettings* level = gLevelSettings;
    bool multi = true;
    if (!gGame.mIsNetworkGame) {
        bool several = false;
        if (level && level->mNumPlayers > 1) {
            several = true;
        }
        if (!several) {
            multi = false;
        }
    }
    switch (mode) {
    case 0:
        return true;
    case 1:
        return !multi;
    case 2:
        return multi;
    case 3:
        if (multi && level && level->mLevelType == 4) {
            return true;
        }
        return false;
    default:
        return true;
    }
}

// the controller picture and the line sprite of each shown control text
extern "C" void hudDrawControlPictures(cHUDControllerScreenPage* self) {
    if (self->menu() && self->menu()->variables()) {
        cHUDVariables* variables = self->menu()->variables();
        sVec2 pos;
        pos = *self->getShownPosition() - variables->mControllerScreenSpriteOffset;
        cSprite* sprite = self->mpHUD->getWidget(0xD2);
        if (sprite) {
            sprite->mOrder = gDrawLayerCount - 5;
            sprite->setColour(colourOf(gProbeColour).rgba);
            sprite->setPos(pos);
            sprite->draw(1, 1, 0);
        }
        for (u32 i = 0; i < 17; i++) {
            if (hudGetControlLineTextId(self, i) != -1) {
                pos = *self->getShownPosition() + (&self->menu()->variables()->mControllerScreenLinePosFake0)[i];
                sprite = self->mpHUD->getWidget(i + 0xF8);
                if (sprite) {
                    sprite->mOrder = gDrawLayerCount - 5;
                    sprite->setColour(colourOf(gProbeColour).rgba);
                    sprite->setPos(pos);
                    sprite->draw(1, 1, 0);
                }
            }
        }
    }
}

// the shown control texts (0x94 and 0x95 both as 0x94, highlighted by mbHighlight)
extern "C" void hudDrawControlTexts(cHUDControllerScreenPage* self) {
    if (self->menu() && self->menu()->variables()) {
        for (u32 i = 0; i < 17; i++) {
            int id = hudGetControlLineTextId(self, i);
#if BUILD_VERSION >= BW2_JP
            if (id == 0x2B) {
                id = -1;            // JP: text 0x2B is not drawn
            }
#endif
            if (id != -1) {
                sVec2 pos = (&self->menu()->variables()->mControllerScreenTextPosFake0)[i] + *self->getShownPosition();
                s32 just = (&self->menu()->variables()->mControllerScreenTextJustFake0)[i];
                if (id != 0x94 && id != 0x95) {
                    hudDrawStringTableText(self, id, &pos, just, 0);
                } else {
                    hudDrawStringTableText(self, 0x94, &pos, just, self->mbHighlight);
                }
            }
        }
    }
}

// one text of the string table at pos, in the probe colour or highlighted
extern "C" void hudDrawStringTableText(cHUDControllerScreenPage* self, u32 id, sVec2* pos, int just, u8 highlight) {
    sTextEntry entry;
    wchar_t text[64];
    entry = *gMissionData->getTextAux(id);
    if (entry.mpText) {
        wideStrCopy(text, entry.mpText);
        sU8Color colour;
        colour.r = (highlight ? kColourByteYellow : gProbeColour)[0];
        colour.g = (highlight ? kColourByteYellow : gProbeColour)[1];
        colour.b = (highlight ? kColourByteYellow : gProbeColour)[2];
        colour.a = (highlight ? kColourByteYellow : gProbeColour)[3];
        textDrawAligned(gFontTable.mpFonts[3], text, pos, &colour, &kColourByteBlack.rgba, (u16)just, gDrawLayerCount);
    }
}

#if BUILD_VERSION >= BW2_JP
// JP
int cHUDMenuPage::isListInactive() {
    return 0;
}
#endif

// the four scale factors reset to 1
f32 gBarColourScaleR = 1.0f;     // the health bars' colour scale (set by cHUDUnitMarkerGroup and cHUDTutorial)
f32 gBarColourScaleG = 1.0f;
f32 gBarColourScaleB = 1.0f;
f32 gBarColourScaleA = 1.0f;
extern "C" void hudResetBarColourScale() {
    gBarColourScaleR = 1.0f;
    gBarColourScaleG = 1.0f;
    gBarColourScaleB = 1.0f;
    gBarColourScaleA = 1.0f;
}

// the health bar of a unit (HUD widgets 0x3C over 0x3D)
extern "C" void hudDrawUnitHealthBar(void* a, const sVec2* pos, cUnit* unit, f32 scale, cHUD* hud, int mode, int viewScaled) {
    cSprite* w3d = hud->getWidget(0x3d);
    cSprite* w3c = hud->getWidget(0x3c);
    hudDrawHealthAndAirBars(a, pos, unit, scale, w3c, w3d, mode, viewScaled);
}

// the background sprite, then the bar sprite cut at the percent into two halves by its UV corners, the halves
// drawn apart by the cut; the colours are scaled by the four factors, which are reset afterwards
extern "C" void hudDrawBar(const sVec2* pos, f32 percent, cSprite* bar, f32 scale, cSprite* back, const u8* barColour,
                           const u8* backColour, int viewScaled, int squeezed) {
    sU8Color barRgba;
    barRgba.r = (u8)(barColour[0] * gBarColourScaleR);
    barRgba.g = (u8)(barColour[1] * gBarColourScaleG);
    barRgba.b = (u8)(barColour[2] * gBarColourScaleB);
    barRgba.a = (u8)(barColour[3] * gBarColourScaleA);
    sU8Color backRgba;
    backRgba.r = (u8)(backColour[0] * gBarColourScaleR);
    backRgba.g = (u8)(backColour[1] * gBarColourScaleG);
    backRgba.b = (u8)(backColour[2] * gBarColourScaleB);
    backRgba.a = (u8)(backColour[3] * gBarColourScaleA);
    if (back) {
        back->setColour(backRgba);
        back->setScale(scale);
        back->setPos(*pos);
        back->draw(1, viewScaled, 0);
    }
    if (!(percent <= 0.0f)) {
        f32 zero = 0.0f;
        sVec2 topLeft = fieldsOf(bar->mTopLeftUV);
        percent = percent / 100.0f;
        f32 t = percent;
        f32 d = 1.0f - t;
        if (d < 0.0f) {
            t = 1.0f;
        }
        if (t < zero) {
            t = zero;
        }
        sVec2 bottomRight = fieldsOf(bar->mBottomRightUV);
        f32 width = bottomRight.x - topLeft.x;
        f32 cut = 0.5 * (t * (width - 9.0f) + 9.0f);
        sVec2 leftEnd;
        leftEnd.x = topLeft.x + cut;
        leftEnd.y = bottomRight.y;
        sVec2 rightStart;
        rightStart.x = bottomRight.x - cut;
        rightStart.y = topLeft.y;
        sVec2 at = *pos;
        f32 offset = 0.5f * (scale * (cut - width));
        if (!squeezed && gWideScreen) {
            offset = 0.75f * offset;
        }
        at.x = at.x + offset;
        bar->setColour(barRgba);
        bar->setScale(scale);
        bar->setUVCorners(&topLeft, &leftEnd);
        bar->setPos(at);
        bar->draw(squeezed, viewScaled, 0);
        f32 step = cut * scale;
        if (!squeezed && gWideScreen) {
            step = 0.75f * step;
        }
        at.x = at.x + step;
        bar->setUVCorners(&rightStart, &bottomRight);
        bar->setPos(at);
        bar->draw(squeezed, viewScaled, 0);
        bar->setUVCorners(&topLeft, &bottomRight);
        hudResetBarColourScale();
    }
}

// the health bar in the unit's army colours (the bar's alpha from a submarine's slot 415 while slot 189), and a
// submarine's air bar (kColourByteCyan) below it while it dives (its base's flag 1)
static f32 sAirBarOffsetX = -4.0f;
static f32 sAirBarOffsetY = 4.0f;
extern "C" void hudDrawHealthAndAirBars(void*, const sVec2* pos, cUnit* unit, f32 scale, cSprite* bar, cSprite* back, int mode,
                            int viewScaled) {
    if (!bar || !back) {
        return;
    }
    sU8Color backColour;
    sU8Color barColour;
    sU8Color airColour;
    sGUIColour computed;
    sGUIColour army;
    f32 health = unit->getHealthPercent();
    computed.packed = unitComputeArmyColour(unit);
    army.packed = unitGetArmyColour(unit);
    backColour = army.rgba;
    sVec2 at = *pos;
    hudOffsetByHalfWidth(&at.x, back, mode, scale);
    barColour = computed.rgba;
    if (unit->isKindOf(&cWaterVehicle::sClass) && unit->isOutOfAir()) {
        barColour.a = (u8)static_cast<cWaterVehicle*>(unit)->getAirAlarmPulse();
    }
    hudDrawBar(&at, health, bar, scale, back, (u8*)&barColour, (u8*)&backColour, viewScaled, 1);
    if (unit->isKindOf(&cWaterVehicle::sClass) && (static_cast<cWaterVehicle*>(unit)->mBase->mWaterVehicleFlags & 1)) {
        at = *pos;
        at.x += sAirBarOffsetX;
        at.y += sAirBarOffsetY;
        hudOffsetByHalfWidth(&at.x, back, mode, scale);
        airColour.r = kColourByteCyan[0];
        airColour.g = kColourByteCyan[1];
        airColour.b = kColourByteCyan[2];
        airColour.a = kColourByteCyan[3];
        airColour.a = (u8)static_cast<cWaterVehicle*>(unit)->getAirAlarmPulse();
        hudDrawBar(&at, 100.0f * unit->getAir(), bar, scale, 0, (u8*)&airColour, (u8*)&backColour, viewScaled, 1);
    }
}

// moves *out by half of scale times the sprite's width (mode 1: up, mode 2: down)
extern "C" void hudOffsetByHalfWidth(f32* out, cSprite* sprite, int mode, f32 scale) {
    sVec2 size = sprite->mSize;
    f32 half = 0.5f * (scale * size.x);
    if (mode == 1) {
        *out += half;
    } else if (mode == 2) {
        *out -= half;
    }
}

// percent the third argument: the marker converts it between the bar and the colour
extern "C" void hudDrawBarInColour(const sVec2* pos, cSprite* bar, f32 percent, const u8* colour, int viewScaled, int squeezed,
                            f32 scale) {
    if (bar) {
        hudDrawBar(pos, percent, bar, scale, 0, colour, colour, viewScaled, squeezed);
    }
}

// the frame width of cHUDPopupBox (616; the second float is not read)
static const sVec2 sListFrameSize = {616.0f, 0.0f};

cHUDPopupBox::cHUDPopupBox(cHUD* hud, int value) {
    cHUDFramedText* item = new (gHUDPool) cHUDFramedText(false, kColourByteBlack);
    mpItem = item;
    mList.setItems((void**)&mpItem, 1, true, false);
    mList.mSelected = 0;
    mpItem->mTextId = 0x4F;
    sVec2 spot;
    sVec2 offset;
    offset.x = 0.0f;
    offset.y = 100.0f;
    sVec2 offsetCopy = offset;
    spot.x = 320.0f;
    spot.y = 240.0f;
    mList.mPos.x = spot.x;
    mList.mPos.y = spot.y;
    mList.mRowOffsetY = -20.0f;
    mList.mCellSpacing = offsetCopy;
    mList.mColumns = 1;
    hudListComponentSetAlpha(this, 1.0f);
    mpCallback = 0;
    mTextId = 0xB;
    mPageId = 0;
    mbActive = 0;
    mpHud = hud;
    mList.setOwner(value, hud);
}

void cHUDPopupBox::update() {
    if (mbActive) {
        mList.update();
        cPlayerControllerView* player = gPlayerControllers->mpPlayer[0];
        bool pressed;
        if (player->mbMenuSelectDisabled) {
            pressed = false;
        } else {
            pressed = (player->mMenuSelectState >> 1) & 1;
        }
        if (pressed && mList.getSelectedIndex() == 0) {
            if (mpCallback) {
                mpCallback();
                mpCallback = 0;
            }
            hudListComponentClose(this);
        }
    }
}

// a dark frame of the nine frame sprites around the list, its text (mTextId) centred over it
void cHUDPopupBox::render() {
    if (mbActive) {
        sU8Color background;
        background.r = 30;
        background.g = 30;
        background.b = 30;
        background.a = 80;
        sVec2 temp;
        sVec2 pos = mList.mPos;
        sVec2 size;
        size.x = sListFrameSize.x;
        size.y = 400.0f;
        gSceneRenderer.pauseRendering();

        cSprite* fill = mList.mpHud->getWidget(0xAD);
        fill->mOrder = gDrawLayerCount - 5;
        fill->setPos(pos);
        sVec2 fillX = copyOf(fill->mSize);
        sVec2 fillY = copyOf(fill->mSize);
        temp.x = (6.0f + size.x) / fillX.x;
        temp.y = (6.0f + size.y) / fillY.y;
        fill->setScale(temp);
        fill->setColour(background);
        fill->draw(1, 1, 0);

        cSprite* top = mList.mpHud->getWidget(0xA9);
        top->mOrder = gDrawLayerCount - 5;
        temp.x = pos.x;
        sVec2 topSize = top->mSize;
        temp.y = pos.y - size.y / 2.0f - 0.5f * topSize.y;
        top->setPos(temp);
        top->drawFrame();
        sVec2 topScaleSize = top->mSize;
        temp.x = size.x / topScaleSize.x;
        temp.y = 1.0f;
        top->setScale(temp);
        top->draw(1, 1, 0);

        cSprite* bottom = mList.mpHud->getWidget(0xAA);
        bottom->mOrder = gDrawLayerCount - 5;
        temp.x = pos.x;
        sVec2 bottomSize = bottom->mSize;
        temp.y = 0.5f * bottomSize.y + (size.y / 2.0f + pos.y);
        bottom->setPos(temp);
        bottom->drawFrame();
        sVec2 bottomScaleSize = bottom->mSize;
        temp.x = size.x / bottomScaleSize.x;
        temp.y = 1.0f;
        bottom->setScale(temp);
        bottom->draw(1, 1, 0);

        cSprite* left = mList.mpHud->getWidget(0xAB);
        left->mOrder = gDrawLayerCount - 5;
        sVec2 leftSize = left->mSize;
        temp.x = pos.x - size.x / 2.0f - 0.5f * leftSize.x;
        temp.y = pos.y;
        left->setPos(temp);
        left->drawFrame();
        temp.x = 1.0f;
        sVec2 leftScaleSize = left->mSize;
        temp.y = size.y / leftScaleSize.y;
        left->setScale(temp);
        left->draw(1, 1, 0);

        cSprite* right = mList.mpHud->getWidget(0xAC);
        right->mOrder = gDrawLayerCount - 5;
        sVec2 rightSize = right->mSize;
        temp.x = 0.5f * rightSize.x + (size.x / 2.0f + pos.x);
        temp.y = pos.y;
        right->setPos(temp);
        right->drawFrame();
        temp.x = 1.0f;
        sVec2 rightScaleSize = right->mSize;
        temp.y = size.y / rightScaleSize.y;
        right->setScale(temp);
        right->draw(1, 1, 0);

        cSprite* topLeft = mList.mpHud->getWidget(0xA5);
        topLeft->mOrder = gDrawLayerCount - 5;
        temp.x = pos.x - size.x / 2.0f - 0.5f * copyOf(topLeft->mSize).x;
        temp.y = pos.y - size.y / 2.0f - 0.5f * copyOf(topLeft->mSize).y;
        topLeft->setPos(temp);
        topLeft->drawFrame();
        temp.x = 1.0f;
        temp.y = 1.0f;
        topLeft->setScale(temp);
        topLeft->draw(1, 1, 0);

        cSprite* bottomLeft = mList.mpHud->getWidget(0xA7);
        bottomLeft->mOrder = gDrawLayerCount - 5;
        temp.x = pos.x - size.x / 2.0f - 0.5f * copyOf(bottomLeft->mSize).x;
        temp.y = 0.5f * copyOf(bottomLeft->mSize).y + (size.y / 2.0f + pos.y);
        bottomLeft->setPos(temp);
        bottomLeft->drawFrame();
        temp.x = 1.0f;
        temp.y = 1.0f;
        bottomLeft->setScale(temp);
        bottomLeft->draw(1, 1, 0);

        cSprite* topRight = mList.mpHud->getWidget(0xA6);
        topRight->mOrder = gDrawLayerCount - 5;
        temp.x = 0.5f * copyOf(topRight->mSize).x + (size.x / 2.0f + pos.x);
        temp.y = pos.y - size.y / 2.0f - 0.5f * copyOf(topRight->mSize).y;
        topRight->setPos(temp);
        topRight->drawFrame();
        temp.x = 1.0f;
        temp.y = 1.0f;
        topRight->setScale(temp);
        topRight->draw(1, 1, 0);

        cSprite* bottomRight = mList.mpHud->getWidget(0xA8);
        bottomRight->mOrder = gDrawLayerCount - 5;
        temp.x = 0.5f * copyOf(bottomRight->mSize).x + (size.x / 2.0f + pos.x);
        temp.y = 0.5f * copyOf(bottomRight->mSize).y + (size.y / 2.0f + pos.y);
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
        pos.y = pos.y - 80.0f;
        pos.x = pos.x - (f32)(textMeasureWidth(gFontTable.mpFonts[3], text) >> 1);
        pos.y = pos.y - (f32)(fontGetScaledHeight(gFontTable.mpFonts[3]) >> 1);
        textDrawAligned(gFontTable.mpFonts[3], text, &pos, &colour, &shadow, 0, gDrawLayerCount);
        gSceneRenderer.resumeRendering();
    }
}

extern "C" void hudListComponentSetAlpha(cHUDPopupBox* self, f32 value) {
    self->mList.setAlpha(value);
    self->mpItem->mAlpha = value;
}

extern "C" void hudListComponentClose(cHUDPopupBox* self) {
    self->mbActive = 0;
    controlsClearOutputs(gPlayerViews[0]);
    gPlayerViews[0]->mpBindings->refillAgain(0);
    driverSetNextMode(gGame.mpGameLoop, 0);
}

cHUDPopupBox::~cHUDPopupBox() {}
