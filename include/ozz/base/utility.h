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

#ifndef OZZ_OZZ_BASE_UTILITY_H_
#define OZZ_OZZ_BASE_UTILITY_H_

// [junkyard] STL-free replacements for the few <utility>, <type_traits>,
// <limits> and <functional> facilities ozz relies on. Upstream code that used
// std::move/std::forward/std::swap/std::pair/std::numeric_limits/std::less is
// renamed to the ozz:: equivalents below, which keep the same semantics.

#include <float.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "ozz/base/platform.h"

namespace ozz {

// Type traits.
template <typename _Ty>
struct remove_reference {
  typedef _Ty type;
};
template <typename _Ty>
struct remove_reference<_Ty&> {
  typedef _Ty type;
};
template <typename _Ty>
struct remove_reference<_Ty&&> {
  typedef _Ty type;
};
template <typename _Ty>
using remove_reference_t = typename remove_reference<_Ty>::type;

template <typename _Ty>
struct remove_const {
  typedef _Ty type;
};
template <typename _Ty>
struct remove_const<const _Ty> {
  typedef _Ty type;
};

// Only usable in unevaluated contexts (decltype, sizeof...).
template <typename _Ty>
_Ty&& declval() noexcept;

// Compiler intrinsic, supported by msvc, clang and gcc.
template <typename _Ty>
struct is_trivially_copyable {
  static constexpr bool value = __is_trivially_copyable(_Ty);
};

template <typename _Ty>
struct is_trivially_destructible {
#if defined(_MSC_VER) || defined(__clang__)
  static constexpr bool value = __is_trivially_destructible(_Ty);
#else
  static constexpr bool value = __has_trivial_destructor(_Ty);
#endif
};

// Move and forward.
template <typename _Ty>
constexpr OZZ_INLINE remove_reference_t<_Ty>&& move(_Ty&& _t) noexcept {
  return static_cast<remove_reference_t<_Ty>&&>(_t);
}

template <typename _Ty>
constexpr OZZ_INLINE _Ty&& forward(remove_reference_t<_Ty>& _t) noexcept {
  return static_cast<_Ty&&>(_t);
}

template <typename _Ty>
constexpr OZZ_INLINE _Ty&& forward(remove_reference_t<_Ty>&& _t) noexcept {
  return static_cast<_Ty&&>(_t);
}

template <typename _Ty>
inline void swap(_Ty& _a, _Ty& _b) {
  _Ty tmp(ozz::move(_a));
  _a = ozz::move(_b);
  _b = ozz::move(tmp);
}

template <typename _Ty, size_t _N>
inline void swap(_Ty (&_a)[_N], _Ty (&_b)[_N]) {
  for (size_t i = 0; i < _N; ++i) {
    ozz::swap(_a[i], _b[i]);
  }
}

// min/max
template <typename _Ty>
constexpr const _Ty& min(const _Ty& _a, const _Ty& _b) {
  return (_b < _a) ? _b : _a;
}

template <typename _Ty>
constexpr const _Ty& max(const _Ty& _a, const _Ty& _b) {
  return (_a < _b) ? _b : _a;
}

// Function objects.
template <typename _Ty = void>
struct less {
  constexpr bool operator()(const _Ty& _a, const _Ty& _b) const {
    return _a < _b;
  }
};
template <>
struct less<void> {
  template <typename _Ta, typename _Tb>
  constexpr bool operator()(const _Ta& _a, const _Tb& _b) const {
    return _a < _b;
  }
};

template <typename _Ty = void>
struct equal_to {
  constexpr bool operator()(const _Ty& _a, const _Ty& _b) const {
    return _a == _b;
  }
};
template <>
struct equal_to<void> {
  template <typename _Ta, typename _Tb>
  constexpr bool operator()(const _Ta& _a, const _Tb& _b) const {
    return _a == _b;
  }
};

// pair
template <typename _T1, typename _T2>
struct pair {
  typedef _T1 first_type;
  typedef _T2 second_type;

  constexpr pair() : first(), second() {}
  constexpr pair(const _T1& _a, const _T2& _b) : first(_a), second(_b) {}
  template <typename _U1, typename _U2>
  constexpr pair(_U1&& _a, _U2&& _b)
      : first(ozz::forward<_U1>(_a)), second(ozz::forward<_U2>(_b)) {}
  template <typename _U1, typename _U2>
  constexpr pair(const pair<_U1, _U2>& _p) : first(_p.first), second(_p.second) {}
  pair(const pair&) = default;
  pair(pair&&) = default;
  pair& operator=(const pair&) = default;
  pair& operator=(pair&&) = default;

  _T1 first;
  _T2 second;
};

template <typename _T1, typename _T2>
constexpr pair<remove_reference_t<_T1>, remove_reference_t<_T2>> make_pair(
    _T1&& _a, _T2&& _b) {
  return pair<remove_reference_t<_T1>, remove_reference_t<_T2>>(
      ozz::forward<_T1>(_a), ozz::forward<_T2>(_b));
}

template <typename _T1, typename _T2>
constexpr bool operator==(const pair<_T1, _T2>& _a, const pair<_T1, _T2>& _b) {
  return _a.first == _b.first && _a.second == _b.second;
}
template <typename _T1, typename _T2>
constexpr bool operator!=(const pair<_T1, _T2>& _a, const pair<_T1, _T2>& _b) {
  return !(_a == _b);
}
template <typename _T1, typename _T2>
constexpr bool operator<(const pair<_T1, _T2>& _a, const pair<_T1, _T2>& _b) {
  return _a.first < _b.first ||
         (!(_b.first < _a.first) && _a.second < _b.second);
}

// numeric_limits: only the members used by ozz are implemented.
template <typename _Ty>
struct numeric_limits;

#define OZZ_NUMERIC_LIMITS_INT(_type, _min, _max)                 \
  template <>                                                     \
  struct numeric_limits<_type> {                                  \
    static constexpr bool is_specialized = true;                  \
    static constexpr _type min() noexcept { return _min; }        \
    static constexpr _type lowest() noexcept { return _min; }     \
    static constexpr _type max() noexcept { return _max; }        \
  };

OZZ_NUMERIC_LIMITS_INT(bool, false, true)
OZZ_NUMERIC_LIMITS_INT(char, CHAR_MIN, CHAR_MAX)
OZZ_NUMERIC_LIMITS_INT(signed char, SCHAR_MIN, SCHAR_MAX)
OZZ_NUMERIC_LIMITS_INT(unsigned char, 0, UCHAR_MAX)
OZZ_NUMERIC_LIMITS_INT(short, SHRT_MIN, SHRT_MAX)
OZZ_NUMERIC_LIMITS_INT(unsigned short, 0, USHRT_MAX)
OZZ_NUMERIC_LIMITS_INT(int, INT_MIN, INT_MAX)
OZZ_NUMERIC_LIMITS_INT(unsigned int, 0, UINT_MAX)
OZZ_NUMERIC_LIMITS_INT(long, LONG_MIN, LONG_MAX)
OZZ_NUMERIC_LIMITS_INT(unsigned long, 0, ULONG_MAX)
OZZ_NUMERIC_LIMITS_INT(long long, LLONG_MIN, LLONG_MAX)
OZZ_NUMERIC_LIMITS_INT(unsigned long long, 0, ULLONG_MAX)
#undef OZZ_NUMERIC_LIMITS_INT

// Warning, as for std::numeric_limits, min() is the smallest positive
// normalized value for floating point types. Use lowest() for -max().
template <>
struct numeric_limits<float> {
  static constexpr bool is_specialized = true;
  static constexpr float min() noexcept { return FLT_MIN; }
  static constexpr float lowest() noexcept { return -FLT_MAX; }
  static constexpr float max() noexcept { return FLT_MAX; }
  static constexpr float epsilon() noexcept { return FLT_EPSILON; }
  static constexpr float infinity() noexcept { return __builtin_huge_valf(); }
  static constexpr float quiet_NaN() noexcept { return __builtin_nanf("0"); }
};

template <>
struct numeric_limits<double> {
  static constexpr bool is_specialized = true;
  static constexpr double min() noexcept { return DBL_MIN; }
  static constexpr double lowest() noexcept { return -DBL_MAX; }
  static constexpr double max() noexcept { return DBL_MAX; }
  static constexpr double epsilon() noexcept { return DBL_EPSILON; }
  static constexpr double infinity() noexcept { return __builtin_huge_val(); }
  static constexpr double quiet_NaN() noexcept { return __builtin_nan("0"); }
};

template <typename _Ty>
struct numeric_limits<const _Ty> : numeric_limits<_Ty> {};

}  // namespace ozz
#endif  // OZZ_OZZ_BASE_UTILITY_H_
