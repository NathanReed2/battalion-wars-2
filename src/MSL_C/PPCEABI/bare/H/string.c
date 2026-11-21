#line 1
#include "string.h"
#include "stdlib.h"
#include "locale.h"

#define K1 0x80808080
#define K2 0xfefefeff

char* strcpy(char *dst, const char *src) {
    register unsigned char *destb, *fromb;
    register unsigned int w, t, align;
    register unsigned int k1;
    register unsigned int k2;

    fromb = (unsigned char *)src;
    destb = (unsigned char *)dst;

    if ((align = ((int)fromb & 3)) != ((int)destb & 3)) {
        goto bytecopy;
    }

    if (align) {
        if ((*destb = *fromb) == 0) {
            return dst;
        }

        for (align = 3 - align; align; align--) {
            if ((*(++destb) = *(++fromb)) == 0) {
                return dst;
            }
        }

        ++destb;
        ++fromb;
    }

    k1 = K1;
    k2 = K2;

	w = *((int*)(fromb));
    t = w + k2;
    t &= ~w;
    t &= k1;
    if (t) {
        goto bytecopy;
    }

    --((int*)(destb));

    do {
        *(++((int*)(destb))) = w;
        w = *(++((int*)(fromb)));
        t = w + k2;
        t &= ~w;
        t &= k1;

        if (t) {
            goto adjust;
        }
    } while(1);

    adjust:
        ++((int*)(destb));
    bytecopy:
        if ((*destb = *fromb) == 0) {
            return dst;
        }
        do {
            if ((*(++destb) = *(++fromb)) == 0) {
                return dst;
            }

        } while(1);

        return dst;
}

char* strncpy(char *dst, const char *src, size_t n) {
    const unsigned char* p = (const unsigned char*)src - 1;
    unsigned char* q = (unsigned char*)dst -1 ;
    n++;

    while (--n) {
        if (!(*++q = *++p)) {
            while (--n) {
                *++q = 0;
            }
            break;
        }
    }

    return dst;
}

char* strcat(char *dst, const char *src) {
    const unsigned char* p = (unsigned char*)src - 1;
    unsigned char* q = (unsigned char*)dst - 1;

    while (*++q);
    q--;
    while (*++q = *++p);

    return dst;
}

char* strncat(char* dst, const char* src, size_t n)
{
    const unsigned char* p = (unsigned char*)src - 1;
    unsigned char* q = (unsigned char*)dst - 1;

    while (*++q)
        ;

    q--;
    n++;

    while (--n)
    {
        if (!(*++q = *++p))
        {
            q--;
            break;
        }
    }

    *++q = 0;

    return dst;
}

int strcmp(const char *str1, const char *str2) {
    register unsigned char *left = (unsigned char *)str1;
    register unsigned char *right = (unsigned char *)str2;
    int k1, k2, align, x, dist;
    unsigned int l1, r1;

    l1 = *left;
    r1 = *right;
    dist = l1 - r1;

    if (dist) {
        return dist;
    }

    if ((align = ((unsigned int)left & 3)) != ((unsigned int)right & 3)) {
        goto bytecopy;
    }
    if (align) {
        if (l1 == 0) {
            return (0);
        }
        for (align = 3 - align; align; align--) {
            l1 = *(++left);
            r1 = *(++right);
            if (l1 - r1) {
                return (l1 - r1);
            }
            if (l1 == 0) {
                return (0);
            }
        }
        left++;
        right++;
    }

    k1 = K1;
    k2 = K2;
    l1 = *(int*)left;
    r1 = *(int*)right;
    x = l1 + k2;
    x &= ~l1;
    if (x & k1) {
        goto adjust;
    }
    while(l1 == r1) {
        l1 = *(++((int*)(left)));
        r1 = *(++((int*)(right)));
        x = l1 + k2;
        if (x & k1) {
            goto adjust;
        }
    }

    adjust:
        l1 = *left;
        r1 = *right;
        dist = l1 - r1;
        if (dist) {
            return (dist);
        }
    bytecopy:
        if (l1 == 0) {
            return (0);
        }
        do {
            l1 = *(++left);
            r1 = *(++right);
            if (l1 - r1) {
                return (l1 - r1);
            }
            if (l1 == 0) {
                return (0);
            }
        } while (1);
}

int strncmp(const char *str1, const char *str2, size_t n) {
    const unsigned char * p1 = (unsigned char *) str1 - 1;
    const unsigned char * p2 = (unsigned char *) str2 - 1;
    unsigned long c1, c2;

    n++;

    while (--n) {
        if ((c1 = *++p1) != (c2 = *++p2)) {
            return(c1 - c2);
        }
        else if (!c1) {
            break;
        }
    }

    return 0;
}

char* strchr(const char *str, int chr) {
    const unsigned char* p = (unsigned char*) str - 1;
    unsigned long c = (chr & 0xff);
    unsigned long ch;

    while(ch = *++p) {
        if (ch == c) {
            return((char*)p);
        }
    }

    return(c ? 0 : (char*)p);
}

int strcoll(const char* str1, const char* str2) {
    char* key1;
    char* key2;
    int result;
    size_t len1 = (strlen(str1) + 1) * 3;
    size_t len2 = (strlen(str2) + 1) * 3;

    key1 = (char*)malloc(len1);
    key2 = (char*)malloc(len2);
    strxfrm(key1, str1, len1);
    strxfrm(key2, str2, len2);
    result = strcmp(key1, key2);
    free(key1);
    free(key2);
    return result;
}

size_t strxfrm(char* to, const char* from, size_t n) {
    int size;
    char* q;
    char* q2;
    size_t len;
    const unsigned char* src;
    char* out;
    char* second;
    char* third;
    struct __locale* loc;
    int start;
    size_t i;
    char* buf;
    char* p;
    size_t result;

    len = strlen(from);
    buf = (char*)malloc((strlen(from) + 1) * 3);
    src = (const unsigned char*)from;
    out = buf;
    loc = &_current_locale;
    start = loc->coll_cmpt_ptr->char_start;
    size = loc->coll_cmpt_ptr->char_coll_tab_size;
    second = (char*)malloc(len);
    third = (char*)malloc(len);

    for (p = second; p < second + len; p++) {
        *p = 0;
    }
    for (p = third; p < third + len; p++) {
        *p = 0;
    }

    q = second;
    q2 = third;
    for (i = 0; i < strlen(from); i++) {
        int c = *src++;
        if (c >= start && c <= start + size) {
            unsigned short weight = loc->coll_cmpt_ptr->char_coll_table_ptr[c - start];
            if (weight) {
                *out++ = (char)weight;
                if (weight & 0x0F00) {
                    *q++ = (weight & 0x0F00) >> 8;
                }
                if (weight & 0xF000) {
                    *q2++ = (weight & 0xF000) >> 12;
                }
            }
        }
    }

    if (loc->coll_cmpt_ptr->char_spec) {
        for (p = q - 1; p >= second; p--) {
            *out++ = *p;
        }
    } else {
        for (p = second; p < q; p++) {
            *out++ = *p;
        }
    }
    for (p = third; p < q2; p++) {
        *out++ = *p;
    }
    *out = 0;

    free(second);
    free(third);
    result = strlen(buf);
    if (to) {
        strncpy(to, buf, n);
    }
    free(buf);
    return result;
}

char* strrchr(const char *str, int chr) {
    const unsigned char* p = (unsigned char*) str - 1;
    const unsigned char* q = 0;
    unsigned long c = (chr & 0xff);
    unsigned long ch;

    while(ch = *++p) {
        if (ch == c)
            q = p;
    }

    if (q) {
        return((char*)q);
    }

    return(c ? 0 : (char*)p);
}

#define set_char_map(x, y)  x[(unsigned char)(y) >> 3] |= (unsigned char)(1 << ((y) & 7))
#define tst_char_map(x, y) (x[(unsigned char)(y) >> 3] & (unsigned char)(1 << ((y) & 7)))
typedef unsigned char char_map[32];

char* strtok_null = "";
char* strtok_ptr = "";

size_t strcspn(const char* str, const char* set)
{
    const unsigned char* pChar;
    int i;
    char_map map = { 0 };

    pChar = (unsigned char*)set - 1;

    while (i = *++pChar)
    {
        set_char_map(map, i);
    }

    pChar = (unsigned char*)str - 1;

    while (i = *++pChar)
    {
        if (tst_char_map(map, i))
        {
            break;
        }
    }

    return (pChar - (unsigned char*)str);
}

char* strtok(char* str, const char* delim)
{
    unsigned char delimiter_table[32] = { 0 };
    int ch;
    unsigned char* p;
    char* tokenStart;

    if (str != NULL)
    {
        strtok_ptr = str;
    }

    p = (unsigned char*)delim - 1;
    while ((ch = *++p) != '\0')
    {
        delimiter_table[(ch & 0xff) >> 3] |= (unsigned char)(1 << (ch & 7));
    }

    p = (unsigned char*)strtok_ptr - 1;
    while ((ch = *++p) != '\0')
    {
        if ((delimiter_table[(ch & 0xff) >> 3] & (unsigned char)(1 << (ch & 7))) == 0)
        {
            break;
        }
    }

    if (ch == '\0')
    {
        strtok_ptr = strtok_null;
        return NULL;
    }

    tokenStart = (char*)p;
    while ((ch = *++p) != '\0')
    {
        if ((delimiter_table[(ch & 0xff) >> 3] & (unsigned char)(1 << (ch & 7))) != 0)
        {
            break;
        }
    }

    if (ch == '\0')
    {
        strtok_ptr = strtok_null;
    }
    else
    {
        strtok_ptr = (char*)(p + 1);
        *p = '\0';
    }

    return tokenStart;
}

char* strstr(const char *str, const char *pat) {
    unsigned char* s1 = (unsigned char*)str - 1;
    unsigned char* p1 = (unsigned char*)pat - 1;
    unsigned long firstc, c1, c2;

    if ((pat == 0) || (!(firstc = *++p1))) {
        return ((char*)str);
    }

    while (c1 = *++s1) {
        if (c1 == firstc) {
            const unsigned char* s2 = s1 - 1;
            const unsigned char* p2 = p1 - 1;

            while ((c1 = *++s2) == (c2 = *++p2) && c1) {

            }

            if (!c2) {
                return ((char*)s1);
            }
        }
    }

    return 0;
}
