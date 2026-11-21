// A fading HUD component: the wrapped
// objective texts, then two items, a clickable one and a sprite and string one.
#ifndef GAME_CHUDOBJECTIVESPAGE_H
#define GAME_CHUDOBJECTIVESPAGE_H

#include "game/cHUDMenuPage.h"
#include "game/cHUDClickableText.h"
#include "game/cHUDPageTitle.h"

class cHUDModalList;
struct sVec2;

class cHUDObjectivesPage : public cHUDMenuPage {
public:
    cHUDObjectivesPage(int, cHUD*);
    virtual ~cHUDObjectivesPage();
    virtual void render();
    virtual void updatePage();                            // updates the two items while shown

  wchar_t mLines[8][0x60];             // textLayoutWrapLines wraps an objective's text into them; the constructor empties all
  cHUDClickableText mItem640;              // the destructor leaves them alone
  cHUDPageTitle mItem688;              // a cHUDSpriteText derivative

    cHUDClickableText* item640() { return &mItem640; }
    cHUDPageTitle* item688() { return &mItem688; }
};

extern "C" {
bool objectiveBarHasSecondaryObjectives(cHUDObjectivesPage*);
void hudDrawThreeSpriteBar(cHUDObjectivesPage* self, sVec2* pos);
void itemListComponentSetAlpha(cHUDModalList* self, f32 value);
void objectiveBarDrawHeadingsAndObjectives(cHUDObjectivesPage* self);
void objectiveBarDrawObjectives(cHUDObjectivesPage* self, sVec2* pos, int flag);
}

#endif
