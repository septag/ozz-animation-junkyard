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


#ifndef OZZ_OZZ_BASE_LOG_H_
#define OZZ_OZZ_BASE_LOG_H_

// Upstream ozz includes <cstring> from here, some code relies on it.

#include "platform.h"
#include "ozz/base/utility.h"

// [junkyard] Proposes a logging interface that redirects logs to Junkyard Log
// (Core/Log.h): LogV -> LOG_VERBOSE, Log/Out -> LOG_INFO, Err -> LOG_ERROR.
// This interface adds a logging level functionality (kSilent, kStandard,
// kVerbose), which can be set using ozz::log::SetLevel function.
// Usage conforms to std stream usage, without iostream:
// ozz::log::Log() << "something to log." << 46 << ozz::log::endl;
// Text is buffered and sent to Junkyard as one log entry per line, when
// ozz::log::endl (or '\n' at the end of a string) is streamed, or when the
// logger is destroyed.
// Differences with upstream ozz to be aware of:
// - std::endl/std::hex... manipulators are replaced by ozz::log::endl/hex/dec.
// - There's no std::ostream, so Logger::stream() returns the Logger itself.
// - Lines longer than kMaxLineLength are split into multiple entries.

namespace ozz {
namespace log {

enum Level {
  kSilent,    // No output at all, even errors are muted.
  kStandard,  // Default output level.
  kVerbose,   // Most verbose output level.
};

// Sets the global logging level.
OZZ_BASE_DLL Level SetLevel(Level _level);

// Gets the global logging level.
OZZ_BASE_DLL Level GetLevel();

// Stream manipulators, replacing std::endl, std::hex, std::dec...
enum Manipulator {
  endl,       // Flushes current line.
  flush,      // Flushes current line.
  hex,        // Integers are output in hexadecimal.
  dec,        // Integers are output in decimal (default).
  boolalpha,  // Booleans are output as true/false.
  noboolalpha,  // Booleans are output as 1/0 (default, as std).
};

// Logging output targets, mapped on Junkyard log types.
enum Output {
  kOutVerbose,
  kOutInfo,
  kOutError,
};

// Implements logging base class.
// This class is not intended to be used publicly, it is derived by user
// classes LogV, Log, Out, Err...
class OZZ_BASE_DLL Logger {
 public:
  // Forwards operator << for supported types.
  Logger& operator<<(const char* _str);
  Logger& operator<<(char _c);
  Logger& operator<<(signed char _c);
  Logger& operator<<(unsigned char _c);
  Logger& operator<<(bool _b);
  Logger& operator<<(short _i);
  Logger& operator<<(unsigned short _i);
  Logger& operator<<(int _i);
  Logger& operator<<(unsigned int _i);
  Logger& operator<<(long _i);
  Logger& operator<<(unsigned long _i);
  Logger& operator<<(long long _i);
  Logger& operator<<(unsigned long long _i);
  Logger& operator<<(float _f);
  Logger& operator<<(double _f);
  Logger& operator<<(const void* _ptr);
  Logger& operator<<(Manipulator _m);

  // Any string type that implements c_str(): ozz::string, ozz::fixed_string,
  // or std::string used by offline tools, without depending on their headers.
  template <typename _Str,
            typename = decltype(ozz::declval<const _Str&>().c_str())>
  Logger& operator<<(const _Str& _str) {
    return *this << _str.c_str();
  }

  // Compatibility with upstream code that streams to logger.stream().
  Logger& stream() const { return const_cast<Logger&>(*this); }

  // Float formatting, as std::ostream::precision and fixed format.
  // Default (-1) is std::ostream default ("%g" format).
  int precision(int _precision);
  int precision() const { return precision_; }

  // Is this logger outputting anything (depends on global level).
  bool enabled() const { return enabled_; }

  // Sends buffered text to Junkyard log.
  void Flush();

  // Max number of chars per Junkyard log entry.
  static constexpr int kMaxLineLength = 1024;

 protected:
  // Specifies the output and the minimum level. Logging levels allows to
  // mute the output according to the current global logging level.
  Logger(Output _output, Level _level);

  // Destructor, flushes remaining text.
  ~Logger();

 private:
  // Disables copy and assignment.
  Logger(const Logger&) = delete;
  void operator=(Logger&) = delete;

  void Append(const char* _str, size_t _len);
  void Printf(const char* _fmt, ...);

  Output output_;
  bool enabled_;
  bool hex_;
  bool boolalpha_;
  int precision_;
  size_t length_;
  char buffer_[kMaxLineLength + 1];
};

// Logs verbose output to Junkyard LOG_VERBOSE.
// This is the default logging level.
class OZZ_BASE_DLL LogV : public Logger {
 public:
  LogV();
};

// Logs standard output to Junkyard LOG_INFO.
class OZZ_BASE_DLL Log : public Logger {
 public:
  Log();
};

// Logs output to Junkyard LOG_INFO.
class OZZ_BASE_DLL Out : public Logger {
 public:
  Out();
};

// Logs error to Junkyard LOG_ERROR.
// Note: Junkyard can break on errors (Log::SetSettings(.., breakOnErrors..)).
class OZZ_BASE_DLL Err : public Logger {
 public:
  Err();
};

// RAII helper that sets a fixed float precision on a logger, and restores it
// when going out of scope.
class OZZ_BASE_DLL FloatPrecision {
 public:
  FloatPrecision(const Logger& _logger, int _precision);
  ~FloatPrecision();

 private:
  FloatPrecision(FloatPrecision const&) = delete;
  void operator=(FloatPrecision const&) = delete;

  // Original precision.
  const int precision_;

  // Logger on which original precision must be restored.
  Logger& logger_;
};
}  // namespace log
}  // namespace ozz
#endif  // OZZ_OZZ_BASE_LOG_H_
