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


#include "ozz/base/memory/allocator.h"

#include "Core/Atomic.h"

namespace ozz {
namespace memory {

// [junkyard] ozz default allocator forwards every allocation to a Junkyard
// MemAllocator (Mem::GetDefaultAlloc() by default).
// Junkyard allocators require the alignment to be known at deallocation time,
// whereas ozz Deallocate interface doesn't provide it. So every block is
// prefixed with a small header that stores the original block, the allocator
// that allocated it and the alignment. Storing the allocator allows changing
// the default MemAllocator at any time (ie: after static initialization
// allocations), each block is freed by the allocator that allocated it.
namespace {
struct Header {
  void* block;
  MemAllocator* allocator;
  uint32_t alignment;
};

MemAllocator* g_mem_allocator = nullptr;

inline MemAllocator* GetMemAllocator() {
  return g_mem_allocator ? g_mem_allocator : Mem::GetDefaultAlloc();
}
}  // namespace

class JunkyardAllocator : public Allocator {
 public:
  // Constant initialized, so it's usable during static initialization.
  constexpr JunkyardAllocator() : allocation_count_(0) {}
  ~JunkyardAllocator() override {
    // Leaks are reported, like upstream ozz HeapAllocator did.
    OZZ_ASSERT(Atomic::Load(&allocation_count_) == 0 &&
               "Memory leak detected");
  }

  int count() { return static_cast<int>(Atomic::Load(&allocation_count_)); }

 protected:
  void* Allocate(size_t _size, size_t _alignment) override {
    // Alignment is at least machine alignment. The header is stored in front
    // of the aligned pointer, in an offset that preserves user alignment.
    const uint32_t alignment = Max<uint32_t>(
        static_cast<uint32_t>(_alignment), CONFIG_MACHINE_ALIGNMENT);
    const size_t offset = Align(sizeof(Header), alignment);
    MemAllocator* alloc = GetMemAllocator();
    void* block = alloc->Malloc(_size + offset, alignment);
    if (!block) {
      return nullptr;
    }
    char* aligned = reinterpret_cast<char*>(block) + offset;
    OZZ_ASSERT(IsAligned(aligned, alignment));
    Header* header = reinterpret_cast<Header*>(aligned - sizeof(Header));
    header->block = block;
    header->allocator = alloc;
    header->alignment = alignment;
    Atomic::FetchAdd(&allocation_count_, 1u);
    return aligned;
  }

  void Deallocate(void* _block) override {
    if (_block) {
      const Header* header = reinterpret_cast<const Header*>(
          reinterpret_cast<char*>(_block) - sizeof(Header));
      header->allocator->Free(header->block, header->alignment);
      Atomic::FetchSub(&allocation_count_, 1u);
    }
  }

 private:
  AtomicUint32 allocation_count_;
};

namespace {
JunkyardAllocator g_junkyard_allocator;
Allocator* g_default_allocator = &g_junkyard_allocator;
}  // namespace

Allocator* default_allocator() { return g_default_allocator; }

Allocator* SetDefaulAllocator(Allocator* _allocator) {
  Allocator* previous = g_default_allocator;
  g_default_allocator = _allocator;
  return previous;
}

MemAllocator* SetDefaultMemAllocator(MemAllocator* _alloc) {
  MemAllocator* previous = GetMemAllocator();
  g_mem_allocator = _alloc;
  return previous;
}

MemAllocator* GetDefaultMemAllocator() { return GetMemAllocator(); }

int GetAllocationCount() { return g_junkyard_allocator.count(); }
}  // namespace memory
}  // namespace ozz
