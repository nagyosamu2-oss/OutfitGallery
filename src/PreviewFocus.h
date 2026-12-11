#pragma once
#include <atomic>
#include <cstdint>

// Optional read-only API: zero means no live preview. No game pointers escape.
namespace Gallery::PreviewFocus {
inline std::atomic<std::uint32_t> target{};
inline void Set(std::uint32_t id) noexcept { target.store(id,std::memory_order_release); }
inline void Clear() noexcept { Set(0); }
inline std::uint32_t Get() noexcept { return target.load(std::memory_order_acquire); }
}
