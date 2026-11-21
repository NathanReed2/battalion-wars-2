#line 1
/**
 * Keywords for C++ features the compiler predates
 */

#ifndef LANG_H
#define LANG_H

#if __cplusplus < 201103L
#define noexcept throw()
#define override
#endif

#endif
