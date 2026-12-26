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


#ifndef OZZ_OZZ_BASE_CONTAINERS_MAP_H_
#define OZZ_OZZ_BASE_CONTAINERS_MAP_H_

// [junkyard] STL-free replacement for std::map, implemented as a sorted
// vector of key/value pairs (flat map), with the subset of the API used by ozz.
// Differences with std::map to be aware of:
// - Insertion/erasure invalidates iterators, pointers and references to
//   elements (std::map never does).
// - Insertion/erasure is O(n), lookup is O(log(n)).
// - value_type is pair<_Key, _Ty> (key isn't const).
// - No multimap.

#include "Core/StringUtil.h"  // [junkyard] Str::Compare instead of libc.

#include "ozz/base/algorithm.h"
#include "ozz/base/containers/vector.h"
#include "ozz/base/utility.h"

namespace ozz {

template <class _Key, class _Ty, class _Pred = ozz::less<_Key>>
class map {
 public:
  typedef _Key key_type;
  typedef _Ty mapped_type;
  typedef ozz::pair<_Key, _Ty> value_type;
  typedef _Pred key_compare;
  typedef size_t size_type;
  typedef ozz::vector<value_type> container_type;
  typedef typename container_type::iterator iterator;
  typedef typename container_type::const_iterator const_iterator;

  map() = default;

  // Iterators.
  iterator begin() { return values_.begin(); }
  const_iterator begin() const { return values_.begin(); }
  iterator end() { return values_.end(); }
  const_iterator end() const { return values_.end(); }

  // Capacity.
  bool empty() const { return values_.empty(); }
  size_type size() const { return values_.size(); }
  void clear() { values_.clear(); }
  void reserve(size_type _capacity) { values_.reserve(_capacity); }

  // Lookup.
  iterator lower_bound(const _Key& _key) {
    return ozz::lower_bound(values_.begin(), values_.end(), _key, KeyLess());
  }
  const_iterator lower_bound(const _Key& _key) const {
    return ozz::lower_bound(values_.begin(), values_.end(), _key, KeyLess());
  }

  iterator find(const _Key& _key) {
    iterator it = lower_bound(_key);
    return (it != end() && !pred_(_key, it->first)) ? it : end();
  }
  const_iterator find(const _Key& _key) const {
    const_iterator it = lower_bound(_key);
    return (it != end() && !pred_(_key, it->first)) ? it : end();
  }

  size_type count(const _Key& _key) const { return find(_key) != end(); }
  bool contains(const _Key& _key) const { return find(_key) != end(); }

  _Ty& at(const _Key& _key) {
    iterator it = find(_key);
    ASSERT_ALWAYS(it != end(), "ozz::map::at key not found");
    return it->second;
  }
  const _Ty& at(const _Key& _key) const {
    const_iterator it = find(_key);
    ASSERT_ALWAYS(it != end(), "ozz::map::at key not found");
    return it->second;
  }

  // Modifiers.
  ozz::pair<iterator, bool> insert(const value_type& _value) {
    iterator it = lower_bound(_value.first);
    if (it != end() && !pred_(_value.first, it->first)) {
      return ozz::pair<iterator, bool>(it, false);
    }
    return ozz::pair<iterator, bool>(values_.insert(it, _value), true);
  }

  ozz::pair<iterator, bool> insert(value_type&& _value) {
    iterator it = lower_bound(_value.first);
    if (it != end() && !pred_(_value.first, it->first)) {
      return ozz::pair<iterator, bool>(it, false);
    }
    return ozz::pair<iterator, bool>(values_.insert(it, ozz::move(_value)),
                                     true);
  }

  template <typename... _Args>
  ozz::pair<iterator, bool> emplace(_Args&&... _args) {
    return insert(value_type(ozz::forward<_Args>(_args)...));
  }

  _Ty& operator[](const _Key& _key) {
    iterator it = lower_bound(_key);
    if (it == end() || pred_(_key, it->first)) {
      it = values_.insert(it, value_type(_key, _Ty()));
    }
    return it->second;
  }

  iterator erase(const_iterator _it) { return values_.erase(_it); }

  size_type erase(const _Key& _key) {
    iterator it = find(_key);
    if (it == end()) {
      return 0;
    }
    values_.erase(it);
    return 1;
  }

  void swap(map& _other) { values_.swap(_other.values_); }

 private:
  struct KeyLess {
    bool operator()(const value_type& _a, const _Key& _b) const {
      return _Pred()(_a.first, _b);
    }
  };

  container_type values_;
  _Pred pred_;
};

// Implements a string comparator that can be used by std algorithm like maps.
struct str_less {
  bool operator()(const char* const& _left, const char* const& _right) const {
    return Str::Compare(_left, _right) < 0;
  }
};

// Specializes std::map to use c-string as a key.
template <class _Ty>
using cstring_map = map<const char*, _Ty, str_less>;
}  // namespace ozz
#endif  // OZZ_OZZ_BASE_CONTAINERS_MAP_H_
