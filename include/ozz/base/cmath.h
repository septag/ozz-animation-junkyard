//----------------------------------------------------------------------------//
//                                                                            //
// ozz-animation is hosted at http://github.com/guillaumeblanc/ozz-animation  //
// and distributed under the MIT License (MIT).                               //
//                                                                            //
// Copyright (c) Guillaume Blanc                                              //
//                                                                            //
// Permission is hereby granted, free of charge, to any person obtaining a    //
// copy of this software and associated documentation files (the "Software"), //
// to deal in the Software without restriction, including without limitation  //
// the rights to use, copy, modify, merge, publish, distribute, sublicense,   //
// and/or sell copies of the Software, and to permit persons to whom the      //
// Software is furnished to do so, subject to the following conditions:       //
//                                                                            //
// The above copyright notice and this permission notice shall be included in //
// all copies or substantial portions of the Software.                        //
//                                                                            //
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR //
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,   //
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL    //
// THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER //
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING    //
// FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER        //
// DEALINGS IN THE SOFTWARE.                                                  //
//                                                                            //
//----------------------------------------------------------------------------//


#ifndef OZZ_OZZ_BASE_CMATH_H_
#define OZZ_OZZ_BASE_CMATH_H_

// [junkyard] STL-free replacement for <cmath> std:: overloads. Upstream ozz
// calls std::sqrt, std::abs... which are overloaded on float. C <math.h>
// functions aren't overloaded in every C++ runtime (ie: msvc), so float
// arguments would be silently promoted to double. These wrappers keep the
// exact same overload semantics as std ones, and forward to C runtime
// functions (results are bitwise identical to upstream ozz).

#include <math.h>

#include "ozz/base/platform.h"

// Note: log/exp aren't wrapped, as ozz::log is a namespace.

namespace ozz {

#define OZZ_CMATH_UNARY(_name)                                         \
  OZZ_INLINE float _name(float _x) { return ::_name##f(_x); }          \
  OZZ_INLINE double _name(double _x) { return ::_name(_x); }

OZZ_CMATH_UNARY(sqrt)
OZZ_CMATH_UNARY(cos)
OZZ_CMATH_UNARY(sin)
OZZ_CMATH_UNARY(tan)
OZZ_CMATH_UNARY(acos)
OZZ_CMATH_UNARY(asin)
OZZ_CMATH_UNARY(atan)
OZZ_CMATH_UNARY(floor)
OZZ_CMATH_UNARY(ceil)
OZZ_CMATH_UNARY(round)
OZZ_CMATH_UNARY(trunc)
OZZ_CMATH_UNARY(fabs)
OZZ_CMATH_UNARY(log10)
#undef OZZ_CMATH_UNARY

OZZ_INLINE float abs(float _x) { return ::fabsf(_x); }
OZZ_INLINE double abs(double _x) { return ::fabs(_x); }
// [junkyard] Integer abs implemented inline, so <stdlib.h> isn't needed.
OZZ_INLINE int abs(int _x) { return _x < 0 ? -_x : _x; }
OZZ_INLINE long abs(long _x) { return _x < 0 ? -_x : _x; }
OZZ_INLINE long long abs(long long _x) { return _x < 0 ? -_x : _x; }

OZZ_INLINE float atan2(float _y, float _x) { return ::atan2f(_y, _x); }
OZZ_INLINE double atan2(double _y, double _x) { return ::atan2(_y, _x); }
OZZ_INLINE float fmod(float _x, float _y) { return ::fmodf(_x, _y); }
OZZ_INLINE double fmod(double _x, double _y) { return ::fmod(_x, _y); }
OZZ_INLINE float pow(float _x, float _y) { return ::powf(_x, _y); }
OZZ_INLINE double pow(double _x, double _y) { return ::pow(_x, _y); }
OZZ_INLINE float copysign(float _x, float _y) { return ::copysignf(_x, _y); }
OZZ_INLINE double copysign(double _x, double _y) { return ::copysign(_x, _y); }
OZZ_INLINE float frexp(float _x, int* _exp) { return ::frexpf(_x, _exp); }
OZZ_INLINE double frexp(double _x, int* _exp) { return ::frexp(_x, _exp); }
OZZ_INLINE float modf(float _x, float* _i) { return ::modff(_x, _i); }
OZZ_INLINE double modf(double _x, double* _i) { return ::modf(_x, _i); }

OZZ_INLINE bool isnan(float _x) { return _x != _x; }
OZZ_INLINE bool isnan(double _x) { return _x != _x; }
}  // namespace ozz
#endif  // OZZ_OZZ_BASE_CMATH_H_
