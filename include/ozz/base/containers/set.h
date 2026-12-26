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


#ifndef OZZ_OZZ_BASE_CONTAINERS_SET_H_
#define OZZ_OZZ_BASE_CONTAINERS_SET_H_

// [junkyard] STL-free replacement for std::set, implemented as a sorted vector
// (flat set), with the subset of the API used by ozz.
// Differences with std::set to be aware of:
// - Insertion/erasure invalidates iterators, pointers and references to
//   elements (std::set never does).
// - Insertion/erasure is O(n), lookup is O(log(n)).
// - No multiset.

#include "ozz/base/algorithm.h"
#include "ozz/base/containers/vector.h"
#include "ozz/base/utility.h"

namespace ozz {

template <class _Key, class _Pred = ozz::less<_Key>>
class set {
 public:
  typedef _Key key_type;
  typedef _Key value_type;
  typedef _Pred key_compare;
  typedef size_t size_type;
  typedef ozz::vector<_Key> container_type;
  // Elements of a set can't be modified, as it would break ordering.
  typedef typename container_type::const_iterator iterator;
  typedef typename container_type::const_iterator const_iterator;

  set() = default;

  const_iterator begin() const { return values_.begin(); }
  const_iterator end() const { return values_.end(); }

  bool empty() const { return values_.empty(); }
  size_type size() const { return values_.size(); }
  void clear() { values_.clear(); }
  void reserve(size_type _capacity) { values_.reserve(_capacity); }

  const_iterator lower_bound(const _Key& _key) const {
    return ozz::lower_bound(values_.begin(), values_.end(), _key, pred_);
  }

  const_iterator find(const _Key& _key) const {
    const_iterator it = lower_bound(_key);
    return (it != end() && !pred_(_key, *it)) ? it : end();
  }

  size_type count(const _Key& _key) const { return find(_key) != end(); }
  bool contains(const _Key& _key) const { return find(_key) != end(); }

  ozz::pair<const_iterator, bool> insert(const _Key& _key) {
    const_iterator it = lower_bound(_key);
    if (it != end() && !pred_(_key, *it)) {
      return ozz::pair<const_iterator, bool>(it, false);
    }
    return ozz::pair<const_iterator, bool>(values_.insert(it, _key), true);
  }

  ozz::pair<const_iterator, bool> insert(_Key&& _key) {
    const_iterator it = lower_bound(_key);
    if (it != end() && !pred_(_key, *it)) {
      return ozz::pair<const_iterator, bool>(it, false);
    }
    return ozz::pair<const_iterator, bool>(values_.insert(it, ozz::move(_key)),
                                           true);
  }

  template <typename... _Args>
  ozz::pair<const_iterator, bool> emplace(_Args&&... _args) {
    return insert(_Key(ozz::forward<_Args>(_args)...));
  }

  const_iterator erase(const_iterator _it) { return values_.erase(_it); }

  size_type erase(const _Key& _key) {
    const_iterator it = find(_key);
    if (it == end()) {
      return 0;
    }
    values_.erase(it);
    return 1;
  }

  void swap(set& _other) { values_.swap(_other.values_); }

 private:
  container_type values_;
  _Pred pred_;
};
}  // namespace ozz
#endif  // OZZ_OZZ_BASE_CONTAINERS_SET_H_
