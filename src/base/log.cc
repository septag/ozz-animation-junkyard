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


#include "ozz/base/log.h"

#include <stdarg.h>

#include "Core/Log.h"
#include "Core/StringUtil.h"

namespace ozz {
namespace log {

namespace {
// Default log level.
Level log_level = kStandard;
}  // namespace

Level SetLevel(Level _level) {
  const Level previous_level = log_level;
  log_level = _level;
  return previous_level;
}

Level GetLevel() { return log_level; }

LogV::LogV() : Logger(kOutVerbose, kVerbose) {}

Log::Log() : Logger(kOutInfo, kStandard) {}

Out::Out() : Logger(kOutInfo, kStandard) {}

Err::Err() : Logger(kOutError, kStandard) {}

Logger::Logger(Output _output, Level _level)
    : output_(_output),
      enabled_(_level <= GetLevel()),
      hex_(false),
      boolalpha_(false),
      precision_(-1),
      length_(0) {
  buffer_[0] = 0;
}

Logger::~Logger() { Flush(); }

void Logger::Flush() {
  if (!enabled_ || length_ == 0) {
    return;
  }
  buffer_[length_] = 0;
  // Junkyard adds its own line ending.
  switch (output_) {
    case kOutVerbose:
      ::Log::_private::PrintVerbose(0, nullptr, 0, "%s", buffer_);
      break;
    case kOutInfo:
      ::Log::_private::PrintInfo(0, nullptr, 0, "%s", buffer_);
      break;
    case kOutError:
      ::Log::_private::PrintError(0, nullptr, 0, "%s", buffer_);
      break;
  }
  length_ = 0;
  buffer_[0] = 0;
}

void Logger::Append(const char* _str, size_t _len) {
  if (!enabled_) {
    return;
  }
  for (size_t i = 0; i < _len; ++i) {
    const char c = _str[i];
    if (c == '\n') {
      // A new line is a flush. Empty lines are kept as a single space so
      // Junkyard doesn't discard them.
      if (length_ == 0) {
        buffer_[length_++] = ' ';
      }
      Flush();
      continue;
    }
    if (length_ == static_cast<size_t>(kMaxLineLength)) {
      Flush();
    }
    buffer_[length_++] = c;
  }
}

void Logger::Printf(const char* _fmt, ...) {
  if (!enabled_) {
    return;
  }
  char text[128];
  va_list args;
  va_start(args, _fmt);
  const uint32 len = Str::PrintFmtArgs(text, sizeof(text), _fmt, args);
  va_end(args);
  Append(text, Min<uint32>(len, sizeof(text) - 1));
}

Logger& Logger::operator<<(const char* _str) {
  if (_str) {
    Append(_str, Str::Len(_str));
  } else {
    Append("(null)", 6);
  }
  return *this;
}

Logger& Logger::operator<<(char _c) {
  Append(&_c, 1);
  return *this;
}

Logger& Logger::operator<<(signed char _c) {
  return *this << static_cast<char>(_c);
}

Logger& Logger::operator<<(unsigned char _c) {
  return *this << static_cast<char>(_c);
}

Logger& Logger::operator<<(bool _b) {
  if (boolalpha_) {
    return *this << (_b ? "true" : "false");
  }
  return *this << (_b ? 1 : 0);
}

Logger& Logger::operator<<(short _i) { return *this << static_cast<int>(_i); }

Logger& Logger::operator<<(unsigned short _i) {
  return *this << static_cast<unsigned int>(_i);
}

Logger& Logger::operator<<(int _i) {
  if (hex_) {
    Printf("%x", static_cast<unsigned int>(_i));
  } else {
    Printf("%d", _i);
  }
  return *this;
}

Logger& Logger::operator<<(unsigned int _i) {
  Printf(hex_ ? "%x" : "%u", _i);
  return *this;
}

Logger& Logger::operator<<(long _i) {
  return *this << static_cast<long long>(_i);
}

Logger& Logger::operator<<(unsigned long _i) {
  return *this << static_cast<unsigned long long>(_i);
}

Logger& Logger::operator<<(long long _i) {
  if (hex_) {
    Printf("%llx", static_cast<unsigned long long>(_i));
  } else {
    Printf("%lld", _i);
  }
  return *this;
}

Logger& Logger::operator<<(unsigned long long _i) {
  Printf(hex_ ? "%llx" : "%llu", _i);
  return *this;
}

Logger& Logger::operator<<(float _f) {
  return *this << static_cast<double>(_f);
}

Logger& Logger::operator<<(double _f) {
  if (precision_ < 0) {
    Printf("%g", _f);  // Matches std::ostream default format.
  } else {
    Printf("%.*f", precision_, _f);
  }
  return *this;
}

Logger& Logger::operator<<(const void* _ptr) {
  Printf("%p", _ptr);
  return *this;
}

Logger& Logger::operator<<(Manipulator _m) {
  switch (_m) {
    case endl:
      if (length_ == 0) {
        Append(" ", 1);  // Keeps empty lines.
      }
      Flush();
      break;
    case flush:
      Flush();
      break;
    case hex:
      hex_ = true;
      break;
    case dec:
      hex_ = false;
      break;
    case boolalpha:
      boolalpha_ = true;
      break;
    case noboolalpha:
      boolalpha_ = false;
      break;
  }
  return *this;
}

int Logger::precision(int _precision) {
  const int previous = precision_;
  precision_ = _precision;
  return previous;
}

FloatPrecision::FloatPrecision(const Logger& _logger, int _precision)
    : precision_(_logger.stream().precision(_precision)),
      logger_(_logger.stream()) {}

FloatPrecision::~FloatPrecision() { logger_.precision(precision_); }

}  // namespace log
}  // namespace ozz
