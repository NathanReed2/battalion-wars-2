// The error object for the XML reader: it carries a message and is reported through report().
// The reader (cXmlParser) builds the derived class and aborts after reporting it.
#ifndef GAME_CXMLERROR_H
#define GAME_CXMLERROR_H

#include "game/cFxString8.h"

class cXmlError {
public:
    cXmlError(const cFxString8& message) : mcMessage(message) {}
    virtual ~cXmlError();
    virtual void report();                  // asks for the message, nothing else (the print is compiled out)
    virtual cFxString8 getMessage();

  cFxString8 mcMessage;
};

// the same error with its own message
class cXmlLineError : public cXmlError {
public:
    cXmlLineError(const cFxString8& message) : cXmlError(message), mLine(0) {}
    virtual cFxString8 getMessage();
    virtual ~cXmlLineError();

  int mLine;                   // "Line %d: "
};

#endif
