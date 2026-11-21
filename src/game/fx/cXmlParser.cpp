// The XML-like text reader behind cXmlReader ("<?xml ...?>", elements with quoted attributes,
// text, comments), and the error it raises for a document it cannot read.
#include "game/cFxStringBuf.h"
#include "game/cXmlReader.h"
#include "game/cXmlError.h"
#include "game/boot_screens_calls.h"
#include "game/net/placement_new.h"
#include "game/fxString.h"
#include <ctype.h>

extern "C" int sprintf(char* buffer, const char* format, ...);
extern "C" void abort();

// tab, line feed, carriage return and space
static inline bool isSpace(u16 c) {
    bool space = false;
    int d = c + 0xFFF7;
    if ((u16)d <= 0x17 && ((1 << d) & 0x800013)) {
        space = true;
    }
    return space;
}

// constructors the header only declares, defined inline here
inline cXmlNameBuffer::cXmlNameBuffer() {
    mLength = 0;
}

inline cXmlTextBuffer::cXmlTextBuffer() {
    mLength = 0;
}

inline cXmlAttribute::cXmlAttribute() {}

inline cXmlAttributeList::cXmlAttributeList() {
    mCount = 0;
}

inline cXmlAttribute& cXmlAttributeList::at(int index) {
    return ((cXmlAttribute*)mStorage)[index];
}

// the markup's name characters: letters, digits and . - _ :
inline bool cXmlMarkupParser::isNameChar(u16 c) {
    return isLetter(c) || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_' || c == ':';
}

// skips to the end of a comment, the "<!--" being read
inline void cXmlMarkupParser::skipComment() {
    while (mChar != -1) {
        if (mChar == '-') {
            nextChar();
            if (mChar == '-') {
                nextChar();
                if (mChar == '>') {
                    nextChar();
                    return;
                }
                error();
            }
        } else {
            nextChar();
        }
    }
}

inline int cXmlAttributeList::size() const {
    return mCount;
}

inline void cXmlAttributeList::resize(int count) {
    if (count < mCount) {
        mCount = count;
    } else {
        for (int i = mCount; i < count; ++i) {
            new (&at(i)) cXmlAttribute;
        }
        mCount = count;
    }
}

inline bool cXmlNameBuffer::equals(const cXmlNameBuffer& other) const {
    if (mLength != other.mLength) {
        return false;
    }
    const char* b = other.mText;
    const char* a = mText;
    for (; a != mText + mLength; ++a, ++b) {
        if (*a != *b) {
            return false;
        }
    }
    return true;
}

// The characters narrowed to bytes; the terminator is taken off the length in place.
inline cXmlTextBuffer::cXmlTextBuffer(const cFxStringBuf& string) {
    const u16* chars;
    char* end;
    char* p;
    u32 length;
    if (string.mpRep) {
        length = ((u32*)string.mpRep->mpChars)[-1] >> 1;
        --length;
    } else {
        length = 0;
    }
    chars = string.chars();
    mLength = length;
    end = mText + length;
    for (p = mText; p != end; ++p, ++chars) {
        *p = *chars;
    }
}

inline bool cXmlNameBuffer::equals(const cXmlTextBuffer& other) const {
    if (mLength != other.mLength) {
        return false;
    }
    const char* b = other.mText;
    const char* a = mText;
    for (; a != mText + mLength; ++a, ++b) {
        if (*a != *b) {
            return false;
        }
    }
    return true;
}

// the predefined entities and the name the prolog must have
static cXmlTextBuffer sEntityAmp("amp");
static cXmlTextBuffer sEntityApos("apos");
static cXmlTextBuffer sEntityGt("gt");
static cXmlTextBuffer sEntityLt("lt");
static cXmlTextBuffer sEntityQuot("quot");
static cXmlNameBuffer sPrologName("xml");

cFxString8 cXmlLineError::getMessage() {
    char line[32];
    sprintf(line, "Line %d: ", 0);
    cFxString8 prefix(line);
    return fxString8Concat(prefix, cXmlError::getMessage());
}

cXmlMarkupParser::cXmlMarkupParser() {
    mBufferPos = 0x40;
    mBufferLength = 0;
    mDepth = 0;
    mMode = 7;
    mChar = -1;
    mbOpened = false;
    mbEmptyElement = false;
    mbTextDue = false;
}

void cXmlAttributeList::clear() {
    for (int i = 0; i != mCount; ++i) {
        at(i).~cXmlAttribute();
    }
    mCount = 0;
}

cFxStringBuf cXmlMarkupParser::getAttribute(const cFxStringBuf& name, const cFxStringBuf& defaultValue) {
    cXmlTextBuffer key(name);
    for (int i = 0; i != mItems.mCount; ++i) {
        cXmlAttribute& item = mItems.at(i);
        if (item.mName.equals(key)) {
            return xmlParserGetAttributeValue(this, i);
        }
    }
    return defaultValue;
}

void cXmlMarkupParser::skipElement() {
    cXmlTextBuffer target;
    cXmlTextBuffer current;
    target.assign(mName);
    target.toLower();
    int depth = mDepth - 1;
    do {
        next();
        if (depth == mDepth && mMode == 3) {
            current.assign(mName);
            cXmlTextBuffer lowered = current;
            lowered.toLower();
            current = lowered;
            if (current.equals(target)) {
                break;
            }
        }
    } while (mMode != 6);
}

int cXmlTextBuffer::equals(const cXmlTextBuffer& other) const {
    if (mLength != other.mLength) {
        return false;
    }
    const char* a = mText;
    const char* b = other.mText;
    for (; a != mText + mLength; ++a, ++b) {
        if (*a != *b) {
            return false;
        }
    }
    return true;
}

cXmlTextBuffer& cXmlTextBuffer::assign(const cXmlNameBuffer& name) {
    mLength = name.mLength;
    const char* source = name.mText;
    char* end = mText + mLength;
    for (char* p = mText; p != end; ++p, ++source) {
        *p = *source;
    }
    return *this;
}

void cXmlTextBuffer::toLower() {
    char* end = mText + mLength;
    for (char* p = mText; p != end; ++p) {
        char c = *p;
        if (c >= 'A' || c <= 'Z') {     // sic: every character is shifted
            *p = c + 0x20;
        }
    }
}

void cXmlTextBuffer::copy(const cXmlTextBuffer& other) {
    *this = other;
}

void cXmlMarkupParser::open(int handle) {
    mDepth = 0;
    mMode = 7;
    mChar = -1;
    mbOpened = false;
    mbEmptyElement = false;
    mbTextDue = false;
    mHandle = handle;
    nextChar();
    readToken();
    mbOpened = true;
    if (mToken == 0x10002) {
        parseProlog();
        if (!mName.equals(sPrologName)) {
            error();
        }
    }
    skipWhitespace();
    mMode = 0;
}

void cXmlMarkupParser::skipWhitespace() {
    if (mToken != 0x10000) {
        return;
    }
    while (isSpace(mChar)) {
        nextChar();
    }
    readToken();
}

int cXmlMarkupParser::nextChar() {
    if (mBufferPos >= mBufferLength) {
        if (refill()) {
            return -1;
        }
    }
    mChar = mBuffer[mBufferPos];
    mBufferPos++;
    return mChar;
}

void cXmlMarkupParser::next() {
    if (mbEmptyElement) {
        if (mbTextDue) {
            mbTextDue = false;
            mText.mLength = 0;
            mMode = 4;
        } else {
            mbEmptyElement = false;
            mDepth--;
            mbTextDue = true;
            mMode = 3;
            mItems.clear();
        }
        return;
    }
    reset();
    if (mbTextDue) {
        mbTextDue = false;
        readText(mText);
        mMode = 4;
    } else if (mToken == 0x10002) {
        parseProlog();
    } else if (mToken == '<') {
        parseStartTag();
    } else if (mToken == 0x10005) {
        parseEndTag();
    } else if (mToken == 0x10007) {
        mMode = 6;
    } else {
        error();
    }
}

int cXmlMarkupParser::readHexBytes(char* out, int maxBytes) {
    int value = 0;
    int second = 0;
    if (mbEmptyElement) {
        return 0;
    }
    reset();
    mbTextDue = false;
    int count = 0;
    for (;;) {
        int c = mChar;
        if (c == -1) {
            readToken();
            return count;
        }
        if (c == '<') {
            readToken();
            if (mToken == 0x10006) {
                skipComment();
                continue;
            }
            return count;
        }
        if (!isspace(c)) {
            if (count < maxBytes) {
                char ch = c;
                int digit;
                if (ch >= '0' && ch <= '9') {
                    digit = ch - '0';
                } else if (ch >= 'a' && ch <= 'z') {
                    digit = ch - 'a' + 10;
                } else {
                    digit = ch - 'A' + 10;
                }
                value = (value << 4) + digit;
                if (second == 1) {
                    *out = value;
                    value = 0;
                    count++;
                    out++;
                }
                second ^= 1;
            }
            nextChar();
        } else {
            nextChar();
        }
    }
}

void cXmlMarkupParser::parseProlog() {
    readToken();
    if (mToken != 0x10001) {
        error();
    }
    mName.copy(mTokenName);
    readToken();
    parseAttributes();
    skipWhitespace();
    if (mToken != 0x10003) {
        error();
    }
    mbTextDue = true;
    mMode = 1;
}

void cXmlNameBuffer::copy(const cXmlNameBuffer& other) {
    *this = other;
}

void cXmlMarkupParser::parseStartTag() {
    readToken();
    mName.copy(mTokenName);
    readToken();
    parseAttributes();
    skipWhitespace();
    if (mToken == 0x10004) {
        mbEmptyElement = true;
    }
    mDepth++;
    mbTextDue = true;
    mMode = 2;
}

void cXmlMarkupParser::parseEndTag() {
    readToken();
    mName.copy(mTokenName);
    readToken();
    skipWhitespace();
    mDepth--;
    mbTextDue = true;
    mMode = 3;
}

void cXmlMarkupParser::parseAttributes() {
    skipWhitespace();
    while (mToken == 0x10001) {
        readToken();
        skipWhitespace();
        readToken();
        skipWhitespace();
        int quote = mToken;
        cXmlTextBuffer value;
        readQuoted(value, quote);
        readToken();
        addAttribute(mTokenName, value);
        skipWhitespace();
    }
}

void cXmlMarkupParser::addAttribute(const cXmlNameBuffer& name, const cXmlTextBuffer& value) {
    int index = mItems.size();
    mItems.resize(index + 1);
    cXmlAttribute& item = mItems.at(index);
    item.mName = name;
    item.mValue.copy(value);
}

void cXmlMarkupParser::readQuoted(cXmlTextBuffer& out, int quote) {
    while (mChar != quote) {
        if (mChar == '&') {
            out.push(parseEntity());
        } else {
            out.push(mChar);
            nextChar();
        }
    }
    readToken();
}

void cXmlTextBuffer::push(char c) {
    mText[mLength] = c;
    mLength++;
}

void cXmlMarkupParser::readText(cXmlTextBuffer& out) {
    out.mLength = 0;
    for (;;) {
        int c = mChar;
        if (c == -1) {
            readToken();
            return;
        }
        if (c == '<') {
            readToken();
            if (mToken == 0x10006) {
                skipComment();
                continue;
            }
            return;
        }
        if (c == '&') {
            if (out.mLength != 0xFC) {
                out.push(parseEntity());
            }
            continue;
        }
        if (out.mLength != 0xFC) {
            out.push((u16)c);
        }
        nextChar();
    }
}

int cXmlMarkupParser::parseEntity() {
    nextChar();
    cXmlTextBuffer entity;
    while (mChar != ';') {
        entity.push(mChar);
        nextChar();
    }
    nextChar();
    const cXmlTextBuffer& name = entity;      // read through a reference
    if (name.equals(sEntityAmp)) {
        return '&';
    }
    if (name.equals(sEntityApos)) {
        return '\'';
    }
    if (name.equals(sEntityGt)) {
        return '>';
    }
    if (name.equals(sEntityLt)) {
        return '<';
    }
    if (name.equals(sEntityQuot)) {
        return '"';
    }
    return fxString8ToS64(cFxString8(name.mText, name.mLength), 0, -1);
}

void cXmlMarkupParser::reset() {
    mMode = 7;
    mName.mLength = 0;
    mItems.clear();
    mText.mLength = 0;
}

int cXmlMarkupParser::refill() {
    if (mBufferPos >= 0x40) {
        // mHandle is the stream pointer
        int count = streamRead(reinterpret_cast<cXmlFileStream*>(mHandle), mBuffer, 0x40);
        mBufferLength = count;
        mBufferPos = 0;
        if (count < 0) {
            mChar = -1;
            return 1;
        }
    } else {
        mChar = -1;
        return 1;
    }
    return 0;
}

void cXmlMarkupParser::readToken() {
    int c = mChar;
    if (c == -1) {
        mToken = 0x10007;
        return;
    }
    if (isSpace(c)) {
        do {
            nextChar();
        } while (isSpace(mChar));
        mToken = 0x10000;
        return;
    }
    if (isLetter(c) || mChar == '_' || mChar == ':') {
        cXmlNameBuffer& name = mTokenName;
        name.mLength = 0;
        name.push(mChar);
        nextChar();
        while (isNameChar(mChar)) {
            name.push(mChar);
            nextChar();
        }
        mToken = 0x10001;
        return;
    }
    mToken = mChar;
    nextChar();
    if (mToken == '<' && mChar == '?') {
        mToken = 0x10002;
        nextChar();
    } else if (mToken == '<' && mChar == '!') {
        nextChar();
        nextChar();
        nextChar();
        mToken = 0x10006;
    } else if (mToken == '?' && mChar == '>') {
        mToken = 0x10003;
        nextChar();
    } else if (mToken == '/' && mChar == '>') {
        mToken = 0x10004;
        nextChar();
    } else if (mToken == '<' && mChar == '/') {
        mToken = 0x10005;
        nextChar();
    }
}

// letters, and every character above 0x7F
int cXmlMarkupParser::isLetter(u16 c) {
    int letter = 0;
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c > 0x7F) {
        letter = 1;
    }
    return letter;
}

void cXmlNameBuffer::push(char c) {
    mText[mLength] = c;
    mLength++;
}

void cXmlMarkupParser::error() {
    {
        cFxString8 text("Badly formed XML document.");
        cXmlLineError exception(text);
        exception.report();
    }
    abort();
}

// constructor templates over the character type (as the cFxStringBuf one narrows wide characters)
template <class C> cXmlTextBuffer::cXmlTextBuffer(const C* chars) {
    mLength = 0;
    char* p = mText;
    while (*chars) {
        mLength++;
        *p++ = *chars++;
    }
}

template <class C> cXmlNameBuffer::cXmlNameBuffer(const C* chars) {
    mLength = 0;
    char* p = mText;
    while (*chars) {
        mLength++;
        *p++ = *chars++;
    }
}
