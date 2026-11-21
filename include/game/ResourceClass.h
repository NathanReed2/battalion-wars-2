// The functions the six resource classes repeat.
#ifndef GAME_RESOURCECLASS_H
#define GAME_RESOURCECLASS_H

#include "game/ReflectClass.h"
#include "game/cMemTag.h"
#include "game/cReflectionManager.h"
#include "game/cTypeLink.h"
#include "game/cPropertyGroup.h"
#include "game/cFxString8PropertyDef.h"

// registerProperty, save, create, isKindOf, resolve, getClass, getClassName of a resource class.
#define RESOURCE_CLASS_HEAD(Class)                                                              \
    void Class::registerProperty(cPropertyDef* property) {                                      \
        sClass.addProperty(property);                                                           \
    }                                                                                           \
                                                                                                \
    void Class::save(cWriter* writer) {                                                         \
        if (!skipsSave()) {                                                                         \
            writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);                                      \
            writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);   \
            writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);               \
            writeProperties(this, writer);                                                      \
            writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);                                    \
        }                                                                                       \
    }                                                                                           \
                                                                                                \
    cReflect* Class::create(const cObjectCreateArgs* args) {                                    \
        Class* object = new (gReflectedTag, getPool()) Class;                                   \
        cObjectId id = args->mId;                                                               \
        cReflectionManager::get().addObject(object, id);                                        \
        endCreate();                                                                            \
        return object;                                                                          \
    }                                                                                           \
                                                                                                \
    bool Class::isKindOf(const cClassDescriptor* descriptor) const {                            \
        if (&sClass == descriptor) {                                                            \
            return true;                                                                        \
        }                                                                                       \
        return cReflect::getStaticClass() == descriptor;                                        \
    }                                                                                           \
                                                                                                \
    REFLECT_RESOLVE(Class, cResource)                                                           \
                                                                                                \
    const cClassDescriptor* Class::getClass() const {                                           \
        return &sClass;                                                                         \
    }                                                                                           \
                                                                                                \
    const cFxString* Class::getClassName() const {                                              \
        return &sClassName;                                                                     \
    }

// getPool and endCreate of a resource class.
#define RESOURCE_CLASS_TAIL(Class)                                                              \
    int Class::getPool() {                                                                      \
        return 1;                                                                               \
    }                                                                                           \
                                                                                                \
    void Class::endCreate() {                                                                   \
    }

// The static data of a resource class, constructed by the unit's static initialiser: the name, the descriptor
// (registered under base cResource), the "Default" property group, and the one registered member mName.
#define RESOURCE_CLASS_DATA(Class)                                                              \
    cFxString Class::sClassName(#Class);                                                        \
    cTypeList Class::sBaseTypes((cTypeLink(0)));                                                \
    cClassDescriptor Class::sClass(cFxString(#Class), cFxString("cResource"), Class::create,    \
                                   &Class::sBaseTypes, 0);                                      \
    static cPropertyGroup s##Class##Group(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &Class::sClass);\
                                                                                                \
    REFLECT_REGISTRAR(Class##NameRegistrar, s##Class##NameRegistrar)                            \
                                                                                                \
    inline Class##NameRegistrar::Class##NameRegistrar() {                                       \
        static cFxString8PropertyDef sDef("cFxString8", "mName", Class::registerProperty, offsetof(Class, mName), 1, 4);\
    }

#endif
