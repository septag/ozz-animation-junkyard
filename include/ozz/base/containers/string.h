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


#ifndef OZZ_OZZ_BASE_CONTAINERS_STRING_H_
#define OZZ_OZZ_BASE_CONTAINERS_STRING_H_

// [junkyard] STL-free implementation of std::string, with the subset of the
// API used by ozz. Junkyard's String<_Size> is a fixed capacity string, which
// doesn't fit ozz needs (joint names, paths of any length), so this one is
// dynamically allocated through ozz default allocator (redirected to Junkyard
// MemAllocator).
// Differences with std::string to be aware of:
// - No small string optimization, an empty string doesn't allocate.
// - Not templated on char type (char only).
// - iterators are raw pointers.

#include <string.h>

#include "ozz/base/memory/allocator.h"
#include "ozz/base/utility.h"

namespace ozz {

class string {
 public:
  typedef char value_type;
  typedef size_t size_type;
  typedef ptrdiff_t difference_type;
  typedef char& reference;
  typedef const char& const_reference;
  typedef char* pointer;
  typedef const char* const_pointer;
  typedef char* iterator;
  typedef const char* const_iterator;

  static constexpr size_type npos = static_cast<size_type>(-1);

  string() noexcept : data_(nullptr), size_(0), capacity_(0) {}
  string(const char* _str) : string() {  // NOLINT implicit conversion
    if (_str) {
      assign(_str, strlen(_str));
    }
  }
  string(const char* _str, size_type _count) : string() {
    assign(_str, _count);
  }
  string(const char* _begin, const char* _end) : string() {
    assign(_begin, static_cast<size_type>(_end - _begin));
  }
  string(size_type _count, char _c) : string() {
    resize(_count, _c);
  }
  string(const string& _other) : string() {
    assign(_other.data(), _other.size_);
  }
  string(const string& _other, size_type _pos, size_type _count = npos)
      : string() {
    assign(_other.substr(_pos, _count));
  }
  string(string&& _other) noexcept
      : data_(_other.data_), size_(_other.size_), capacity_(_other.capacity_) {
    _other.data_ = nullptr;
    _other.size_ = _other.capacity_ = 0;
  }
  ~string() { Deallocate(); }

  string& operator=(const string& _other) {
    if (this != &_other) {
      assign(_other.data(), _other.size_);
    }
    return *this;
  }
  string& operator=(string&& _other) noexcept {
    if (this != &_other) {
      Deallocate();
      data_ = _other.data_;
      size_ = _other.size_;
      capacity_ = _other.capacity_;
      _other.data_ = nullptr;
      _other.size_ = _other.capacity_ = 0;
    }
    return *this;
  }
  string& operator=(const char* _str) {
    return assign(_str ? _str : "", _str ? strlen(_str) : 0);
  }
  string& operator=(char _c) { return assign(&_c, 1); }

  string& assign(const char* _str, size_type _count) {
    if (_str >= data_ && _str < data_ + size_) {  // Aliasing.
      const string copy(_str, _count);
      return assign(copy.data(), copy.size_);
    }
    reserve(_count);
    if (_count) {
      memcpy(data_, _str, _count);
    }
    SetSize(_count);
    return *this;
  }
  string& assign(const char* _str) { return assign(_str, strlen(_str)); }
  string& assign(const string& _str) { return *this = _str; }
  string& assign(size_type _count, char _c) {
    clear();
    resize(_count, _c);
    return *this;
  }

  // Accessors.
  const char* c_str() const noexcept { return data_ ? data_ : Empty(); }
  const char* data() const noexcept { return c_str(); }
  char* data() noexcept { return data_ ? data_ : const_cast<char*>(Empty()); }
  size_type size() const noexcept { return size_; }
  size_type length() const noexcept { return size_; }
  size_type capacity() const noexcept { return capacity_; }
  bool empty() const noexcept { return size_ == 0; }
  size_type max_size() const noexcept { return npos - 1; }

  char& operator[](size_type _i) {
    OZZ_ASSERT(_i <= size_ && "Index out of range");
    return data()[_i];
  }
  const char& operator[](size_type _i) const {
    OZZ_ASSERT(_i <= size_ && "Index out of range");
    return c_str()[_i];
  }
  char& at(size_type _i) {
    ASSERT_ALWAYS(_i < size_, "ozz::string::at index out of range");
    return data_[_i];
  }
  const char& at(size_type _i) const {
    ASSERT_ALWAYS(_i < size_, "ozz::string::at index out of range");
    return data_[_i];
  }
  char& front() { return (*this)[0]; }
  const char& front() const { return (*this)[0]; }
  char& back() {
    OZZ_ASSERT(size_ > 0);
    return data_[size_ - 1];
  }
  const char& back() const {
    OZZ_ASSERT(size_ > 0);
    return data_[size_ - 1];
  }

  iterator begin() noexcept { return data(); }
  const_iterator begin() const noexcept { return c_str(); }
  const_iterator cbegin() const noexcept { return c_str(); }
  iterator end() noexcept { return data() + size_; }
  const_iterator end() const noexcept { return c_str() + size_; }
  const_iterator cend() const noexcept { return c_str() + size_; }

  // Capacity.
  void reserve(size_type _capacity) {
    if (_capacity > capacity_) {
      char* buffer = reinterpret_cast<char*>(
          memory::default_allocator()->Allocate(_capacity + 1, 1));
      if (size_) {
        memcpy(buffer, data_, size_);
      }
      buffer[size_] = 0;
      Deallocate();
      data_ = buffer;
      capacity_ = _capacity;
    }
  }

  void resize(size_type _count, char _c = 0) {
    if (_count > size_) {
      reserve(Grow(_count));
      memset(data_ + size_, _c, _count - size_);
    }
    SetSize(_count);
  }

  void clear() noexcept { SetSize(0); }
  void shrink_to_fit() {}

  // Modifiers.
  void push_back(char _c) { append(&_c, 1); }
  void pop_back() {
    OZZ_ASSERT(size_ > 0);
    SetSize(size_ - 1);
  }

  string& append(const char* _str, size_type _count) {
    if (_count == 0) {
      return *this;
    }
    if (_str >= data_ && _str < data_ + size_) {  // Aliasing.
      const string copy(_str, _count);
      return append(copy.data(), copy.size_);
    }
    reserve(Grow(size_ + _count));
    memcpy(data_ + size_, _str, _count);
    SetSize(size_ + _count);
    return *this;
  }
  string& append(const char* _str) { return append(_str, strlen(_str)); }
  string& append(const string& _str) { return append(_str.data(), _str.size_); }
  string& append(size_type _count, char _c) {
    resize(size_ + _count, _c);
    return *this;
  }

  string& operator+=(const string& _str) { return append(_str); }
  string& operator+=(const char* _str) { return append(_str); }
  string& operator+=(char _c) {
    push_back(_c);
    return *this;
  }

  string& insert(size_type _pos, const char* _str, size_type _count) {
    OZZ_ASSERT(_pos <= size_);
    const string tail(c_str() + _pos, size_ - _pos);
    SetSize(_pos);
    append(_str, _count);
    return append(tail);
  }
  string& insert(size_type _pos, const char* _str) {
    return insert(_pos, _str, strlen(_str));
  }
  string& insert(size_type _pos, const string& _str) {
    return insert(_pos, _str.data(), _str.size_);
  }
  string& insert(size_type _pos, size_type _count, char _c) {
    const string fill(_count, _c);
    return insert(_pos, fill);
  }

  string& erase(size_type _pos = 0, size_type _count = npos) {
    OZZ_ASSERT(_pos <= size_);
    const size_type count = ozz::min(_count, size_ - _pos);
    if (count) {
      memmove(data_ + _pos, data_ + _pos + count, size_ - _pos - count);
      SetSize(size_ - count);
    }
    return *this;
  }
  iterator erase(const_iterator _it) {
    const size_type pos = static_cast<size_type>(_it - c_str());
    erase(pos, 1);
    return data() + pos;
  }
  iterator erase(const_iterator _first, const_iterator _last) {
    const size_type pos = static_cast<size_type>(_first - c_str());
    erase(pos, static_cast<size_type>(_last - _first));
    return data() + pos;
  }

  string& replace(size_type _pos, size_type _count, const string& _str) {
    erase(_pos, _count);
    return insert(_pos, _str);
  }

  void swap(string& _other) noexcept {
    ozz::swap(data_, _other.data_);
    ozz::swap(size_, _other.size_);
    ozz::swap(capacity_, _other.capacity_);
  }

  // Operations.
  string substr(size_type _pos = 0, size_type _count = npos) const {
    OZZ_ASSERT(_pos <= size_);
    return string(c_str() + _pos, ozz::min(_count, size_ - _pos));
  }

  int compare(const char* _str, size_type _count) const {
    const size_type len = ozz::min(size_, _count);
    const int cmp = len ? memcmp(c_str(), _str, len) : 0;
    if (cmp != 0) {
      return cmp;
    }
    return size_ < _count ? -1 : (size_ > _count ? 1 : 0);
  }
  int compare(const string& _str) const {
    return compare(_str.data(), _str.size_);
  }
  int compare(const char* _str) const { return compare(_str, strlen(_str)); }
  int compare(size_type _pos, size_type _count, const string& _str) const {
    return substr(_pos, _count).compare(_str);
  }
  int compare(size_type _pos, size_type _count, const char* _str) const {
    return substr(_pos, _count).compare(_str);
  }

  size_type find(const char* _str, size_type _pos, size_type _count) const {
    if (_count == 0) {
      return _pos <= size_ ? _pos : npos;
    }
    for (size_type i = _pos; i + _count <= size_; ++i) {
      if (memcmp(c_str() + i, _str, _count) == 0) {
        return i;
      }
    }
    return npos;
  }
  size_type find(const char* _str, size_type _pos = 0) const {
    return find(_str, _pos, strlen(_str));
  }
  size_type find(const string& _str, size_type _pos = 0) const {
    return find(_str.data(), _pos, _str.size_);
  }
  size_type find(char _c, size_type _pos = 0) const {
    return find(&_c, _pos, 1);
  }

  size_type rfind(const char* _str, size_type _pos, size_type _count) const {
    if (_count > size_) {
      return npos;
    }
    size_type i = ozz::min(_pos, size_ - _count);
    for (;; --i) {
      if (memcmp(c_str() + i, _str, _count) == 0) {
        return i;
      }
      if (i == 0) {
        break;
      }
    }
    return npos;
  }
  size_type rfind(const char* _str, size_type _pos = npos) const {
    return rfind(_str, _pos, strlen(_str));
  }
  size_type rfind(const string& _str, size_type _pos = npos) const {
    return rfind(_str.data(), _pos, _str.size_);
  }
  size_type rfind(char _c, size_type _pos = npos) const {
    return rfind(&_c, _pos, 1);
  }

  size_type find_first_of(const char* _chars, size_type _pos = 0) const {
    for (size_type i = _pos; i < size_; ++i) {
      if (strchr(_chars, data_[i])) {
        return i;
      }
    }
    return npos;
  }
  size_type find_first_of(const string& _chars, size_type _pos = 0) const {
    return find_first_of(_chars.c_str(), _pos);
  }
  size_type find_first_of(char _c, size_type _pos = 0) const {
    return find(_c, _pos);
  }

  size_type find_last_of(const char* _chars, size_type _pos = npos) const {
    if (size_ == 0) {
      return npos;
    }
    for (size_type i = ozz::min(_pos, size_ - 1);; --i) {
      if (strchr(_chars, data_[i])) {
        return i;
      }
      if (i == 0) {
        break;
      }
    }
    return npos;
  }
  size_type find_last_of(const string& _chars, size_type _pos = npos) const {
    return find_last_of(_chars.c_str(), _pos);
  }
  size_type find_last_of(char _c, size_type _pos = npos) const {
    return rfind(_c, _pos);
  }

  size_type find_first_not_of(const char* _chars, size_type _pos = 0) const {
    for (size_type i = _pos; i < size_; ++i) {
      if (!strchr(_chars, data_[i])) {
        return i;
      }
    }
    return npos;
  }

 private:
  static const char* Empty() { return ""; }

  // Note: strchr matches the terminating 0 char, which isn't expected for
  // find_*_of functions. Data never contains 0 chars in ozz usage.

  size_type Grow(size_type _min) const {
    const size_type grown = capacity_ * 2;
    return grown > _min ? grown : _min;
  }

  void SetSize(size_type _size) {
    size_ = _size;
    if (data_) {
      data_[_size] = 0;
    }
  }

  void Deallocate() {
    memory::default_allocator()->Deallocate(data_);
    data_ = nullptr;
    size_ = capacity_ = 0;
  }

  char* data_;
  size_type size_;
  size_type capacity_;
};

inline string operator+(const string& _a, const string& _b) {
  string r;
  r.reserve(_a.size() + _b.size());
  r.append(_a);
  r.append(_b);
  return r;
}
inline string operator+(string&& _a, const string& _b) {
  _a.append(_b);
  return ozz::move(_a);
}
inline string operator+(const string& _a, const char* _b) {
  string r(_a);
  r.append(_b);
  return r;
}
inline string operator+(string&& _a, const char* _b) {
  _a.append(_b);
  return ozz::move(_a);
}
inline string operator+(const char* _a, const string& _b) {
  string r(_a);
  r.append(_b);
  return r;
}
inline string operator+(const string& _a, char _b) {
  string r(_a);
  r.push_back(_b);
  return r;
}
inline string operator+(string&& _a, char _b) {
  _a.push_back(_b);
  return ozz::move(_a);
}

inline bool operator==(const string& _a, const string& _b) {
  return _a.size() == _b.size() && _a.compare(_b) == 0;
}
inline bool operator==(const string& _a, const char* _b) {
  return _a.compare(_b) == 0;
}
inline bool operator==(const char* _a, const string& _b) {
  return _b.compare(_a) == 0;
}
inline bool operator!=(const string& _a, const string& _b) {
  return !(_a == _b);
}
inline bool operator!=(const string& _a, const char* _b) {
  return !(_a == _b);
}
inline bool operator!=(const char* _a, const string& _b) {
  return !(_a == _b);
}
inline bool operator<(const string& _a, const string& _b) {
  return _a.compare(_b) < 0;
}
inline bool operator>(const string& _a, const string& _b) {
  return _a.compare(_b) > 0;
}
inline bool operator<=(const string& _a, const string& _b) {
  return _a.compare(_b) <= 0;
}
inline bool operator>=(const string& _a, const string& _b) {
  return _a.compare(_b) >= 0;
}

inline void swap(string& _a, string& _b) noexcept { _a.swap(_b); }

// Replacement for std::to_string.
OZZ_BASE_DLL string to_string(int _value);
OZZ_BASE_DLL string to_string(unsigned int _value);
OZZ_BASE_DLL string to_string(long long _value);
OZZ_BASE_DLL string to_string(unsigned long long _value);
OZZ_BASE_DLL string to_string(unsigned long _value);
OZZ_BASE_DLL string to_string(long _value);
OZZ_BASE_DLL string to_string(float _value);
OZZ_BASE_DLL string to_string(double _value);
}  // namespace ozz
#endif  // OZZ_OZZ_BASE_CONTAINERS_STRING_H_
