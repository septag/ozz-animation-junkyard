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


#ifndef OZZ_OZZ_BASE_CONTAINERS_VECTOR_H_
#define OZZ_OZZ_BASE_CONTAINERS_VECTOR_H_

// [junkyard] STL-free implementation of std::vector, with the subset of the
// API used by ozz. Memory is allocated through ozz default allocator, which
// redirects to Junkyard MemAllocator.
// Differences with std::vector to be aware of:
// - iterators are raw pointers.
// - vector<bool> isn't specialized (it's a real array of bool, data() works).
// - No exception: allocation failures are handled by Junkyard (MEM_FAIL).
// - Growth policy is x2 (min 8 elements).
// - Elements are relocated with memcpy if trivially copyable, otherwise moved.


#include "ozz/base/containers/std_allocator.h"
#include "ozz/base/memory/allocator.h"
#include "ozz/base/utility.h"

namespace ozz {

namespace internal {
// Reverse iterator for raw pointers.
template <typename _Ty>
class reverse_pointer_iterator {
 public:
  reverse_pointer_iterator() : ptr_(nullptr) {}
  explicit reverse_pointer_iterator(_Ty* _ptr) : ptr_(_ptr) {}
  _Ty& operator*() const { return *(ptr_ - 1); }
  _Ty* operator->() const { return ptr_ - 1; }
  reverse_pointer_iterator& operator++() {
    --ptr_;
    return *this;
  }
  reverse_pointer_iterator operator++(int) {
    reverse_pointer_iterator tmp = *this;
    --ptr_;
    return tmp;
  }
  reverse_pointer_iterator& operator--() {
    ++ptr_;
    return *this;
  }
  reverse_pointer_iterator operator+(ptrdiff_t _n) const {
    return reverse_pointer_iterator(ptr_ - _n);
  }
  ptrdiff_t operator-(const reverse_pointer_iterator& _o) const {
    return _o.ptr_ - ptr_;
  }
  bool operator==(const reverse_pointer_iterator& _o) const {
    return ptr_ == _o.ptr_;
  }
  bool operator!=(const reverse_pointer_iterator& _o) const {
    return ptr_ != _o.ptr_;
  }
  _Ty* base() const { return ptr_; }

 private:
  _Ty* ptr_;
};

template <typename _Ty>
inline _Ty* AllocateArray(size_t _count) {
  if (_count == 0) {
    return nullptr;
  }
  return reinterpret_cast<_Ty*>(memory::default_allocator()->Allocate(
      sizeof(_Ty) * _count, alignof(_Ty)));
}

template <typename _Ty>
inline void DeallocateArray(_Ty* _ptr) {
  memory::default_allocator()->Deallocate(_ptr);
}

template <typename _Ty>
inline void DestroyRange(_Ty* _first, _Ty* _last) {
  if constexpr (!is_trivially_destructible<_Ty>::value) {
    for (; _first != _last; ++_first) {
      _first->~_Ty();
    }
  } else {
    (void)_first;
    (void)_last;
  }
}

// Moves [_first, _last[ to uninitialized _dest, and destroys source elements.
template <typename _Ty>
inline void RelocateRange(_Ty* _first, _Ty* _last, _Ty* _dest) {
  if constexpr (is_trivially_copyable<_Ty>::value) {
    if (_first != _last) {
      memmove(static_cast<void*>(_dest), static_cast<const void*>(_first),
              sizeof(_Ty) * static_cast<size_t>(_last - _first));
    }
  } else {
    for (; _first != _last; ++_first, ++_dest) {
      PLACEMENT_NEW(_dest, _Ty)(ozz::move(*_first));
      _first->~_Ty();
    }
  }
}
}  // namespace internal

template <class _Ty, class _Allocator = ozz::StdAllocator<_Ty>>
class vector {
 public:
  typedef _Ty value_type;
  typedef _Allocator allocator_type;
  typedef size_t size_type;
  typedef ptrdiff_t difference_type;
  typedef _Ty& reference;
  typedef const _Ty& const_reference;
  typedef _Ty* pointer;
  typedef const _Ty* const_pointer;
  typedef _Ty* iterator;
  typedef const _Ty* const_iterator;
  typedef internal::reverse_pointer_iterator<_Ty> reverse_iterator;
  typedef internal::reverse_pointer_iterator<const _Ty> const_reverse_iterator;

  vector() noexcept : begin_(nullptr), end_(nullptr), capacity_(nullptr) {}

  // Doesn't require _Ty to be movable, as std::vector.
  explicit vector(size_type _count) : vector() {
    begin_ = end_ = internal::AllocateArray<_Ty>(_count);
    capacity_ = begin_ + _count;
    for (; end_ != capacity_; ++end_) {
      PLACEMENT_NEW(end_, _Ty)();
    }
  }

  vector(size_type _count, const _Ty& _value) : vector() {
    begin_ = end_ = internal::AllocateArray<_Ty>(_count);
    capacity_ = begin_ + _count;
    for (; end_ != capacity_; ++end_) {
      PLACEMENT_NEW(end_, _Ty)(_value);
    }
  }

  template <typename _It, typename = decltype(*ozz::declval<_It&>())>
  vector(_It _first, _It _last) : vector() {
    assign(_first, _last);
  }

  vector(const vector& _other) : vector() {
    reserve(_other.size());
    for (const _Ty* it = _other.begin_; it != _other.end_; ++it, ++end_) {
      PLACEMENT_NEW(end_, _Ty)(*it);
    }
  }

  vector(vector&& _other) noexcept
      : begin_(_other.begin_), end_(_other.end_), capacity_(_other.capacity_) {
    _other.begin_ = _other.end_ = _other.capacity_ = nullptr;
  }

  ~vector() {
    internal::DestroyRange(begin_, end_);
    internal::DeallocateArray(begin_);
  }

  vector& operator=(const vector& _other) {
    if (this != &_other) {
      assign(_other.begin_, _other.end_);
    }
    return *this;
  }

  vector& operator=(vector&& _other) noexcept {
    if (this != &_other) {
      internal::DestroyRange(begin_, end_);
      internal::DeallocateArray(begin_);
      begin_ = _other.begin_;
      end_ = _other.end_;
      capacity_ = _other.capacity_;
      _other.begin_ = _other.end_ = _other.capacity_ = nullptr;
    }
    return *this;
  }

  void swap(vector& _other) noexcept {
    ozz::swap(begin_, _other.begin_);
    ozz::swap(end_, _other.end_);
    ozz::swap(capacity_, _other.capacity_);
  }

  // Assignment.
  template <typename _It>
  void assign(_It _first, _It _last) {
    clear();
    size_type count = 0;
    for (_It it = _first; it != _last; ++it) {
      ++count;
    }
    reserve(count);
    for (; _first != _last; ++_first, ++end_) {
      PLACEMENT_NEW(end_, _Ty)(*_first);
    }
  }

  void assign(size_type _count, const _Ty& _value) {
    clear();
    resize(_count, _value);
  }

  // Iterators.
  iterator begin() noexcept { return begin_; }
  const_iterator begin() const noexcept { return begin_; }
  const_iterator cbegin() const noexcept { return begin_; }
  iterator end() noexcept { return end_; }
  const_iterator end() const noexcept { return end_; }
  const_iterator cend() const noexcept { return end_; }
  reverse_iterator rbegin() noexcept { return reverse_iterator(end_); }
  const_reverse_iterator rbegin() const noexcept {
    return const_reverse_iterator(end_);
  }
  reverse_iterator rend() noexcept { return reverse_iterator(begin_); }
  const_reverse_iterator rend() const noexcept {
    return const_reverse_iterator(begin_);
  }

  // Capacity.
  size_type size() const noexcept {
    return static_cast<size_type>(end_ - begin_);
  }
  size_type capacity() const noexcept {
    return static_cast<size_type>(capacity_ - begin_);
  }
  bool empty() const noexcept { return begin_ == end_; }
  size_type max_size() const noexcept {
    return (~size_type(0)) / sizeof(_Ty);
  }

  void reserve(size_type _capacity) {
    if (_capacity > capacity()) {
      Reallocate(_capacity);
    }
  }

  void shrink_to_fit() {
    if (capacity() != size()) {
      Reallocate(size());
    }
  }

  void resize(size_type _count) {
    const size_type count = size();
    if (_count < count) {
      internal::DestroyRange(begin_ + _count, end_);
      end_ = begin_ + _count;
    } else if (_count > count) {
      reserve(_count);
      for (_Ty* end = begin_ + _count; end_ != end; ++end_) {
        PLACEMENT_NEW(end_, _Ty)();
      }
    }
  }

  void resize(size_type _count, const _Ty& _value) {
    const size_type count = size();
    if (_count < count) {
      internal::DestroyRange(begin_ + _count, end_);
      end_ = begin_ + _count;
    } else if (_count > count) {
      if (&_value >= begin_ && &_value < end_) {  // Aliasing.
        const _Ty copy(_value);
        resize(_count, copy);
        return;
      }
      reserve(_count);
      for (_Ty* end = begin_ + _count; end_ != end; ++end_) {
        PLACEMENT_NEW(end_, _Ty)(_value);
      }
    }
  }

  void clear() noexcept {
    internal::DestroyRange(begin_, end_);
    end_ = begin_;
  }

  // Element access.
  reference operator[](size_type _i) {
    OZZ_ASSERT(_i < size() && "Index out of range");
    return begin_[_i];
  }
  const_reference operator[](size_type _i) const {
    OZZ_ASSERT(_i < size() && "Index out of range");
    return begin_[_i];
  }
  reference at(size_type _i) {
    ASSERT_ALWAYS(_i < size(), "ozz::vector::at index out of range");
    return begin_[_i];
  }
  const_reference at(size_type _i) const {
    ASSERT_ALWAYS(_i < size(), "ozz::vector::at index out of range");
    return begin_[_i];
  }
  reference front() {
    OZZ_ASSERT(!empty());
    return *begin_;
  }
  const_reference front() const {
    OZZ_ASSERT(!empty());
    return *begin_;
  }
  reference back() {
    OZZ_ASSERT(!empty());
    return *(end_ - 1);
  }
  const_reference back() const {
    OZZ_ASSERT(!empty());
    return *(end_ - 1);
  }
  _Ty* data() noexcept { return begin_; }
  const _Ty* data() const noexcept { return begin_; }

  // Modifiers.
  void push_back(const _Ty& _value) { emplace_back(_value); }
  void push_back(_Ty&& _value) { emplace_back(ozz::move(_value)); }

  template <typename... _Args>
  reference emplace_back(_Args&&... _args) {
    if (end_ == capacity_) {
      // Arguments might alias an element of this vector, so constructs the
      // new element before relocating the old ones.
      const size_type count = size();
      const size_type new_capacity = GrowCapacity(count + 1);
      _Ty* buffer = internal::AllocateArray<_Ty>(new_capacity);
      PLACEMENT_NEW(buffer + count, _Ty)(ozz::forward<_Args>(_args)...);
      internal::RelocateRange(begin_, end_, buffer);
      internal::DeallocateArray(begin_);
      begin_ = buffer;
      end_ = buffer + count;
      capacity_ = buffer + new_capacity;
    } else {
      PLACEMENT_NEW(end_, _Ty)(ozz::forward<_Args>(_args)...);
    }
    return *end_++;
  }

  void pop_back() {
    OZZ_ASSERT(!empty());
    --end_;
    end_->~_Ty();
  }

  template <typename... _Args>
  iterator emplace(const_iterator _pos, _Args&&... _args) {
    const size_type index = static_cast<size_type>(_pos - begin_);
    OZZ_ASSERT(index <= size());
    if (index == size()) {
      emplace_back(ozz::forward<_Args>(_args)...);
    } else {
      _Ty value(ozz::forward<_Args>(_args)...);
      emplace_back(ozz::move(back()));
      for (_Ty* it = end_ - 2; it != begin_ + index; --it) {
        *it = ozz::move(*(it - 1));
      }
      begin_[index] = ozz::move(value);
    }
    return begin_ + index;
  }

  iterator insert(const_iterator _pos, const _Ty& _value) {
    return emplace(_pos, _value);
  }

  iterator insert(const_iterator _pos, _Ty&& _value) {
    return emplace(_pos, ozz::move(_value));
  }

  iterator insert(const_iterator _pos, size_type _count, const _Ty& _value) {
    const size_type index = static_cast<size_type>(_pos - begin_);
    const _Ty copy(_value);  // _value might alias.
    for (size_type i = 0; i < _count; ++i) {
      emplace(begin_ + index + i, copy);
    }
    return begin_ + index;
  }

  template <typename _It, typename = decltype(*ozz::declval<_It&>())>
  iterator insert(const_iterator _pos, _It _first, _It _last) {
    const size_type index = static_cast<size_type>(_pos - begin_);
    OZZ_ASSERT(index <= size());
    // Appends the new elements at the end, then rotates them in place.
    const size_type count = size();
    for (; _first != _last; ++_first) {
      emplace_back(*_first);
    }
    Rotate(begin_ + index, begin_ + count, end_);
    return begin_ + index;
  }

  iterator erase(const_iterator _pos) { return erase(_pos, _pos + 1); }

  iterator erase(const_iterator _first, const_iterator _last) {
    _Ty* first = begin_ + (_first - begin_);
    _Ty* last = begin_ + (_last - begin_);
    OZZ_ASSERT(first >= begin_ && last <= end_ && first <= last);
    if (first != last) {
      _Ty* dest = first;
      for (_Ty* it = last; it != end_; ++it, ++dest) {
        *dest = ozz::move(*it);
      }
      internal::DestroyRange(dest, end_);
      end_ = dest;
    }
    return first;
  }

 private:
  size_type GrowCapacity(size_type _min) const {
    const size_type current = capacity();
    const size_type grown = current ? current * 2 : 8;
    return grown > _min ? grown : _min;
  }

  void Reallocate(size_type _capacity) {
    _Ty* buffer = internal::AllocateArray<_Ty>(_capacity);
    const size_type count = size();
    internal::RelocateRange(begin_, end_, buffer);
    internal::DeallocateArray(begin_);
    begin_ = buffer;
    end_ = buffer + count;
    capacity_ = buffer + _capacity;
  }

  static void Reverse(_Ty* _first, _Ty* _last) {
    while (_first != _last && _first != --_last) {
      ozz::swap(*_first, *_last);
      ++_first;
    }
  }

  static void Rotate(_Ty* _first, _Ty* _middle, _Ty* _last) {
    Reverse(_first, _middle);
    Reverse(_middle, _last);
    Reverse(_first, _last);
  }

  _Ty* begin_;
  _Ty* end_;
  _Ty* capacity_;
};

template <class _Ty, class _Allocator>
inline bool operator==(const vector<_Ty, _Allocator>& _a,
                       const vector<_Ty, _Allocator>& _b) {
  if (_a.size() != _b.size()) {
    return false;
  }
  for (size_t i = 0; i < _a.size(); ++i) {
    if (!(_a[i] == _b[i])) {
      return false;
    }
  }
  return true;
}

template <class _Ty, class _Allocator>
inline bool operator!=(const vector<_Ty, _Allocator>& _a,
                       const vector<_Ty, _Allocator>& _b) {
  return !(_a == _b);
}

// Extends std::vector with two functions that gives access to the begin and
// the end of its array of elements.

// Returns the mutable begin of the array of elements, or nullptr if
// vector's empty.
template <class _Ty, class _Allocator>
inline _Ty* array_begin(vector<_Ty, _Allocator>& _vector) {
  return _vector.data();
}

// Returns the non-mutable begin of the array of elements, or nullptr if
// vector's empty.
template <class _Ty, class _Allocator>
inline const _Ty* array_begin(const vector<_Ty, _Allocator>& _vector) {
  return _vector.data();
}

// Returns the mutable end of the array of elements, or nullptr if
// vector's empty. Array end is one element past the last element of the
// array, it cannot be dereferenced.
template <class _Ty, class _Allocator>
inline _Ty* array_end(vector<_Ty, _Allocator>& _vector) {
  return _vector.data() + _vector.size();
}

// Returns the non-mutable end of the array of elements, or nullptr if
// vector's empty. Array end is one element past the last element of the
// array, it cannot be dereferenced.
template <class _Ty, class _Allocator>
inline const _Ty* array_end(const vector<_Ty, _Allocator>& _vector) {
  return _vector.data() + _vector.size();
}
}  // namespace ozz
#endif  // OZZ_OZZ_BASE_CONTAINERS_VECTOR_H_
