#include <internal/fdlibm_public.h>

#pragma exceptions on

// frsp before the call: the argument is rounded to float first (a plain `float x` gives no frsp; a K&R-style
// `float x` parameter, promoted to double, does)
float floorf(double x) {
    return floor((float) x);
}
