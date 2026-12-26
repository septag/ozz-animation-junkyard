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

#ifndef OZZ_OZZ_BASE_MEMORY_UNIQUE_PTR_H_
#define OZZ_OZZ_BASE_MEMORY_UNIQUE_PTR_H_

#include "ozz/base/memory/allocator.h"
#include "ozz/base/utility.h"

namespace ozz {

// Defaut deleter for ozz unique_ptr, uses redirected memory allocator.
template <typename _Ty>
struct Deleter {
  Deleter() {}

  template <class _Up>
  Deleter(const Deleter<_Up>&, _Ty* = nullptr) {}

  void operator()(_Ty* _ptr) const { ozz::Delete(_ptr); }
};

// [junkyard] STL-free implementation of std::unique_ptr (single object
// version only), with the subset of the API used by ozz.
template <typename _Ty, typename _Deleter = ozz::Deleter<_Ty>>
class unique_ptr {
 public:
  typedef _Ty element_type;
  typedef _Ty* pointer;
  typedef _Deleter deleter_type;

  constexpr unique_ptr() noexcept : ptr_(nullptr), deleter_() {}
  constexpr unique_ptr(decltype(nullptr)) noexcept
      : ptr_(nullptr), deleter_() {}
  explicit unique_ptr(pointer _ptr) noexcept : ptr_(_ptr), deleter_() {}
  unique_ptr(pointer _ptr, const _Deleter& _deleter) noexcept
      : ptr_(_ptr), deleter_(_deleter) {}

  unique_ptr(unique_ptr&& _other) noexcept
      : ptr_(_other.release()), deleter_(ozz::move(_other.deleter_)) {}

  // Converting move constructor, from a unique_ptr to a derived type.
  template <typename _Up, typename _Ep>
  unique_ptr(unique_ptr<_Up, _Ep>&& _other) noexcept
      : ptr_(_other.release()), deleter_(_other.get_deleter()) {}

  ~unique_ptr() { reset(); }

  unique_ptr& operator=(unique_ptr&& _other) noexcept {
    if (this != &_other) {
      reset(_other.release());
      deleter_ = ozz::move(_other.deleter_);
    }
    return *this;
  }

  template <typename _Up, typename _Ep>
  unique_ptr& operator=(unique_ptr<_Up, _Ep>&& _other) noexcept {
    reset(_other.release());
    deleter_ = _other.get_deleter();
    return *this;
  }

  unique_ptr& operator=(decltype(nullptr)) noexcept {
    reset();
    return *this;
  }

  unique_ptr(const unique_ptr&) = delete;
  unique_ptr& operator=(const unique_ptr&) = delete;

  pointer release() noexcept {
    pointer ptr = ptr_;
    ptr_ = nullptr;
    return ptr;
  }

  void reset(pointer _ptr = nullptr) noexcept {
    pointer old = ptr_;
    ptr_ = _ptr;
    if (old) {
      deleter_(old);
    }
  }

  void swap(unique_ptr& _other) noexcept {
    ozz::swap(ptr_, _other.ptr_);
    ozz::swap(deleter_, _other.deleter_);
  }

  pointer get() const noexcept { return ptr_; }
  _Deleter& get_deleter() noexcept { return deleter_; }
  const _Deleter& get_deleter() const noexcept { return deleter_; }

  explicit operator bool() const noexcept { return ptr_ != nullptr; }
  _Ty& operator*() const {
    OZZ_ASSERT(ptr_);
    return *ptr_;
  }
  pointer operator->() const noexcept { return ptr_; }

 private:
  pointer ptr_;
  _Deleter deleter_;
};

template <typename _Ty, typename _Dt>
inline bool operator==(const unique_ptr<_Ty, _Dt>& _p, decltype(nullptr)) {
  return !_p;
}
template <typename _Ty, typename _Dt>
inline bool operator!=(const unique_ptr<_Ty, _Dt>& _p, decltype(nullptr)) {
  return static_cast<bool>(_p);
}

// Implements make_unique to use ozz redirected memory allocator.
template <typename _Ty, typename... _Args>
unique_ptr<_Ty> make_unique(_Args&&... _args) {
  return unique_ptr<_Ty>(New<_Ty>(ozz::forward<_Args>(_args)...));
}
}  // namespace ozz
#endif  // OZZ_OZZ_BASE_MEMORY_UNIQUE_PTR_H_
