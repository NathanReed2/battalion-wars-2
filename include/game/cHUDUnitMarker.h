// A HUD marker for one unit: the widgets (cHUDUnitMarkerGroup) keep up to 50 of them in a
// pool list (cHUDUnitMarkerPoolList). Constructor.
#ifndef GAME_CHUDUNITMARKER_H
#define GAME_CHUDUNITMARKER_H

#include "game/gtypes.h"
#include "game/net/cHUDComponent.h"

class cUnit;
class cPoolVisitor;
struct sWidgetLayout;

class cHUDUnitMarker : public cHUDComponent {
public:
    cHUDUnitMarker(cUnit* unit, sWidgetLayout* layout, cHUD* hud);
    virtual ~cHUDUnitMarker();
    virtual void acceptVisitor(cPoolVisitor* visitor);  // hands the unit (not itself) to the visitor
    virtual void render();
    virtual void update();                         // reads only this and calls its own virtuals

  cUnit* mpUnit;
  u8 mPromptSelected;                       // the unit's mPromptSelected, copied by the widget
  u8 pad_35[3];
  sWidgetLayout* mpLayout;
  sVec2 mLayoutPairs[8];                 // the layout's eight pairs
  u8 mbShowHealthBar;
  u8 mbDrawUnitIcon;
  u8 mbDrawName;
  u8 mbHighlighted;
};

#endif
