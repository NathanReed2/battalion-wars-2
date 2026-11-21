// cResource: the base of the resource classes. It is a reflected object and, through its second base (the property
// definition), the definition of a member that refers to a resource by name.
#include "game/cResource.h"
#include "game/cReflectionManager.h"
#include "game/cWriter.h"
#include "game/fxString.h"

cResource::cResource(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*), int offset, int count,
                     int elemSize)
    : cPropertyDef(typeName, name, offset, count, elemSize) {
    mName = cFxString(name);
    mTypeName = cFxString(typeName);
    mOffset = offset;
    mCount = count;
    cPropertyDef& base = *this;
    registerFn(&base);
}

cResource::~cResource() {}

cFxStringBuf cResource::getString(void* object, int index) {
    return cFxStringBuf("");
}

// the id in the text names the resource; the derived class takes it over
void cResource::setString(void* object, const cFxString& value, int index) {
    u32 id = fxString16ParseSigned(asBuffer(value), 0, -1);
    if (id != 0) {
        cObjectHeader* target = cReflectionManager::get().findObject(id);
        if (target) {
            setHandle(object, static_cast<cResource*>(static_cast<cReflect*>(target)), index);
        }
    }
}

void cResource::write(cWriter* writer) {
    writeHeader(writer, gXmlTagResource);
}
