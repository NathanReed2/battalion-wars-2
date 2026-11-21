// The reflection manager's XML loader: token helpers over cXmlReader and the tag and attribute names it matches.
#include "game/cPropertyGroupEnd.h"
#include "game/cXmlReader.h"
#include "game/reflectXml.h"

// Token kinds cXmlReader::getMode returns
enum {
    TOKEN_END_TAG = 3,
    TOKEN_TEXT = 4,
};

// The characters of a string, its representation read once (cFxStringBuf::chars reads it twice here)
static inline const u16* charsOf(const cFxStringBuf& string) {
    cFxStringRep* rep = string.mpRep;
    return rep ? rep->mpChars : fxEmptyString16();
}

void xmlSkipBlankText(cXmlReader* reader) {
    cFxStringBuf text;
    if (reader->getMode() == TOKEN_TEXT) {
        text = reader->getText();
        if (fxStringBufGetLength(&text) == 0) {
            reader->advance();
            return;
        }
        for (int i = 0; i < fxStringBufGetLength(&text); i++) {
            if (!reader->isSpace(charsOf(text)[i])) {
                return;
            }
        }
        reader->advance();
    }
}

bool xmlReadEndTag(cXmlReader* reader, cFxStringBuf tag) {
    reader->advance();
    xmlSkipBlankText(reader);
    return xmlIsEndTag(reader, tag);
}

bool xmlIsEndTag(cXmlReader* reader, cFxStringBuf tag) {
    cFxStringBuf name;
    if (reader->getMode() == TOKEN_END_TAG) {
        tag = fxStringBufToLower(asString(tag));
        name = fxStringBufToLower(reader->getName());
        if (string16CompareThreeWay(charsOf(tag), charsOf(name), 0, 0, 1, -1, -1)) {
            return true;
        }
    }
    return false;
}

// Tag and attribute names, in the order the static initialiser builds them
cFxString gXmlTagEditHint("EditHint");
cFxString gXmlTagType("type");
cFxString gXmlTagDefaultValue("defaultValue");
cFxString gXmlTagMinimum("minimum");
cFxString gXmlTagMaximum("maximum");
cFxString gXmlTagStep("step");
cFxString gXmlTagInteger("integer");
cFxString gXmlTagMaxLength("maxLength");
cFxString gXmlTagNumeric("numeric");
cFxString gXmlTagAlpha("alpha");
cFxString gXmlTagAttribute("Attribute");
cFxString gXmlTagName("name");
cFxString gXmlTagElements("elements");
cFxString gXmlTagItem("Item");
cFxString gXmlTagClass("Class");
cFxString gXmlTagBase("base");
cFxString gXmlTagId("id");
cFxString gXmlTagValue("value");
cFxString gXmlTagEnum("Enum");
cFxString gXmlTagShortdesc("shortdesc");
cFxString gXmlTagLongdesc("longdesc");
cFxString gXmlTagGroup("Group");
cFxString gXmlTagDescription("description");
cFxString gXmlTagPointer("Pointer");
cFxString gXmlTagReflect("Reflect");
cFxString gXmlTagInstances("Instances");
cFxString gXmlTagObject("Object");
cFxString gXmlTagResource("Resource");
cFxString gXmlTagHints("Hints");
cFxString gXmlTagInstanceCount("InstanceCount");
cFxString gXmlTagAbstract("abstract");
cFxString gXmlTagBitfield("Bitfield");
cFxString gXmlTagDelete("Delete");
cFxString gXmlTagDefault("Default");
