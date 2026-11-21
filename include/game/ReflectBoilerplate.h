// The reflection functions besides REFLECT_CLASS's that a reflected class repeats, for classes that call their base's
// isKindOf and register one factory (create).
#ifndef GAME_REFLECTBOILERPLATE_H
#define GAME_REFLECTBOILERPLATE_H

#include "game/ReflectClass.h"
#include "game/cMemTag.h"
#include "game/cObjectCreateArgs.h"
#include "game/cReflectionManager.h"

#define REFLECT_REGISTER_PROPERTY(Class)                                                        \
    REFLECT_KEEP void Class::registerProperty(cPropertyDef* property) {                                    \
        sClass.addProperty(property);                                                           \
    }

#define REFLECT_SAVE(Class)                                                                     \
    REFLECT_KEEP void Class::save(cWriter* writer) {                                                    \
        if (!skipsSave()) {                                                                         \
            writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);                                      \
            writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);   \
            writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);               \
            writeProperties(this, writer);                                                      \
            writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);                                    \
        }                                                                                       \
    }

// The factory registered with the class descriptor: allocate, construct, register with the reflection manager.
#define REFLECT_CREATE(Class)                                                                   \
    REFLECT_KEEP cReflect* Class::create(const cObjectCreateArgs* args) {                            \
        Class* object = new (gReflectedTag, getPool()) Class;                                   \
        cObjectId id = args->mId;                                                               \
        cReflectionManager::get().addObject(object, id);                                        \
        endCreate();                                                                            \
        return object;                                                                          \
    }

#define REFLECT_ISKINDOF(Class, Base)                                                           \
    REFLECT_KEEP bool Class::isKindOf(const cClassDescriptor* descriptor) const {                    \
        if (&sClass == descriptor) {                                                            \
            return true;                                                                        \
        }                                                                                       \
        return Base::isKindOf(descriptor);                                                      \
    }

#define REFLECT_GET_CLASS(Class)                                                                \
    REFLECT_KEEP const cClassDescriptor* Class::getClass() const {                                    \
        return &sClass;                                                                         \
    }                                                                                           \
                                                                                                \
    REFLECT_KEEP const cFxString* Class::getClassName() const {                                    \
        return &sClassName;                                                                     \
    }

#endif
