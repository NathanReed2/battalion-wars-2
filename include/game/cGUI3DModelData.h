// Reflected class. The model a 3D object widget shows: a node
// hierarchy and the animated model made from it, with the animation index, blend and speed taken from GUI numbers.
#ifndef GAME_CGUI3DMODELDATA_H
#define GAME_CGUI3DMODELDATA_H

#include "game/cGUI3DEntityData.h"
#include "game/cObjectCreateArgs.h"

class cNodeHierarchy;
class cAnimatedModel;
class cGUIMetaNumber;
class cTypeList;

class cGUI3DModelData : public cGUI3DEntityData {
public:
    REFLECT_DECLARE(cGUI3DModelData)
    REFLECT_DECLARE_SUPER(cGUI3DModelData)
    static cTypeList sBaseTypes;
    // Inlined in both factories.
    cGUI3DModelData()
        : mpHierarchy(0), mbTextureAlphaSlow(0), mpModel(0), mpAnimIndex(0), mpAnimBlend(0), mpAnimSpeed(0),
          mAnimIndex(-1), mLastAnimIndex(-1), mAnimBlend(0.0f), mAnimSpeed(1.0f) {}
    virtual ~cGUI3DModelData() {}
    virtual void onLevelLoaded();                          // makes the animated model from mpHierarchy

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cNodeHierarchy* mpHierarchy;         // property mpHierarchy
  int mbTextureAlphaSlow;              // property mbTextureAlphaSlow (eBoolean); sets bit 7 of every sprite's flags
  cAnimatedModel* mpModel;
  cGUIMetaNumber* mpAnimIndex;         // property mpAnimIndex
  cGUIMetaNumber* mpAnimBlend;         // property mpAnimBlend
  cGUIMetaNumber* mpAnimSpeed;         // property mpAnimSpeed
  u32 mAnimIndex;                      // from mpAnimIndex
  u32 mLastAnimIndex;                  // the one the model plays; -1: none yet
  f32 mAnimBlend;
  f32 mAnimSpeed;
};

#endif
