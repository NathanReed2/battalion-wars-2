// MSL's <math.h> functions as the game calls them; the game build cannot include MSL's headers.
// (script_calls.h declares the rest: the Lua code has its own sin / cos / tan / sqrt.)
#ifndef GAME_MSL_MATH_CALLS_H
#define GAME_MSL_MATH_CALLS_H

extern "C" {
double acos(double);
double atan2(double y, double x);
double sin(double);
double cos(double);
double fmod(double x, double y);
double tan(double);
double atan(double);
double asin(double);
double ceil(double);
double sqrt(double);
double floor(double);
double __fabs(double value);                    // what fabs() maps to
}

#endif
