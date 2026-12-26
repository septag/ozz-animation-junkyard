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

#ifndef OZZ_OZZ_BASE_CONTAINERS_FIXED_STRING_ARCHIVE_H_
#define OZZ_OZZ_BASE_CONTAINERS_FIXED_STRING_ARCHIVE_H_

// [junkyard] Serialization of ozz::fixed_string. Binary format is the same as
// ozz::string's (uint32 length, followed by chars without null terminator),
// so archives written with upstream ozz::string names (RawSkeleton,
// RawAnimation, RawTrack) load unchanged.
// A stored string longer than capacity is truncated, asserting in debug.

#include "ozz/base/containers/fixed_string.h"
#include "ozz/base/io/archive.h"
#include "ozz/base/platform.h"

namespace ozz {
namespace io {

OZZ_IO_TYPE_NOT_VERSIONABLE_T1(size_t _N, ozz::fixed_string<_N>)

template <size_t _N>
struct Extern<ozz::fixed_string<_N>> {
  inline static void Save(OArchive& _archive,
                          const ozz::fixed_string<_N>* _values,
                          size_t _count) {
    for (size_t i = 0; i < _count; i++) {
      const ozz::fixed_string<_N>& str = _values[i];
      const uint32_t size = static_cast<uint32_t>(str.size());
      _archive << size;
      _archive << ozz::io::MakeArray(str.c_str(), size);
    }
  }

  inline static void Load(IArchive& _archive, ozz::fixed_string<_N>* _values,
                          size_t _count, uint32_t _version) {
    (void)_version;
    for (size_t i = 0; i < _count; i++) {
      ozz::fixed_string<_N>& str = _values[i];
      str.clear();

      uint32_t size;
      _archive >> size;

      // Reads by chunks, keeping what fits and skipping the rest, so the
      // archive stays consistent even if the string is truncated.
      char buffer[128];
      for (size_t to_read = size; to_read != 0;) {
        const size_t to_read_this_loop =
            to_read < sizeof(buffer) ? to_read : sizeof(buffer);
        _archive >> ozz::io::MakeArray(buffer, to_read_this_loop);
        to_read -= to_read_this_loop;
        // Truncates what doesn't fit, asserting in debug.
        str.append(buffer, to_read_this_loop);
      }
    }
  }
};
}  // namespace io
}  // namespace ozz
#endif  // OZZ_OZZ_BASE_CONTAINERS_FIXED_STRING_ARCHIVE_H_
