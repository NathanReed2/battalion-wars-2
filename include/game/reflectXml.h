// The functions of reflectXml.cpp that other files call.
#ifndef GAME_REFLECTXML_H
#define GAME_REFLECTXML_H

#include "game/gtypes.h"

class cFxStringBuf;
class cXmlReader;

bool xmlIsEndTag(cXmlReader* reader, cFxStringBuf tag);  // the token is an end tag with this name (ignoring case)
bool xmlReadEndTag(cXmlReader* reader, cFxStringBuf tag);  // reads on; true when the token is the end tag (name)
void xmlSkipBlankText(cXmlReader* reader);  // a text token of white space is consumed

#endif
