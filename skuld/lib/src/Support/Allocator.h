#ifndef ALLOCATOR_H_
#define ALLOCATOR_H_

#include <concepts>
#include <cstddef>
#include <cstdio>

#define align_up(val, align) (((val) + (align) - 1) & ~ ((align) - 1))

#define report_bad_alloc()                                                     \
  do {                                                                         \
    std::fprintf(stderr, "%s:%d: %s\nFATAL: bad_alloc\n", __FILE__, __LINE__,  \
                 __func__);                                                    \
    std::abort();                                                              \
  } while (0)

namespace skuld {

template <typename A>
concept Allocator =
    requires(A &alloc, void *ptr, std::size_t bytes, std::size_t align) {
      { alloc.allocate(bytes, align) } noexcept -> std::same_as<void *>;
      { alloc.deallocate(ptr) } noexcept -> std::same_as<void>;
    };

} // namespace skuld

#endif
