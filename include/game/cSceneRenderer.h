// The scene renderer: owns the local players' views (at most two, side by side or one
// above the other) and a full-screen view for the overlays, draws one frame, loads the level into the world and
// keeps the debug view of the string timings. The object has no data the code reads; the members take it as `this`.
#ifndef GAME_CSCENERENDERER_H
#define GAME_CSCENERENDERER_H

#include "game/gtypes.h"
#include "game/sVector4.h"

class cRenderParams;
class cLevelSettingsView;
class cViewer;
struct sTexture;
class cFxString8;
class cLoadingScreen;

class cSceneRenderer {
public:
    cRenderParams* getRenderParams();                       // the render parameters of the level
    void setScreenEffect(u8 strength, bool mode);
    void setViews(u32 count, int split);                    // count views (at most 2); split 0 none, 1 side by side, 2 stacked
    void drawWorld();
    void drawHud(int arg);
    void drawSplash(sTexture* image, int layer);
    void renderView(cViewer* view);
    void drawViewBorders(cViewer* view, int enable);
    void updateHudViews();
    void renderFrame();
    void drawStringDebugFrame();
    void drawStringDebug(u8 arg);
    void setLocalPlayers(int multi);
    void setupLevel(cLevelSettingsView* level);
    void createRenderTargets();
    void destroyRenderTargets();
    void loadLevel(cLevelSettingsView* level, const cFxString8& name, cLoadingScreen* screen, int steps);
    void setRenderEnabled(bool enabled);
    void pauseRendering();
    void resumeRendering();
    void initGraphics();
    void shutdownGraphics();
    void registerTextures();
    void shutdownTextures();

  u32 mRenderState;
};

// Not members: they take no `this`.
void destroyViews();
void clearScreen();
void clearScreens();
void loadStrings(const char* name, int slot);
void freeStrings();
void destroyWorld();
bool isSphereVisible(const sVector4* sphere, int checkSize, f32 radius);
bool isSphereBigEnough(const sVector4* sphere, u32 viewIndex, f32 radius);
bool isSphereInFrustum(int always, const sVector4* sphere, int checkSize, f32 radius);

extern u32 gNumLocalViews;                                    // number of local views (at most 2)
extern cViewer* gLocalViews[];                        // the views of the local players (2)
extern cViewer* gFullScreenView;                          // the full-screen view
extern cViewer* gCurrentView;                          // the current view
extern cSceneRenderer gSceneRenderer;

extern s32 gCurrentViewIndex;  // the view being drawn (0: none)

extern s32 gViewSplitMode;  // split mode of the views (1: halves the x of a projected point)

#endif
