#line 1
#include "size_t.h"
#include "wchar_t.h"

size_t wcslen(const wchar_t *pStr) {
    size_t len = -1;
    wchar_t* p = (wchar_t*)pStr - 1;

    do {
        len++;
    } while(*++p);

    return len;
}

wchar_t* wcscpy(wchar_t *pDest, const wchar_t *pSrc) {
    const wchar_t* p = (wchar_t*)pSrc - 1;
    wchar_t* q = (wchar_t*)pDest - 1;

    while (*++q = *++p);
    return pDest;
}

wchar_t* wcsncpy(wchar_t *pDest, const wchar_t *pSrc, size_t num) {
    const wchar_t* p = (const wchar_t*)pSrc - 1;
    wchar_t* q = (wchar_t*)pDest - 1;
    wchar_t zero = 0;

    num++;

    while (--num) {
        if (!(*++q = *++p)) {
            while (--num) {
                *++q = 0;
            }

            break;
        }
    }

    return pDest;
}

int wcscmp(const wchar_t *pStr1, const wchar_t *pStr2) {
    const wchar_t* p1 = (wchar_t *)pStr1 - 1;
    const wchar_t* p2 = (wchar_t *)pStr2 - 1;
    wchar_t	c1, c2;

    while ((c1 = *++p1) == (c2 = *++p2)) {
        if (!c1) {
            return 0;
        }
    }

    return c1 - c2;
}

wchar_t* wcschr(const wchar_t *pStr, const wchar_t chr) {
    const wchar_t* p = (wchar_t*)pStr - 1;
    wchar_t c = (chr & 0xFFFF);
    wchar_t ch;

    while (ch = (*++p& 0xFFFF)) {
        if (ch == c) {
            return ((wchar_t*)p);
        }
    }

    return (c ? 0 : (wchar_t*)p);
}

wchar_t* wcsstr(const wchar_t *pStr, const wchar_t *pPat) {
    wchar_t* s1 = (wchar_t*)pStr - 1;
    wchar_t* p1 = (wchar_t*)pPat - 1;
    wchar_t firstc, c1, c2;

    if (!(firstc = *++p1)) {
        return (wchar_t*)pStr;
    }

    while (c1 = *++s1) {
        if (c1 == firstc) {
            const wchar_t* s2 = s1 - 1;
            const wchar_t* p2 = p1 - 1;

            while ((c1 = *++s2) == (c2 = *++p2) && c1);

            if (!c2) {
                return s1;
            }
        }
    }

    return 0;
}
