#ifndef GAME_CWRITER_H
#define GAME_CWRITER_H

#include "game/cFxString.h"
#include "game/cFxStringBuf.h"

// The serialiser the reflected objects write themselves to (tags are global cFxStrings).
class cWriter {
public:
    virtual void beginDocument();
    virtual void beginElement(const cFxString& tag, const cFxString& attrs);
    virtual void writeAttribute(const cFxString& tag, const cFxStringBuf& value, const cFxString& attrs);
    virtual void endAttributes();
    virtual void beginText();
    virtual void writeText(const cFxStringBuf&);    // the text of the open element
    virtual void endText();
    virtual void endElement(const cFxString& tag, const cFxString& attrs);
};

#endif
