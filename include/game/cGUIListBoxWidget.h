// Reflected class. A scrolling list of up to 11 lines over
// mItemCount items: the data script (mDataScript) fills each line's columns through the Lua call SetListBoxData, the
// slider scrolls it, and the widget draws the marker and column text boxes of each line in its normal / passive /
// active / selected look. Members from the property table, the constructor and the
// line functions.
#ifndef GAME_CGUILISTBOXWIDGET_H
#define GAME_CGUILISTBOXWIDGET_H

#include "game/cGUIAdvancedWidget.h"
#include "game/cGUIListBoxLine.h"
#include "game/cObjectCreateArgs.h"

class cTypeList;
class cGUISliderWidget;
class cGUITextBoxWidget;
class cGUIScriptFunction;
class cGUIMetaVector;
class cSoundBase;
struct lua_State;
struct sVectorXZ;

class cGUIListBoxWidget : public cGUIAdvancedWidget {
public:
    REFLECT_DECLARE(cGUIListBoxWidget)
    cGUIListBoxWidget();
    virtual ~cGUIListBoxWidget();
    virtual void onPropertyChanged(const cFxString&, int);
    virtual void onUpdate(void*);
    virtual void onRender(void*);
    virtual int handlePointer(void*);
    virtual void onChildEvent(void*, cGUIWidget*, int);

    static cReflect* create(const cObjectCreateArgs*);
    static cTypeList sBaseTypes;

    // The Lua call SetListBoxData: a column's text, and a line's look.
    void setItemText(int, int, const cFxStringBuf*);
    void setItemPassive(int, int);
    void markAllDirty();
    void refreshItems();
    void setSliderPage();
    void runDataScript(lua_State*);
    int pickLine(lua_State*);                               // the area the list takes, and the line under the cursor
    void drawLine(lua_State*, sGUIState*, const sVectorXZ*, int);   // (L, state, step, line): one line's marker and columns

    cGUIWidget* marker(int look) const { return (&mNormalMarker)[look]; }   // the four markers are consecutive

    // Every member from mSlider to mpDeactivatedSound is a property (the name in the comment) except mLines; the
    // only child is the slider (the base's child array points at mSlider).
  cGUISliderWidget* mSlider;                   // property mSlider
  cGUITextBoxWidget* mColumns[4][4];           // [look][column]: the properties mNormalColumns, mPassiveColumns, mActiveColumns,
                                                            // mSelectedColumns (the rows): a line's four column text boxes
                                                            cGUIWidget* mNormalMarker;                   // properties m*Marker: a line's marker by its look (0 normal, 1 passive, 2 active, 3 selected)
                                                            cGUIWidget* mPassiveMarker;
                                                            cGUIWidget* mActiveMarker;
                                                            cGUIWidget* mSelectedMarker;
                                                            cGUIScriptFunction* mDataScript;             // property mDataScript: called with (this id, item index) for every dirty line
                                                            cGUIMetaVector* mOffset;                     // property mOffset: the step from a line to the next
                                                            cGUIMetaVector* mLineSize;                   // property mLineSize
                                                            cGUIListBoxLine mLines[11];                  // not a property
    int mLineCount;                             // property mLineCount (0..10 accepted, else 11; starts 5): the number of lines shown
  int mItemCount;                             // property mItemCount
  int mTopItem;                               // property mTopItem: the first line's item
  int mActivatedItem;                         // property mActivatedItem (-1: none)
  int mSelectedItem;                          // property mSelectedItem (-1: none)
  cSoundBase* mpSelectedSound;                // property mpSelectedSound
  cSoundBase* mpActivatedSound;               // property mpActivatedSound
  cSoundBase* mpDeactivatedSound;             // property mpDeactivatedSound
};

#endif
