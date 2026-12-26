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


#include "ozz/base/containers/string.h"

#include "Core/StringUtil.h"

namespace ozz {

// [junkyard] std::to_string replacements, formatted with Junkyard Str.
namespace {
template <typename _Ty>
string Format(const char* _fmt, _Ty _value) {
  char buffer[64];
  const uint32 len = Str::PrintFmt(buffer, sizeof(buffer), _fmt, _value);
  return string(buffer, Min<uint32>(len, sizeof(buffer) - 1));
}
}  // namespace

string to_string(int _value) { return Format("%d", _value); }
string to_string(unsigned int _value) { return Format("%u", _value); }
string to_string(long _value) { return Format("%ld", _value); }
string to_string(unsigned long _value) { return Format("%lu", _value); }
string to_string(long long _value) { return Format("%lld", _value); }
string to_string(unsigned long long _value) { return Format("%llu", _value); }
// std::to_string uses "%f" format for floating point values.
string to_string(float _value) {
  return Format("%f", static_cast<double>(_value));
}
string to_string(double _value) { return Format("%f", _value); }
}  // namespace ozz
