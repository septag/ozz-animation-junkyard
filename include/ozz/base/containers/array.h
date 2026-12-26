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


#ifndef OZZ_OZZ_BASE_CONTAINERS_ARRAY_H_
#define OZZ_OZZ_BASE_CONTAINERS_ARRAY_H_

// [junkyard] STL-free replacement for std::array. It's an aggregate, so it
// supports brace initialization ozz::array<int, 3> a = {1, 2, 3};
// Zero sized arrays aren't supported.

#include "ozz/base/platform.h"

namespace ozz {
template <class _Ty, size_t _N>
struct array {
  static_assert(_N > 0, "Zero sized ozz::array aren't supported.");

  typedef _Ty value_type;
  typedef size_t size_type;
  typedef _Ty& reference;
  typedef const _Ty& const_reference;
  typedef _Ty* iterator;
  typedef const _Ty* const_iterator;

  _Ty& operator[](size_t _i) {
    OZZ_ASSERT(_i < _N && "Index out of range");
    return elems_[_i];
  }
  const _Ty& operator[](size_t _i) const {
    OZZ_ASSERT(_i < _N && "Index out of range");
    return elems_[_i];
  }
  _Ty& at(size_t _i) {
    ASSERT_ALWAYS(_i < _N, "ozz::array::at index out of range");
    return elems_[_i];
  }
  const _Ty& at(size_t _i) const {
    ASSERT_ALWAYS(_i < _N, "ozz::array::at index out of range");
    return elems_[_i];
  }

  _Ty& front() { return elems_[0]; }
  const _Ty& front() const { return elems_[0]; }
  _Ty& back() { return elems_[_N - 1]; }
  const _Ty& back() const { return elems_[_N - 1]; }

  _Ty* data() noexcept { return elems_; }
  const _Ty* data() const noexcept { return elems_; }

  iterator begin() noexcept { return elems_; }
  const_iterator begin() const noexcept { return elems_; }
  iterator end() noexcept { return elems_ + _N; }
  const_iterator end() const noexcept { return elems_ + _N; }

  static constexpr size_t size() noexcept { return _N; }
  static constexpr bool empty() noexcept { return false; }

  void fill(const _Ty& _value) {
    for (size_t i = 0; i < _N; ++i) {
      elems_[i] = _value;
    }
  }

  // Public to remain an aggregate.
  _Ty elems_[_N];
};

template <class _Ty, size_t _N>
inline bool operator==(const array<_Ty, _N>& _a, const array<_Ty, _N>& _b) {
  for (size_t i = 0; i < _N; ++i) {
    if (!(_a.elems_[i] == _b.elems_[i])) {
      return false;
    }
  }
  return true;
}

template <class _Ty, size_t _N>
inline bool operator!=(const array<_Ty, _N>& _a, const array<_Ty, _N>& _b) {
  return !(_a == _b);
}

// Extends std::array with two functions that gives access to the begin and the
// end of its array of elements.

// Returns the mutable begin of the array of elements, or nullptr if
// array's empty.
template <class _Ty, size_t _N>
inline _Ty* array_begin(array<_Ty, _N>& _array) {
  return _array.data();
}

// Returns the non-mutable begin of the array of elements, or nullptr if
// array's empty.
template <class _Ty, size_t _N>
inline const _Ty* array_begin(const array<_Ty, _N>& _array) {
  return _array.data();
}

// Returns the mutable end of the array of elements, or nullptr if
// array's empty. Array end is one element past the last element of the
// array, it cannot be dereferenced.
template <class _Ty, size_t _N>
inline _Ty* array_end(array<_Ty, _N>& _array) {
  return _array.data() + _N;
}

// Returns the non-mutable end of the array of elements, or nullptr if
// array's empty. Array end is one element past the last element of the
// array, it cannot be dereferenced.
template <class _Ty, size_t _N>
inline const _Ty* array_end(const array<_Ty, _N>& _array) {
  return _array.data() + _N;
}
}  // namespace ozz
#endif  // OZZ_OZZ_BASE_CONTAINERS_ARRAY_H_
