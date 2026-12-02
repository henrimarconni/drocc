#include "Support/Allocator.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <sys/mman.h>
#include <unistd.h>
#endif

#include "Support/Arena.h"

namespace skuld {

namespace {
std::size_t os_page_size() noexcept {
#ifdef _WIN32
  SYSTEM_INFO info;
  GetSystemInfo(&info);
  return info.dwPageSize;
#else
  static const std::size_t page_sz =
      static_cast<std::size_t>(sysconf(_SC_PAGESIZE));
  return page_sz;
#endif
}
} // namespace

ArenaAllocator::ArenaAllocator(std::size_t reserve_bytes,
                               std::size_t commit_step) noexcept {
  std::size_t page_sz = os_page_size();
  reserve_bytes = align_up(reserve_bytes, page_sz);
  commit_step_ = align_up(std::max(commit_step, page_sz), page_sz);

#if defined(_WIN32)
  void *mem = VirtualAlloc(nullptr, reserve_bytes, MEM_RESERVE, PAGE_NOACCESS);
  if (!mem)
    report_bad_alloc();
#else
  void *mem = ::mmap(nullptr, reserve_bytes, PROT_NONE,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (mem == MAP_FAILED)
    report_bad_alloc();
#endif

  base_ = static_cast<std::byte *>(mem);
  cur_ = base_;
  committed_ = base_;
  end_ = base_ + reserve_bytes;
}

ArenaAllocator::ArenaAllocator(ArenaAllocator &&other) noexcept
    : base_(std::exchange(other.base_, nullptr)),
      cur_(std::exchange(other.cur_, nullptr)),
      committed_(std::exchange(other.committed_, nullptr)),
      end_(std::exchange(other.end_, nullptr)),
      commit_step_(other.commit_step_) {}

ArenaAllocator::~ArenaAllocator() noexcept {
  if (!base_)
    return;
#if defined(_WIN32)
  VirtualFree(base_, 0, MEM_RELEASE);
#else
  munmap(base_, static_cast<std::size_t>(end_ - base_));
#endif
}

void *ArenaAllocator::commitAllocate(std::size_t bytes, std::size_t alignment) {
  std::uintptr_t current = reinterpret_cast<std::uintptr_t>(cur_);
  std::size_t padding = (-current) & (alignment - 1);

  if (static_cast<std::size_t>(end_ - cur_) < padding + bytes)
    report_bad_alloc();

  std::byte *new_cur = cur_ + padding + bytes;

  std::size_t needed_commit_offset =
      align_up(static_cast<std::size_t>(new_cur - base_), commit_step_);

  std::byte *new_committed = std::min(base_ + needed_commit_offset, end_);

  std::size_t bytes_to_commit =
      static_cast<std::size_t>(new_committed - committed_);

  if (bytes_to_commit > 0) {
#if defined(_WIN32)
    if (!VirtualAlloc(committed_, bytes_to_commit, MEM_COMMIT, PAGE_READWRITE))
      report_bad_alloc();
#else
    if (mprotect(committed_, bytes_to_commit, PROT_READ | PROT_WRITE) != 0)
      report_bad_alloc();
#endif
    committed_ = new_committed;
  }

  void* ptr = cur_ + padding;
  cur_ = new_cur;
  return ptr;
}

} // namespace skuld
