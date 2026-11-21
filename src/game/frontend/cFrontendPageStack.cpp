// The front end's page stack: the GUI pages registered by name, the script's current page and the menu input.
#include "game/cFrontendPageStack.h"
#include "game/cIdleOrder.h"
#include "game/pathTileGrid.h"
#include "game/net/cGame.h"
#include "game/net/cGameLoop.h"
#include "game/msgQueue.h"
#include "game/frontend_pages_calls.h"
#include "game/cViewer.h"
#include "game/cGUIPage.h"
#include "game/cInitialisationScriptEntity.h"
#include "game/cReflectionManager.h"
#include "game/script_lua_api.h"
#include "game/cScriptManager.h"
#include "game/sScriptManagerHolder.h"
#include "game/net/cPlayerInput.h"
#include "game/net/cVideoPlayer.h"
#include "game/cSceneRenderer.h"
#include "game/cShoreGrids.h"

extern "C" int sprintf(char* buffer, const char* format, ...);

static const char* kCurrentPageKey = "FrontendCurrentPage";
static const char* kNextPageKey = "NextPage";

// the menu actions and the player-view button that raises each; mHeld is the button's state last frame
struct sInputBinding {
    s32 mAction;
    u32 mButton;
    bool mHeld;
};

static sInputBinding sInputBindings[12] = {
    {0, 0x00, false}, {1, 0x51, false}, {2, 0x52, false}, {3, 0x53, false}, {4, 0x55, false}, {5, 0x54, false},
    {6, 0x5D, false}, {7, 0x5A, false}, {8, 0x4B, false}, {9, 0x4C, false}, {10, 0x49, false}, {11, 0x4A, false},
};

static bool sChordHeld;                 // both chord buttons were down last frame

cFrontendPageStack gFrontendPageStack;

cFrontendPageStack::cFrontendPageStack() {
    mpBlip = 0;
    mpL = 0;
    mpPages = 0;
    mpCurrent = 0;
    mPageCount = 0;
    mAction = 0;
    for (int i = 0; i < kActions; i++) {
        mpButtons[i] = 0;
    }
}

void cFrontendPageStack::open(lua_State* L) {
    selectPage(L);
    if (mpCurrent && mpCurrent->mpPage) {
        mpCurrent->mpPage->onOpen(mpL);
    }
    if (mpBlip) {
        controllerBlipStopRumble(mpBlip);
    }
}

void cFrontendPageStack::startWidget(lua_State* L, cObjectId id, bool exclusive) {
    if (mpCurrent && mpCurrent->mpPage) {
        cReflect* object = static_cast<cReflect*>(cReflectionManager::get().findObject(id));
        if (object && object->isKindOf(&cGUIWidget::sClass)) {
            if (!L) {
                L = mpL;
            }
            if (exclusive) {
                guiPageHoldWidgetInHeldSlot(mpCurrent->mpPage, L, (cGUIWidget*)object);
            } else {
                guiPageHoldWidgetInFreeSlot(mpCurrent->mpPage, L, (cGUIWidget*)object);
            }
        }
    }
}

void cFrontendPageStack::stopWidget(lua_State* L, cObjectId id) {
    if (mpCurrent && mpCurrent->mpPage) {
        cReflect* object = static_cast<cReflect*>(cReflectionManager::get().findObject(id));
        if (object) {
            guiPageReleaseWidget(mpCurrent->mpPage, L, (cGUIWidget*)object);
        }
    }
}

void cFrontendPageStack::update(bool paused, f32 time) {
    lua_State* L = mpL;
    gVideoPlayer.update(paused);
    if (!paused) {
        pollInput();
        if (L) {
            lua_pushstring(L, kCurrentPageKey);
            lua_gettable(L, LUA_REGISTRYINDEX);
            if (lua_type(L, 1) == LUA_TTABLE) {
                if (mpCurrent && mpCurrent->mpPage) {
                    mpCurrent->mpPage->onUpdate(L);
                }
            }
            lua_pop(L, 1);
        }
        if (mpBlip) {
            controllerBlipUpdate(mpBlip, time);
        }
        mAction = 0;
    }
}

void cFrontendPageStack::renderScene() {
    lua_State* L = mpL;
    if (!gGame.mbMenuLevel && L) {
        gxResetToDefaultDrawState();
        lua_pushstring(L, kCurrentPageKey);
        lua_gettable(L, LUA_REGISTRYINDEX);
        if (lua_type(L, 1) == LUA_TTABLE) {
            if (mpCurrent && mpCurrent->mpPage) {
                mpCurrent->mpPage->renderOffscreen(L);
            }
        }
        lua_pop(L, 1);
    }
}

// draws the current page with the two draw-state flags cleared; without a script the screen goes black
void cFrontendPageStack::draw() {
    if (gGame.mbMenuLevel) {
        return;
    }
    gxResetToDefaultDrawState();
    bool flag6 = gDrawFlags.mFlag6;
    bool flag7 = gDrawFlags.mFlag7;
    drawStateSetDepthTest(0);
    drawStateSetDepthUpdate(0);
    viewMakeCurrent(gFullScreenView);
    lua_State* L = mpL;
    if (L) {
        lua_pushstring(L, kCurrentPageKey);
        lua_gettable(L, LUA_REGISTRYINDEX);
        gVideoPlayer.draw();
        if (gAlphaTestMode != 1 || gAlphaCompareReference != 0) {
            gxSetAlphaCompareMode(1, 0);
        }
        drawStateSetBlendMode(1);
        if (lua_type(L, 1) == LUA_TTABLE) {
            if (mpCurrent && mpCurrent->mpPage) {
                mpCurrent->mpPage->onRender(L);
            }
        }
        lua_pop(L, 1);
    } else {
        s16 topLeft[2];
        s16 bottomRight[2];
        screenGetCorners(topLeft, bottomRight);
        draw2dFillRect(topLeft, bottomRight, (u16)gDrawLayerCount, kColourByteBlack);
    }
    viewClearCurrent(gFullScreenView);
    drawStateSetDepthTest(flag6);
    drawStateSetDepthUpdate(flag7);
}

void cFrontendPageStack::close(lua_State*) {
    if (mpCurrent && mpCurrent->mpPage) {
        mpCurrent->mpPage->onClose(mpL);
    }
    setCurrentTable(0);
    if (mpBlip) {
        controllerBlipStopRumble(mpBlip);
    }
}

// FrontendCurrentPage in the registry becomes the table at 1 of L (nil when L is 0), and L the state that holds it
void cFrontendPageStack::setCurrentTable(lua_State* L) {
    if (L) {
        lua_pushstring(L, kCurrentPageKey);
        lua_pushvalue(L, 1);
        lua_settable(L, LUA_REGISTRYINDEX);
    } else if (mpL) {
        lua_pushstring(mpL, kCurrentPageKey);
        lua_pushnil(mpL);
        lua_settable(mpL, LUA_REGISTRYINDEX);
    }
    mpL = L;
}

// a page is registered under the name of its script (page -> script entity -> script -> name)
void cFrontendPageStack::addPage(cGUIPage* page) {
    if (page && mPageCount < kMaxPages) {
        cFxString8 name(page->mpScript->mpScript->mName);
        mpPages[mPageCount].mpName->assign(name);
        mpPages[mPageCount].mpPage = page;
        mPageCount++;
    }
}

// mpCurrent becomes the page named by the global NextPage; without a state, its "Get<NextPage>Page" function is called first
void cFrontendPageStack::selectPage(lua_State* L) {
    cFxString8 name("");
    mpCurrent = 0;
    if (!L) {
        lua_State* script = gScriptManager.mManager.mL;
        lua_pushstring(script, kNextPageKey);
        lua_gettable(script, LUA_GLOBALSINDEX);
        name.assign(lua_tostring(script, -1));
        lua_pop(script, 1);
        char getter[256];
        cFxStringRep* rep = name.mpRep;
        sprintf(getter, "Get%sPage", rep ? (const char*)rep->chars() : fxEmptyString8());
        lua_pushstring(script, getter);
        lua_gettable(script, LUA_GLOBALSINDEX);
        lua_call(script, 0, 1);
        lua_topointer(script, -1);
        setCurrentTable(script);
        lua_pop(script, 1);
    } else {
        setCurrentTable(L);
        lua_pushstring(L, kNextPageKey);
        lua_gettable(L, LUA_GLOBALSINDEX);
        name.assign(lua_tostring(L, -1));
        lua_pop(L, 1);
    }
    for (int i = 0; i < mPageCount; i++) {
        sFrontendPageEntry* entry = &mpPages[i];
        if (entry->mpName->equals(name)) {
            mpCurrent = entry;
            break;
        }
    }
}

void cFrontendPageStack::init() {
    mpPages = (sFrontendPageEntry*)heapAlloc(kMaxPages * sizeof(sFrontendPageEntry), 1, 10);
    for (int i = 0; i < kMaxPages; i++) {
        mpPages[i].mpName = new (1, 10) cFxString8("");
        mpPages[i].mpPage = 0;
    }
    bindButtons();
}

void cFrontendPageStack::shutdown() {
    mpL = 0;
    mPageCount = 0;
    mpPages = 0;
    mpCurrent = 0;
    mAction = 0;
}

static inline int actionOf(const sInputBinding& binding) {
    int action = binding.mAction;
    return action;
}

static inline u32 buttonOf(const sInputBinding& binding) {
    u32 button = binding.mButton;
    return button;
}

#pragma opt_dead_assignments off
void cFrontendPageStack::bindButtons() {
    if (mpBlip) {
        controllerBlipReset(mpBlip);
    }
    cPlayerInput* view = gPlayerViews[0];
    for (int i = 1; i < kActions; i++) {
        int action = actionOf(sInputBindings[i]);
        u32 button = buttonOf(sInputBindings[i]);
        mpButtons[action] = (sViewButton*)view->mControls + (u8)button;
    }
}
#pragma opt_dead_assignments reset

// the buttons of actions 1 and 2 down together raise action 0x13 once
bool cFrontendPageStack::pollChord() {
    if (mpButtons[1]->mDown & mpButtons[2]->mDown) {
        if (!sChordHeld) {
            mAction = 0x13;
            sChordHeld = true;
            return true;
        }
    } else {
        sChordHeld = false;
    }
    return false;
}

// a press raises the action, a held button the action | 0x10000000, a release the action | 0x20000000
bool cFrontendPageStack::pollButton(int action) {
    sViewButton* button = mpButtons[action];
    sInputBinding* binding = &sInputBindings[action];
    if (button) {
        if (button->mValue > 0.0f && !binding->mHeld) {
            mAction = action;
            binding->mHeld = true;
            return true;
        }
        if (button->mDown && binding->mHeld) {
            mAction = action + 0x10000000;
            return true;
        }
        if (binding->mHeld) {
            mAction = action + 0x20000000;
            binding->mHeld = false;
            return true;
        }
    }
    return false;
}

void cFrontendPageStack::pollInput() {
    mAction = 0;
    controlsRefresh(gPlayerViews[0]);
    if (!pollChord()) {
        for (int action = 1; action < kActions; action++) {
            if (pollButton(action)) {
                break;
            }
        }
    }
}
