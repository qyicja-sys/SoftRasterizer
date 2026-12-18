#pragma once
#include <chrono>
#include <cstdint>

namespace perf {
struct Stats {
    double frame{}, shadow{}, geometry{}, ao{}, blur{}, color{};
    std::uint64_t input{}, clipped{}, culled{}, rasterized{}, tested{}, covered{},
                  rejected{}, shaded{}, valid{}, samples{}, offscreen{};
};
#ifdef RENDER_BENCH
inline Stats stats;
inline char level = 'G';
inline constexpr bool enabled = true;
#else
inline constexpr char level = 'G';
inline constexpr bool enabled = false;
inline Stats stats;
#endif

struct Timer {
    using Clock = std::chrono::steady_clock;
    double& elapsed;
    Clock::time_point start;
    explicit Timer(double& ms) : elapsed(ms) {
        if constexpr (enabled) start = Clock::now();
    }
    ~Timer() {
        if constexpr (enabled)
            elapsed += std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    }
    Timer(const Timer&) = delete;
};
}
