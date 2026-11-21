// Text file reader the pack loaders build on the stack: a stream and a parser that
// the virtual functions forward to. The parser reads XML-like markup ("<?xml ...?>", elements with quoted attributes,
// text, comments) one character at a time through a 64-byte buffer and hands out one event per next(): the current
// element's name and up to 64 attributes or its text.
#ifndef GAME_CXMLREADER_H
#define GAME_CXMLREADER_H

#include "game/cFxString.h"
#include "game/cFxString8.h"
#include "game/cFxStringBuf.h"

class cFxStringBuf;

extern "C" void xmlParserItemDestroy(void* item);              // item destructor (empty)

class cNetAllocator;
class cFileDevice;
class cFilePath;

// A buffered file: reads and writes go through the device with a read buffer and a write buffer from a heap.
struct cXmlFileStream {
    cXmlFileStream();
    ~cXmlFileStream();
    void close();

  cFileDevice* mpDevice;
  int mHandle;                 // -1 until a file is opened
  cNetAllocator* mpHeap;       // the buffers' heap
  void* mpReadBuffer;
  u8* mpReadCursor;            // next unread byte of the read buffer
  int mReadBufferSize;
  int mReadAvailable;          // bytes left behind the cursor
  u8 mReadAhead[8];            // bytes read ahead (mPending of them), taken first
  int mPending;                // bytes read ahead of the device position
  void* mpWriteBuffer;
  int mWriteBufferSize;
  int mWriteCount;             // bytes waiting in the write buffer
};

// A name or a value as plain characters with the length after them.
struct cXmlTextBuffer;

struct cXmlNameBuffer {
    cXmlNameBuffer();
    template <class C> cXmlNameBuffer(const C*);
    void push(char);
    bool equals(const cXmlNameBuffer&) const;
    bool equals(const cXmlTextBuffer&) const;
    void copy(const cXmlNameBuffer&);

  char mText[0x5C];
  u32 mLength;
};

struct cXmlTextBuffer {
    cXmlTextBuffer();
    template <class C> cXmlTextBuffer(const C*);
    cXmlTextBuffer(const cFxStringBuf&);      // the characters narrowed to bytes
    void push(char);
    void copy(const cXmlTextBuffer&);
    cXmlTextBuffer& assign(const cXmlNameBuffer&);
    void toLower();
    int equals(const cXmlTextBuffer&) const;

  char mText[0xFC];
  u32 mLength;
};

// One attribute.
struct cXmlAttribute {
    cXmlAttribute();

  cXmlNameBuffer mName;
  cXmlTextBuffer mValue;
};

// Fixed room for 64 items, constructed on demand.
struct cXmlAttributeList {
    cXmlAttributeList();
    void clear();
    void resize(int);
    int size() const;
    cXmlAttribute& at(int);

  int mCount;
  u8 pad_04[4];
  u8 mStorage[64][0x160];
};

struct cXmlMarkupParser {
    cXmlMarkupParser();
    ~cXmlMarkupParser() {
        for (int i = 0; i != mItems.mCount; ++i) {
            xmlParserItemDestroy(mItems.mStorage[i]);
        }
        mItems.mCount = 0;
    }

    void next();
    void skipElement();
    int readHexBytes(char*, int);                       // (buffer, size)
    cFxStringBuf getAttribute(const cFxStringBuf&, const cFxStringBuf&);    // (name, default)
    void open(int);                                     // (file handle)
    void skipWhitespace();
    int nextChar();
    void parseProlog();
    void parseStartTag();
    void parseEndTag();
    void parseAttributes();
    void addAttribute(const cXmlNameBuffer&, const cXmlTextBuffer&);    // (name, value)
    void readQuoted(cXmlTextBuffer&, int);            // (out, closing quote)
    void readText(cXmlTextBuffer&);
    int parseEntity();
    void reset();
    int refill();
    void readToken();
    int isLetter(u16);
    bool isNameChar(u16);
    void skipComment();
    void error();

  int mHandle;               // the stream's file
  int mDepth;                // open elements
  int mMode;                 // 1 prolog, 2 start tag, 3 end tag, 4 text, 6 end of document, 7 none yet
  cXmlNameBuffer mName;    // the element's name
  u8 pad_6C[4];
  cXmlAttributeList mItems;
  cXmlTextBuffer mText;
  int mToken;                // 0x10000 white space, 0x10001 name, 0x10002 "<?", 0x10003 "?>", 0x10004 "/>",
                                            // 0x10005 "</", 0x10006 "<!--", 0x10007 end; otherwise the character itself
  cXmlNameBuffer mTokenName;
  int mChar;                 // the character being looked at; -1 at the end
  bool mbEmptyElement;        // the start tag ended in "/>": an end event is due
  bool mbTextDue;             // the tag just reported is followed by text
  bool mbOpened;
  u8 mBuffer[0x40];
  u32 mBufferPos;
  u32 mBufferLength;
  u8 pad_5A2C[4];
};

// The parser's current element or text as strings (cLevelLoader); the reader opens a file (textReaderFile).
class cXmlReader;
extern "C" {
int textReaderOpenFile(cXmlReader*, const char*);   // (reader, path)
cFxString xmlParserGetElementName(cXmlMarkupParser*);
cFxString xmlParserGetAttributeName(cXmlMarkupParser*, int);
cFxStringBuf xmlParserGetAttributeValue(cXmlMarkupParser*, int);
cFxStringBuf xmlParserGetText(cXmlMarkupParser*);
}

// The reader the loaders
// read a level file through. It has no constructor of its own: the pack loaders
// build it on the stack and open it. Every virtual forwards to the parser.
// Events (getMode): 2 start of an element, 3 end of one, 4 text, 6 end of the document, 7 none yet.
class cXmlReader {
public:
    virtual void advance();                                 // next(): reads the next event
    virtual void skipElement();
    virtual int readHexBytes(char*, int);
    virtual int getMode();                                  // the parser's mode
    virtual cFxString getName();                            // the element's name
    virtual cFxString getAttributeName(int);                           // the name of attribute `index`
    virtual int getItemCount();                             // the attribute count
    // the value of attribute `index`
    virtual cFxStringBuf getAttributeValue(int);
    // getAttribute(name, fallback): the loaders pass the name as it is and build a buffer
    // from gNoValue for the fallback
    virtual cFxStringBuf getAttribute(const cFxString&, const cFxStringBuf&);
    // the element's text
    virtual cFxStringBuf getText();
    virtual int getLineNumber();                                   // 0; nothing overrides it
    virtual int isSpace(int);                               // tab, newline, CR, space

  cXmlFileStream mStream;
  cXmlMarkupParser mParser;
};

#endif
