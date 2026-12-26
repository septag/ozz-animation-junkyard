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


#ifndef OZZ_OZZ_BASE_CONTAINERS_STACK_H_
#define OZZ_OZZ_BASE_CONTAINERS_STACK_H_

// [junkyard] STL-free replacement for std::stack, implemented on top of
// ozz::vector (instead of std::deque).

#include "ozz/base/containers/vector.h"

namespace ozz {
template <class _Ty, class _Container = ozz::vector<_Ty>>
class stack {
 public:
  typedef _Ty value_type;
  typedef size_t size_type;
  typedef _Container container_type;

  bool empty() const { return c_.empty(); }
  size_type size() const { return c_.size(); }
  _Ty& top() { return c_.back(); }
  const _Ty& top() const { return c_.back(); }
  void push(const _Ty& _value) { c_.push_back(_value); }
  void push(_Ty&& _value) { c_.push_back(ozz::move(_value)); }
  template <typename... _Args>
  _Ty& emplace(_Args&&... _args) {
    return c_.emplace_back(ozz::forward<_Args>(_args)...);
  }
  void pop() { c_.pop_back(); }
  void swap(stack& _other) { c_.swap(_other.c_); }

 private:
  _Container c_;
};
}  // namespace ozz
#endif  // OZZ_OZZ_BASE_CONTAINERS_STACK_H_
