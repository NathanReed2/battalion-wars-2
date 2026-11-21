// Strings and paths: cFilePath ("@volume:dir/file"), its helpers on cFxString8, and the constructors of cFxString8 and
// cFxStringBuf (a 16-bit string value type).
#include "game/cFilePath.h"
#include "game/cFxString8Buf.h"
#include "game/cStringTemp.h"
#include "game/fxstring_calls.h"
#include "game/cFxStringPool.h"
#include "game/vsprintf.h"
#include "game/cFileMount.h"
#include "game/cFileDevice.h"

// fxString8Substring (the substring [start, end)) reads only the handle, cFxString8Buf's first member
static inline const cFxString8Buf& asBuffer(const cFxString8& string) {
    return reinterpret_cast<const cFxString8Buf&>(string);
}

cFilePath::cFilePath() : mPath("") {
    mbValid = 0;
}

cFilePath::cFilePath(const cFilePath& other) : mPath("") {
    mbValid = other.mbValid;
    mPath.assign(other.mPath);
}

cFilePath& cFilePath::operator=(const cFilePath& other) {
    mbValid = other.mbValid;
    mPath.assign(other.mPath);
    return *this;
}

cFilePath::cFilePath(const cFxString8& text) {
    set(text);
}

cFilePath::cFilePath(const char* text) {
    set(cFxString8(text));
}

cFilePath& cFilePath::operator=(const char* text) {
    set(cFxString8(text));
    return *this;
}

// this directory followed by the relative path (a leading '/' of it is dropped)
cFilePath cFilePath::resolve(const cFxString8& relative) const {
    if (mbValid) {
        cFilePath result;
        result.mbValid = 1;
        cFxString8Buf base(filePathGetText(this));
        int last = base.length() - 1;
        if (base.chars()[last] != ':') {
            base += "/";
        }
        if (fxString8GetLength(relative) && relative.chars()[0] == '/') {
            base += fxString8Substring(asBuffer(relative), 1, fxString8GetLength(relative));
        } else {
            base += relative;
        }
        result.set(cFxString8(base));
        return result;
    }
    return *this;
}

// The parent directory: the path resolved against "..". Nothing calls it.
cFilePath filePathGetParent(const cFilePath& path) {
    return path.resolve(cFxString8(".."));
}

cFxString8Buf& cFxString8Buf::operator+=(const cFxString8& string) {
    fxString8BufAssignString(this, fxString8Concat(this->string(), string));
    return *this;
}

cFxString8Buf& cFxString8Buf::operator+=(const char* chars) {
    fxString8BufAssignString(this, string() + chars);
    return *this;
}

cFxString8 operator+(const cFxString8& a, const char* b) {
    cFxString8 text(b);
    cFxString8Buf sum(a, text);
    return cFxString8(sum);
}

char cFxString8::charAt(int index) const {
    return *(const char*)((u32)chars() + index);
}

// the volume name
cFxString8 cFilePath::getVolume() const {
    if (mbValid) {
        cFxString8 volume;
        int pos = 1;
        bool found = readVolume(filePathGetText(this), volume, pos);
        if (found) {
            return volume;
        }
        return cFxString8("");
    }
    return cFxString8("");
}

// the path after the volume
cFxString8 cFilePath::getLocalPath() const {
    if (mbValid) {
        int colon = fxString8FindChar(mPath, ':', 0);
        return fxString8Substring(asBuffer(mPath), colon + 1, fxString8GetLength(mPath));
    }
    return cFxString8("");
}

// the device of the volume and the path on it
bool cFilePath::getSystemPath(cFileDevice*& device, cFxString8& path) const {
    if (mbValid) {
        cFxString8 volume = getVolume();
        cFileMount* mount = fileMountFind(cStringTemp(volume));
        if (mount && mount->mpDevice) {
            device = mount->mpDevice;
            cFilePath full = mount->getRoot().resolve(getLocalPath());
            path.assign(device->getSystemPath(full));
            return true;
        }
    }
    fxSetLastError(0xE0030006);
    return false;
}

cFilePath cFileMount::getRoot() const {
    return mRoot;
}

void cFilePath::set(const cFxString8& text) {
    int pos = 0;
    if (skipAt(text, pos)) {
        parse(text);
    } else {
        mbValid = 0;
    }
}

// "@volume:" and the components of text, ".." in front kept, the others cancelled
void cFilePath::parse(const cFxString8& text) {
    int pos = 0;
    if (skipAt(text, pos)) {
        cFxString8 volume;
        if (readVolume(text, volume, pos) && fxString8FindChar(volume, '/', 0) == -1) {
            cFxString8 rest("");
            bool invalid = false;
            int ups = readComponents(text, rest, pos, invalid);
            if (!invalid) {
                cFxString8Buf path(fxString8Concat(fxString8Concat(cFxString8("@"), volume), cFxString8(":")));
                for (int i = 0; i != ups; i++) {
                    if (i) {
                        path += "/..";
                    } else {
                        path += "..";
                    }
                }
                if (ups && fxString8GetLength(rest)) {
                    path += "/";
                }
                mPath.assign(fxString8Concat(path.string(), rest));
                mbValid = 1;
                return;
            }
        }
    }
    mbValid = 0;
    mPath.assign(text);
}

// skips a '@' at pos
bool cFilePath::skipAt(const cFxString8& text, int& pos) const {
    int at = pos;
    if (fxString8GetLength(text) > at && text.charAt(at) == '@') {
        pos = pos + 1;
        return true;
    }
    return false;
}

// reads "volume:" at pos
bool cFilePath::readVolume(const cFxString8& text, cFxString8& volume, int& pos) const {
    int colon = fxString8FindText(text, ":", pos);
    if (colon <= pos + 1) {
        fxSetLastError(0xE0030006);
        return false;
    }
    volume.assign(fxString8Substring(asBuffer(text), pos, colon));
    pos = colon + 1;
    return true;
}

// reads the components from pos into rest ('.' and cancelled ones dropped), returns how many ".." are left
int cFilePath::readComponents(const cFxString8& text, cFxString8& rest, int& pos, bool& invalid) const {
    int slash = fxString8FindText(text, "/", pos);
    if (slash >= 0) {
        if (slash == pos) {
            invalid = true;
            return 0;
        }
        cFxString8 component = fxString8Substring(asBuffer(text), pos, slash);
        if (fxString8FindChar(component, ':', 0) >= 0) {
            invalid = true;
            return 0;
        }
        if (component.equals(".")) {
            pos = pos + 2;
            return readComponents(text, rest, pos, invalid);
        }
        if (component.equals("..")) {
            pos = pos + 3;
            return readComponents(text, rest, pos, invalid) + 1;
        }
        pos = slash + 1;
        int ups = readComponents(text, rest, pos, invalid);
        if (ups == 0) {
            if (fxString8GetLength(rest)) {
                rest.assign(fxString8Concat(component + "/", rest));
            } else {
                rest.assign(component);
            }
            return 0;
        }
        return ups - 1;
    }
    cFxString8 component = fxString8Substring(asBuffer(text), pos, fxString8GetLength(text));
    if (component.equals(".")) {
        rest.assign("");
        return 0;
    }
    if (component.equals("..")) {
        rest.assign("");
        return 1;
    }
    rest.assign(component);
    return 0;
}

int cFxString8::equals(const char* other) const {
    return stringCompareThreeWay(chars(), other, 0, 0, 1, fxString8GetLength(*this), -1);
}

cFxString8::cFxString8() {
    mpRep = 0;
}

cFxString8::cFxString8(const cFxString8Buf& buffer) {
    int length = buffer.mpRep ? fxStringRepGetSize(buffer.mpRep) - 1 : 0;
    mpRep = fxStringNewRep(length + 1);
    fxString8CopyChars(this, buffer.mpRep ? (const char*)buffer.mpRep->mpChars : fxEmptyString8());
}

cFxString8::cFxString8(const cFxStringBuf& wide) {
    int length = wide.mpRep ? (fxStringRepGetSize(wide.mpRep) >> 1) - 1 : 0;
    mpRep = fxStringNewRep(length + 1);
    fxString8CopyChars16(this, wide.chars());
}

cFxString8::cFxString8(const cFxString8& other) {
    mpRep = other.mpRep;
    fxStringAddRefRep(mpRep);
}

cFxString8::cFxString8(const char* chars) {
    mpRep = fxStringNewRep(fxStringLength8(chars) + 1);
    fxString8CopyChars(this, chars);
}

cFxString8::cFxString8(const char* chars, int count) {
    mpRep = fxStringNewRep(count + 1);
    fxString8CopyChars(this, chars);
}

cFxString8::~cFxString8() {
    fxStringReleaseRep(mpRep);
}

cFxString8& cFxString8::assign(const cFxString8& other) {
    fxStringReleaseRep(mpRep);
    mpRep = other.mpRep;
    fxStringAddRefRep(mpRep);
    return *this;
}

cFxString8& cFxString8::assign(const char* chars) {
    fxStringReleaseRep(mpRep);
    mpRep = fxStringNewRep(fxStringLength8(chars) + 1);
    fxString8CopyChars(this, chars);
    return *this;
}

cFxStringBuf::cFxStringBuf() {
    mpRep = 0;
}

cFxStringBuf::cFxStringBuf(const cFxString8& narrow) {
    int length = narrow.mpRep ? fxStringRepGetSize(narrow.mpRep) - 1 : 0;
    mpRep = fxStringNewRep(length * 2 + 2);
    fxStringBufCopyChars8(this, narrow.chars());
}

cFxStringBuf::cFxStringBuf(const cFxString& other) {
    int length = other.mpRep ? (fxStringRepGetSize(other.mpRep) >> 1) - 1 : 0;
    mpRep = fxStringNewRep(length * 2 + 2);
    fxStringBufCopyChars16(this, other.mpRep ? other.mpRep->mpChars : fxEmptyString16());
}

cFxStringBuf::cFxStringBuf(const cFxStringBuf& other) {
    mpRep = other.mpRep;
    fxStringAddRefRep(mpRep);
}

cFxStringBuf::cFxStringBuf(const char* text) {
    mpRep = fxStringNewRep(fxStringLength8(text) * 2 + 2);
    fxStringBufCopyChars8(this, text);
}

cFxStringBuf::cFxStringBuf(const u16* text) {
    mpRep = fxStringNewRep(fxStringLength16(text) * 2 + 2);
    fxStringBufCopyChars16(this, text);
}

cFxStringBuf::cFxStringBuf(const char* text, int count) {
    mpRep = fxStringNewRep(count * 2 + 2);
    fxStringBufCopyChars8(this, text);
}

cFxStringBuf::cFxStringBuf(const u16* text, int count) {
    mpRep = fxStringNewRep(count * 2 + 2);
    fxStringBufCopyChars16(this, text);
}

cFxStringBuf::~cFxStringBuf() {
    fxStringReleaseRep(mpRep);
}

cFxStringBuf& cFxStringBuf::operator=(const cFxStringBuf& other) {
    fxStringReleaseRep(mpRep);
    mpRep = other.mpRep;
    fxStringAddRefRep(mpRep);
    return *this;
}

cFxStringBuf& cFxStringBuf::operator=(const u16* text) {
    fxStringReleaseRep(mpRep);
    mpRep = fxStringNewRep(fxStringLength16(text) * 2 + 2);
    fxStringBufCopyChars16(this, text);
    return *this;
}

// sprintf into a string
cFxStringBuf formatString(const char* format, ...) {
    char buffer[0x1000];
    va_list args;
    va_start(args, format);
    int count = vsprintf(buffer, format, args);
    va_end(args);
    return cFxStringBuf(buffer, count);
}

// decimal digits of a 64-bit number
cFxStringBuf formatNumber(s64 number) {
    u16 digits[25];
    int first = 25;
    if (number == 0) {
        first = 24;
        digits[24] = '0';
    } else {
        bool negative;
        u64 value;
        if (number < 0) {
            negative = true;
            value = -number;
        } else {
            negative = false;
            value = number;
        }
        while (value != 0) {
            digits[--first] = '0' + value % 10;
            value /= 10;
        }
        if (negative) {
            first--;
            digits[first] = '-';
        }
    }
    return cFxStringBuf(digits + first, 25 - first);
}

cFxStringBuf formatFloat(double value) {
    return formatString("%g", value);
}

// the empty cFxStringBuf (a property group's empty description) and the empty cFxString8, template
// static members, each built behind its guard byte
template <class T> T cFxStringEmpty<T>::sValue;
template cFxStringBuf cFxStringEmpty<cFxStringBuf>::sValue;
template cFxString8 cFxStringEmpty<cFxString8>::sValue;
