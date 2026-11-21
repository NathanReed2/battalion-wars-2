// Reflected class.
#ifndef GAME_CGUI3DENTITYDATA_H
#define GAME_CGUI3DENTITYDATA_H

#include "game/cEntity.h"
#include "game/cMatrix4x4.h"

class cTypeList;
class cGUIMetaMatrix;
class cGUIMetaNumber;

class cGUI3DEntityData : public cEntity {
public:
    REFLECT_DECLARE(cGUI3DEntityData)
    REFLECT_DECLARE_SUPER(cGUI3DEntityData)
    static cTypeList sBaseTypes;
    // Inlined in the factories of the derived classes.
    cGUI3DEntityData()
        : mpMatrix(0), mpPositionX(0), mpPositionY(0), mpPositionZ(0), mpRotateX(0), mpRotateY(0), mpRotateZ(0),
          mTransform(gIdentityMatrix) {
    }
    virtual ~cGUI3DEntityData() {}
    static int getPool();
    static void endCreate();

    // The properties.
  cGUIMetaMatrix* mpMatrix;            // the base transform, when set
  cGUIMetaNumber* mpPositionX;         // added to the translation row
  cGUIMetaNumber* mpPositionY;
  cGUIMetaNumber* mpPositionZ;         // z is 10 without it
  cGUIMetaNumber* mpRotateX;           // degrees
  cGUIMetaNumber* mpRotateY;
  cGUIMetaNumber* mpRotateZ;
  cMatrix4x4 mTransform;               // starts as gIdentityMatrix; cGUITequilaData follows it with its effect handle (tequilaDataAttachTransform)
};

#endif
