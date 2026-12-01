#ifndef ARENA_H_
#define ARENA_H_

#include "Support/Allocator.h"
#include <cstddef>
#include <cstdint>
#include <cstdlib>

namespace silc {

class ArenaAllocator {
  std::byte *base_ = nullptr;
  std::byte *cur_ = nullptr;
  std::byte *committed_ = nullptr;
  std::byte *end_ = nullptr;
  std::size_t commit_step_;

  void *commitAllocate(std::size_t bytes, std::size_t alignment);

public:
  explicit ArenaAllocator(std::size_t reserve_bytes = 1024ULL * 1024 * 1024,
                          std::size_t commit_step = 64 * 1024) noexcept;
  ~ArenaAllocator() noexcept;

  ArenaAllocator(const ArenaAllocator &) = delete;
  ArenaAllocator &operator=(const ArenaAllocator &) = delete;

  ArenaAllocator(ArenaAllocator &&other) noexcept;
  ArenaAllocator &operator=(ArenaAllocator &&other) noexcept;

  [[nodiscard]] void *allocate(std::size_t bytes, std::size_t alignment) {
    if (bytes == 0)
      report_bad_alloc();

    auto current = reinterpret_cast<std::uintptr_t>(cur_);
    auto offset = align_up(current, alignment);
    auto padding = offset - current;

    if (static_cast<std::size_t>(committed_ - cur_) >= padding + bytes) {
      void *ptr = cur_ + padding;
      cur_ = reinterpret_cast<std::byte *>(offset);
      return ptr;
    }

    return commitAllocate(bytes, alignment);
  }

  void deallocate(void *, std::size_t, std::size_t) noexcept {}
  void reset() noexcept { cur_ = base_; }
};

} // namespace silc
#endif
