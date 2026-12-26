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

#ifndef OZZ_OZZ_BASE_ALGORITHM_H_
#define OZZ_OZZ_BASE_ALGORITHM_H_

// [junkyard] STL-free replacements for the <algorithm>/<numeric> functions
// used by ozz. They are written for random access iterators (ozz containers
// iterators are raw pointers), with the same semantics as their std
// counterparts.
// ozz::sort relies on Junkyard BlitSort for trivially copyable types (stable
// sort, uses a 512 elements swap buffer on the stack). Other types fall back to
// a heap sort.

#include "Core/BlitSort.h"
#include "ozz/base/utility.h"

namespace ozz {

template <typename _It, typename _Ty>
inline void fill(_It _first, _It _last, const _Ty& _value) {
  for (; _first != _last; ++_first) {
    *_first = _value;
  }
}

template <typename _It, typename _Size, typename _Ty>
inline _It fill_n(_It _first, _Size _count, const _Ty& _value) {
  for (_Size i = 0; i < _count; ++i, ++_first) {
    *_first = _value;
  }
  return _first;
}

template <typename _InIt, typename _OutIt>
inline _OutIt copy(_InIt _first, _InIt _last, _OutIt _dest) {
  for (; _first != _last; ++_first, ++_dest) {
    *_dest = *_first;
  }
  return _dest;
}

template <typename _It, typename _Fn>
inline _Fn for_each(_It _first, _It _last, _Fn _fn) {
  for (; _first != _last; ++_first) {
    _fn(*_first);
  }
  return _fn;
}

template <typename _InIt, typename _OutIt, typename _Fn>
inline _OutIt transform(_InIt _first, _InIt _last, _OutIt _dest, _Fn _fn) {
  for (; _first != _last; ++_first, ++_dest) {
    *_dest = _fn(*_first);
  }
  return _dest;
}

template <typename _It, typename _Ty>
inline void iota(_It _first, _It _last, _Ty _value) {
  for (; _first != _last; ++_first, ++_value) {
    *_first = _value;
  }
}

template <typename _It, typename _Ty>
inline _It find(_It _first, _It _last, const _Ty& _value) {
  for (; _first != _last; ++_first) {
    if (*_first == _value) {
      break;
    }
  }
  return _first;
}

template <typename _It, typename _Pred>
inline _It find_if(_It _first, _It _last, _Pred _pred) {
  for (; _first != _last; ++_first) {
    if (_pred(*_first)) {
      break;
    }
  }
  return _first;
}

template <typename _It, typename _Ty>
inline ptrdiff_t count(_It _first, _It _last, const _Ty& _value) {
  ptrdiff_t n = 0;
  for (; _first != _last; ++_first) {
    n += (*_first == _value) ? 1 : 0;
  }
  return n;
}

template <typename _It, typename _Pred>
inline ptrdiff_t count_if(_It _first, _It _last, _Pred _pred) {
  ptrdiff_t n = 0;
  for (; _first != _last; ++_first) {
    n += _pred(*_first) ? 1 : 0;
  }
  return n;
}

template <typename _It, typename _Ty>
inline _It remove(_It _first, _It _last, const _Ty& _value) {
  _first = ozz::find(_first, _last, _value);
  if (_first != _last) {
    for (_It it = _first; ++it != _last;) {
      if (!(*it == _value)) {
        *_first = ozz::move(*it);
        ++_first;
      }
    }
  }
  return _first;
}

template <typename _It, typename _Pred>
inline _It remove_if(_It _first, _It _last, _Pred _pred) {
  _first = ozz::find_if(_first, _last, _pred);
  if (_first != _last) {
    for (_It it = _first; ++it != _last;) {
      if (!_pred(*it)) {
        *_first = ozz::move(*it);
        ++_first;
      }
    }
  }
  return _first;
}

template <typename _It, typename _Pred>
inline _It unique(_It _first, _It _last, _Pred _pred) {
  if (_first == _last) {
    return _last;
  }
  _It result = _first;
  while (++_first != _last) {
    if (!_pred(*result, *_first) && ++result != _first) {
      *result = ozz::move(*_first);
    }
  }
  return ++result;
}

template <typename _It>
inline _It unique(_It _first, _It _last) {
  return ozz::unique(_first, _last, ozz::equal_to<>());
}

template <typename _It>
inline void reverse(_It _first, _It _last) {
  while (_first != _last && _first != --_last) {
    ozz::swap(*_first, *_last);
    ++_first;
  }
}

template <typename _It, typename _Pred>
inline _It max_element(_It _first, _It _last, _Pred _pred) {
  if (_first == _last) {
    return _last;
  }
  _It largest = _first;
  while (++_first != _last) {
    if (_pred(*largest, *_first)) {
      largest = _first;
    }
  }
  return largest;
}

template <typename _It>
inline _It max_element(_It _first, _It _last) {
  return ozz::max_element(_first, _last, ozz::less<>());
}

template <typename _It, typename _Pred>
inline _It min_element(_It _first, _It _last, _Pred _pred) {
  if (_first == _last) {
    return _last;
  }
  _It smallest = _first;
  while (++_first != _last) {
    if (_pred(*_first, *smallest)) {
      smallest = _first;
    }
  }
  return smallest;
}

template <typename _It>
inline _It min_element(_It _first, _It _last) {
  return ozz::min_element(_first, _last, ozz::less<>());
}

template <typename _It, typename _Pred>
inline bool is_sorted(_It _first, _It _last, _Pred _pred) {
  if (_first != _last) {
    for (_It next = _first; ++next != _last; ++_first) {
      if (_pred(*next, *_first)) {
        return false;
      }
    }
  }
  return true;
}

template <typename _It>
inline bool is_sorted(_It _first, _It _last) {
  return ozz::is_sorted(_first, _last, ozz::less<>());
}

template <typename _It1, typename _It2>
inline bool equal(_It1 _first1, _It1 _last1, _It2 _first2) {
  for (; _first1 != _last1; ++_first1, ++_first2) {
    if (!(*_first1 == *_first2)) {
      return false;
    }
  }
  return true;
}

// Binary search, requires random access iterators.
template <typename _It, typename _Ty, typename _Pred>
inline _It lower_bound(_It _first, _It _last, const _Ty& _value,
                       _Pred _pred) {
  ptrdiff_t count = _last - _first;
  while (count > 0) {
    const ptrdiff_t step = count / 2;
    _It it = _first + step;
    if (_pred(*it, _value)) {
      _first = ++it;
      count -= step + 1;
    } else {
      count = step;
    }
  }
  return _first;
}

template <typename _It, typename _Ty>
inline _It lower_bound(_It _first, _It _last, const _Ty& _value) {
  return ozz::lower_bound(_first, _last, _value, ozz::less<>());
}

template <typename _It, typename _Ty, typename _Pred>
inline _It upper_bound(_It _first, _It _last, const _Ty& _value,
                       _Pred _pred) {
  ptrdiff_t count = _last - _first;
  while (count > 0) {
    const ptrdiff_t step = count / 2;
    _It it = _first + step;
    if (!_pred(_value, *it)) {
      _first = ++it;
      count -= step + 1;
    } else {
      count = step;
    }
  }
  return _first;
}

template <typename _It, typename _Ty>
inline _It upper_bound(_It _first, _It _last, const _Ty& _value) {
  return ozz::upper_bound(_first, _last, _value, ozz::less<>());
}

namespace internal {
template <typename _Ty, typename _Pred>
inline void SiftDown(_Ty* _array, ptrdiff_t _root, ptrdiff_t _count,
                     _Pred& _pred) {
  for (;;) {
    ptrdiff_t child = 2 * _root + 1;
    if (child >= _count) {
      break;
    }
    if (child + 1 < _count && _pred(_array[child], _array[child + 1])) {
      ++child;
    }
    if (!_pred(_array[_root], _array[child])) {
      break;
    }
    ozz::swap(_array[_root], _array[child]);
    _root = child;
  }
}

template <typename _Ty, typename _Pred>
inline void HeapSort(_Ty* _array, ptrdiff_t _count, _Pred& _pred) {
  for (ptrdiff_t i = _count / 2; i-- > 0;) {
    SiftDown(_array, i, _count, _pred);
  }
  for (ptrdiff_t end = _count - 1; end > 0; --end) {
    ozz::swap(_array[0], _array[end]);
    SiftDown(_array, 0, end, _pred);
  }
}
}  // namespace internal

// Sorts [_first, _last[ according to _pred (a strict weak ordering "less").
// Requires random access iterators.
template <typename _It, typename _Pred>
inline void sort(_It _first, _It _last, _Pred _pred) {
  const ptrdiff_t count = _last - _first;
  if (count < 2) {
    return;
  }
  auto* array = &*_first;
  typedef remove_reference_t<decltype(*array)> value_type;
  if constexpr (is_trivially_copyable<value_type>::value) {
    // BlitSort expects a 3-way comparison but only ever tests "<= 0" and
    // "> 0", so "a > b" is enough.
    BlitSort(array, static_cast<size_t>(count),
             [&_pred](const value_type& _a, const value_type& _b) -> int {
               return _pred(_b, _a) ? 1 : 0;
             });
  } else {
    internal::HeapSort(array, count, _pred);
  }
}

template <typename _It>
inline void sort(_It _first, _It _last) {
  ozz::sort(_first, _last, ozz::less<>());
}

// Stable sort. BlitSort is stable, so this is only valid for trivially
// copyable types.
template <typename _It, typename _Pred>
inline void stable_sort(_It _first, _It _last, _Pred _pred) {
  const ptrdiff_t count = _last - _first;
  if (count < 2) {
    return;
  }
  auto* array = &*_first;
  typedef remove_reference_t<decltype(*array)> value_type;
  static_assert(is_trivially_copyable<value_type>::value,
                "ozz::stable_sort only supports trivially copyable types.");
  BlitSort(array, static_cast<size_t>(count),
           [&_pred](const value_type& _a, const value_type& _b) -> int {
             return _pred(_b, _a) ? 1 : 0;
           });
}

template <typename _It>
inline void stable_sort(_It _first, _It _last) {
  ozz::stable_sort(_first, _last, ozz::less<>());
}

// Merges two consecutive sorted ranges [_first, _middle[ and [_middle, _last[
// in place. Implemented with rotations, so it doesn't allocate. Stable.
template <typename _It, typename _Pred>
inline void inplace_merge(_It _first, _It _middle, _It _last, _Pred _pred) {
  // Insertion of each element of the second range in the first one. Ranges
  // merged by ozz are small (or the right one is), which suits this approach.
  for (; _middle != _last; ++_middle) {
    _It pos = ozz::upper_bound(_first, _middle, *_middle, _pred);
    if (pos != _middle) {
      auto tmp = ozz::move(*_middle);
      for (_It it = _middle; it != pos; --it) {
        *it = ozz::move(*(it - 1));
      }
      *pos = ozz::move(tmp);
    }
    _first = pos + 1;
  }
}

template <typename _It>
inline void inplace_merge(_It _first, _It _middle, _It _last) {
  ozz::inplace_merge(_first, _middle, _last, ozz::less<>());
}
}  // namespace ozz
#endif  // OZZ_OZZ_BASE_ALGORITHM_H_
