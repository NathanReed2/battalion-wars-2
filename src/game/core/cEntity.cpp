// Reflection functions of cEntity, cBase and their static initialiser.
#include "game/cEntity.h"
#include "game/cBase.h"
#include "game/cMemTag.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"

REFLECT_SUPER(cEntity)

REFLECT_SAVE(cEntity)

REFLECT_ISKINDOF(cEntity, cReflect)

REFLECT_RESOLVE(cEntity, cReflect)
REFLECT_GET_CLASS(cEntity)
REFLECT_PROPERTIES(cEntity, cReflect)

REFLECT_SUPER(cBase)

REFLECT_SAVE(cBase)

REFLECT_ISKINDOF(cBase, cEntity)

REFLECT_RESOLVE(cBase, cEntity)
REFLECT_GET_CLASS(cBase)
REFLECT_PROPERTIES(cBase, cEntity)

// static initialiser: the two classes' names, type lists, descriptors and "Default" groups, then gReflectedTag
// is set to 0
REFLECT_STATICS(cEntity, cReflect, 0, cTypeLink(0))
REFLECT_STATICS(cBase, cEntity, 0, cTypeLink(0))

cMemTag gReflectedTag(0);
