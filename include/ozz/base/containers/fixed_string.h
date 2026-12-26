//----------------------------------------------------------------------------//
//                                                                            //
// ozz-animation is hosted at http://github.com/guillaumeblanc/ozz-animation  //
// and distributed under the MIT License (MIT).                               //
//                                                                            //
// Copyright (c) Guillaume Blanc                                              //
//                                                                            //
// Permission is hereby granted, free of charge, to any person obtaining a    //
// copy of this software and associated documentation files (the "Software"), //
// to deal in the Software without restriction, including without limitation //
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

#ifndef OZZ_OZZ_BASE_CONTAINERS_FIXED_STRING_H_
#define OZZ_OZZ_BASE_CONTAINERS_FIXED_STRING_H_

// [junkyard] Fixed capacity string, no allocation. Wraps Junkyard String<N>
// with a std::string like interface, so that ozz code using names (joints,
// animations, tracks) is unchanged.
//
// Truncation: a string that doesn't fit is truncated to capacity(). Debug
// builds (CONFIG_ENABLE_ASSERT) assert on any truncation, because names are
// used as lookup keys (joint search, importer joint/track matching) and two
// truncated names could silently collide.

#include "Core/StringUtil.h"
#include "ozz/base/platform.h"
#include "ozz/base/utility.h"

// Capacity of names (joints, animations, tracks) in bytes, including the null
// terminating character, so names are at most OZZ_MAX_NAME_LENGTH - 1 chars.
// Override it for the whole build (it changes RawSkeleton/RawAnimation/RawTrack
// layout).
#ifndef OZZ_MAX_NAME_LENGTH
#define OZZ_MAX_NAME_LENGTH 64
#endif  // OZZ_MAX_NAME_LENGTH

namespace ozz {

// _N is the capacity in bytes, including the null terminating character.
template <size_t _N>
class fixed_string {
  static_assert(_N > 1 && _N <= 0xffffffffu, "Invalid fixed_string capacity");

 public:
  typedef char value_type;
  typedef size_t size_type;
  typedef char* iterator;
  typedef const char* const_iterator;

  static constexpr size_t kCapacity = _N;
  static constexpr size_t npos = static_cast<size_t>(-1);

  fixed_string() = default;
  fixed_string(const fixed_string&) = default;
  fixed_string& operator=(const fixed_string&) = default;

  fixed_string(const char* _str) { assign(_str); }
  fixed_string(const char* _str, size_t _count) { assign(_str, _count); }

  // Constructs from any string type implementing c_str() and size(), like
  // ozz::string or std::string (used by offline tools).
  template <typename _Str,
            typename = decltype(ozz::declval<const _Str&>().c_str()),
            typename = decltype(ozz::declval<const _Str&>().size())>
  fixed_string(const _Str& _str) {
    assign(_str.c_str(), _str.size());
  }

  fixed_string& operator=(const char* _str) { return assign(_str); }

  template <typename _Str,
            typename = decltype(ozz::declval<const _Str&>().c_str()),
            typename = decltype(ozz::declval<const _Str&>().size())>
  fixed_string& operator=(const _Str& _str) {
    return assign(_str.c_str(), _str.size());
  }

  fixed_string& assign(const char* _str) {
    return assign(_str, _str ? Str::Len(_str) : 0);
  }

  // Copies at most _count chars, stopping at a null character.
  fixed_string& assign(const char* _str, size_t _count) {
    clear();
    return append(_str, _count);
  }

  fixed_string& append(const char* _str) {
    return append(_str, _str ? Str::Len(_str) : 0);
  }

  fixed_string& append(const char* _str, size_t _count) {
    if (_str && _count) {
      const size_t available = capacity() - size();
      OZZ_ASSERT(_count <= available &&
                 "fixed_string truncated, increase its capacity "
                 "(OZZ_MAX_NAME_LENGTH for names)");
      const size_t count = _count < available ? _count : available;
      if (count) {
        str_.Append(_str, static_cast<uint32>(count));
      }
    }
    return *this;
  }

  fixed_string& operator+=(const char* _str) { return append(_str); }
  fixed_string& operator+=(char _c) { return append(&_c, 1); }
  template <typename _Str,
            typename = decltype(ozz::declval<const _Str&>().c_str()),
            typename = decltype(ozz::declval<const _Str&>().size())>
  fixed_string& operator+=(const _Str& _str) {
    return append(_str.c_str(), _str.size());
  }
  void push_back(char _c) { append(&_c, 1); }

  void clear() { str_ = ""; }

  const char* c_str() const { return str_.CStr(); }
  const char* data() const { return str_.CStr(); }
  char* data() { return str_.Ptr(); }

  size_t size() const { return str_.Length(); }
  size_t length() const { return str_.Length(); }
  bool empty() const { return str_.IsEmpty(); }

  // Maximum number of chars, excluding null terminating character.
  static constexpr size_t capacity() { return _N - 1; }
  static constexpr size_t max_size() { return _N - 1; }

  char operator[](size_t _i) const {
    OZZ_ASSERT(_i <= size());  // Null terminating char is accessible.
    return c_str()[_i];
  }
  char& operator[](size_t _i) {
    OZZ_ASSERT(_i < size());
    return data()[_i];
  }

  const char* begin() const { return c_str(); }
  const char* end() const { return c_str() + size(); }

  int compare(const char* _str) const { return Str::Compare(c_str(), _str); }
  template <size_t _M>
  int compare(const fixed_string<_M>& _str) const {
    return Str::Compare(c_str(), _str.c_str());
  }

  // Wrapped Junkyard string.
  const String<static_cast<uint32>(_N)>& junkyard() const { return str_; }

 private:
  String<static_cast<uint32>(_N)> str_;
};

template <size_t _N, size_t _M>
inline bool operator==(const fixed_string<_N>& _a, const fixed_string<_M>& _b) {
  return _a.size() == _b.size() && _a.compare(_b) == 0;
}
template <size_t _N, size_t _M>
inline bool operator!=(const fixed_string<_N>& _a, const fixed_string<_M>& _b) {
  return !(_a == _b);
}
template <size_t _N, size_t _M>
inline bool operator<(const fixed_string<_N>& _a, const fixed_string<_M>& _b) {
  return _a.compare(_b) < 0;
}
template <size_t _N>
inline bool operator==(const fixed_string<_N>& _a, const char* _b) {
  return _a.compare(_b) == 0;
}
template <size_t _N>
inline bool operator==(const char* _a, const fixed_string<_N>& _b) {
  return _b.compare(_a) == 0;
}
template <size_t _N>
inline bool operator!=(const fixed_string<_N>& _a, const char* _b) {
  return !(_a == _b);
}
template <size_t _N>
inline bool operator!=(const char* _a, const fixed_string<_N>& _b) {
  return !(_a == _b);
}

// String type used for names: joints, animations and tracks.
typedef fixed_string<OZZ_MAX_NAME_LENGTH> name_string;

}  // namespace ozz
#endif  // OZZ_OZZ_BASE_CONTAINERS_FIXED_STRING_H_
