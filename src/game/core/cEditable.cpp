// String-class helpers (cFxStringBuf), and the reflection statics of cEditable.
#include "game/cFxStringBuf.h"
#include "game/ReflectObject.h"

// cEditable: an abstract reflected class (no factory) registered under cReflect. Only its statics are declared.
class cEditable {
public:
    static cFxString sClassName;
    static cTypeList sBaseTypes;
    static cClassDescriptor sClass;
};

extern "C" int fxStringBufGetLength(const cFxStringBuf* string) {
    return string->length();
}

// static initialiser: the class's name, type list, descriptor and "Default" group, then two string buffers
#pragma inlineforsize on
REFLECT_STATICS(cEditable, cReflect, 0, cTypeLink(0))

cFxStringBuf gEditableResetsName("Resets");
cFxStringBuf gEditableObjectName("Object");
