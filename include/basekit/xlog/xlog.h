#pragma once

// basekit::xlog — 超低延迟异步日志组件，吸收自 xlog 项目（MengRao/fmtlog 的重构版）。
//
// 设计要点：
//   - 调用线程只做参数二进制编码并写入本线程无锁队列（每线程 1MB SPSC 环形队列），
//     单个后台线程解码并延迟格式化，热路径开销约 10~30ns；
//   - 每个日志调用点持有局部静态 logId，首次执行注册格式串/位置/函数名/级别，之后只入参；
//   - 时间戳使用 TSC（rdtsc），后台线程持续校准，按时间戳小顶堆归并保证全局时序有序；
//   - 仅支持 x86/x64（依赖 rdtsc）。
//
// 用法：
//   #include <basekit/xlog/xlog.h>
//   basekit::xlog::set_level(basekit::xlog::Level::debug);
//   BK_XLOG_INFO("x = {}, y = {}", 1, 2.0);
//   BK_XLOG_WARNING_LIMIT(std::chrono::seconds(1).count(), "rate limited: {}", i);
//
// 格式串语法与 {fmt} 一致（编译期检查）；公开头依赖 basekit::fmt（bk_fmt.h），
// 与 basekit 现有的 fmt 直通组件架构一致。

#include "basekit/xlog/xlog_export.h"

#include "basekit/ext/bk_fmt.h"
#include "basekit/xlog/detail/fmtlog.h"

#include <atomic>
#include <cstdint>

#define BK_XLOG_LEVEL_DEBUG 0
#define BK_XLOG_LEVEL_INFO 1
#define BK_XLOG_LEVEL_WARNING 2
#define BK_XLOG_LEVEL_ERROR 3
#define BK_XLOG_LEVEL_OFF 4

// define BK_XLOG_ACTIVE_LEVEL to turn off low log level in compile time
#ifndef BK_XLOG_ACTIVE_LEVEL
    #define BK_XLOG_ACTIVE_LEVEL BK_XLOG_LEVEL_DEBUG
#endif

namespace basekit::xlog
{

    enum class Level : std::uint8_t
    {
        debug,
        info,
        warning,
        error,
        off,
    };

    // 运行时级别过滤（默认 info），编译期裁剪见 BK_XLOG_ACTIVE_LEVEL
    BK_XLOG_EXPORT void          set_level(Level level) noexcept;
    BK_XLOG_EXPORT Level         get_level() noexcept;

    // 日志输出目标：默认 stdout；set_log_file 切换到文件（truncate 为真则截断）
    BK_XLOG_EXPORT void          set_log_file(const char* filename, bool truncate = false);
    BK_XLOG_EXPORT void          close_log_file() noexcept;

    // 头部样式，占位符：{a b C Y m d t F f e S M H l s g func} 及 {Ymd HMS HMSe HMSf HMSF YmdHMS ...}
    // 默认 "{YmdHMSF} {s:<16} {func} {l} [{t:<6}] "
    BK_XLOG_EXPORT void          set_header_pattern(const char* pattern);

    // 落盘策略：延迟 flush（ns）、达到级别的日志立即 flush、缓冲上限（字节）
    BK_XLOG_EXPORT void          set_flush_delay(std::int64_t delay_ns) noexcept;
    BK_XLOG_EXPORT void          flush_on(Level level) noexcept;
    BK_XLOG_EXPORT void          set_flush_buf_size(std::uint32_t bytes) noexcept;

    // 为当前线程命名（显示在 {t} 占位符），并预分配该线程的日志队列
    BK_XLOG_EXPORT void          set_thread_name(const char* name) noexcept;

    // 手动触发一次队列处理（后台线程默认每 1s 轮询一次）
    BK_XLOG_EXPORT void          poll(bool force_flush = false);
    BK_XLOG_EXPORT void          preallocate();

}  // namespace basekit::xlog

// ---------------------------------------------------------------------------
// 日志宏：格式串语法与 {fmt} 一致，参数延迟到后台线程格式化。
// ONCE 变体：每个调用点只输出一次；LIMIT 变体：同一调用点限频（min_interval 单位 ns）。
// ---------------------------------------------------------------------------

#define BK_XLOG_S1(x) #x
#define BK_XLOG_S2(x) BK_XLOG_S1(x)
#define BK_XLOG_LOCATION __FILE__ ":" BK_XLOG_S2(__LINE__)

#define BK_XLOG_DETAIL_NS ::basekit::xlog::detail

// 注意这里 logId 是局部静态变量，所以同一条日志只会初始化一次
// 先判断日志级别应该是防止 log 和 Rdtsc 调用的开销
#define BK_XLOG(level, format, ...)                                             \
    do                                                                          \
    {                                                                           \
        if (BK_XLOG_DETAIL_NS::fmtlogWrapper::impl.IsForbidLevel(level))        \
            break;                                                              \
                                                                                \
        static uint32_t logId = 0;                                              \
                                                                                \
        BK_XLOG_DETAIL_NS::fmtlogWrapper::impl.Log(logId,                       \
                                BK_XLOG_DETAIL_NS::TimeStampCounterWrapper::impl.Rdtsc(), \
                                BK_XLOG_LOCATION,                               \
                                __FUNCTION__,                                   \
                                level,                                          \
                                format,                                         \
                                ##__VA_ARGS__);                                 \
    } while (0)

#define BK_XLOG_LIMIT(min_interval, level, format, ...)                                        \
    do                                                                                         \
    {                                                                                          \
        if (BK_XLOG_DETAIL_NS::fmtlogWrapper::impl.IsForbidLevel(level))                       \
            break;                                                                             \
                                                                                               \
        static int64_t limitNs = 0;                                                            \
        int64_t        tsc     = BK_XLOG_DETAIL_NS::TimeStampCounterWrapper::impl.Rdtsc();     \
        int64_t        ns      = BK_XLOG_DETAIL_NS::TimeStampCounterWrapper::impl.Tsc2ns(tsc); \
        if (ns < limitNs)                                                                      \
            break;                                                                             \
                                                                                               \
        static uint32_t logId = 0;                                                             \
        limitNs               = ns + min_interval;                                             \
        BK_XLOG_DETAIL_NS::fmtlogWrapper::impl.Log(logId, tsc, BK_XLOG_LOCATION, __FUNCTION__, level, format, ##__VA_ARGS__); \
    } while (0)

#define BK_XLOG_ONCE(level, format, ...)                                        \
    do                                                                          \
    {                                                                           \
        if (BK_XLOG_DETAIL_NS::fmtlogWrapper::impl.IsForbidLevel(level))        \
            break;                                                              \
        static std::atomic<bool> logged{false};                                \
        if (logged.exchange(true)) break;                                      \
                                                                               \
        BK_XLOG_DETAIL_NS::fmtlogWrapper::impl.LogOnce(BK_XLOG_LOCATION,        \
                                                       level,                   \
                                                       format,                  \
                                                       ##__VA_ARGS__);          \
    } while (0)


#if BK_XLOG_ACTIVE_LEVEL <= BK_XLOG_LEVEL_DEBUG
    #define BK_XLOG_DEBUG(format, ...) BK_XLOG(BK_XLOG_DETAIL_NS::DBG, format, ##__VA_ARGS__)
    #define BK_XLOG_DEBUG_ONCE(format, ...) BK_XLOG_ONCE(BK_XLOG_DETAIL_NS::DBG, format, ##__VA_ARGS__)
    #define BK_XLOG_DEBUG_LIMIT(min_interval, format, ...) BK_XLOG_LIMIT(min_interval, BK_XLOG_DETAIL_NS::DBG, format, ##__VA_ARGS__)
#else
    #define BK_XLOG_DEBUG(format, ...) (void)0
    #define BK_XLOG_DEBUG_ONCE(format, ...) (void)0
    #define BK_XLOG_DEBUG_LIMIT(min_interval, format, ...) (void)0
#endif

#if BK_XLOG_ACTIVE_LEVEL <= BK_XLOG_LEVEL_INFO
    #define BK_XLOG_INFO(format, ...) BK_XLOG(BK_XLOG_DETAIL_NS::INF, format, ##__VA_ARGS__)
    #define BK_XLOG_INFO_ONCE(format, ...) BK_XLOG_ONCE(BK_XLOG_DETAIL_NS::INF, format, ##__VA_ARGS__)
    #define BK_XLOG_INFO_LIMIT(min_interval, format, ...) BK_XLOG_LIMIT(min_interval, BK_XLOG_DETAIL_NS::INF, format, ##__VA_ARGS__)
#else
    #define BK_XLOG_INFO(format, ...) (void)0
    #define BK_XLOG_INFO_ONCE(format, ...) (void)0
    #define BK_XLOG_INFO_LIMIT(min_interval, format, ...) (void)0
#endif

#if BK_XLOG_ACTIVE_LEVEL <= BK_XLOG_LEVEL_WARNING
    #define BK_XLOG_WARNING(format, ...) BK_XLOG(BK_XLOG_DETAIL_NS::WRN, format, ##__VA_ARGS__)
    #define BK_XLOG_WARNING_ONCE(format, ...) BK_XLOG_ONCE(BK_XLOG_DETAIL_NS::WRN, format, ##__VA_ARGS__)
    #define BK_XLOG_WARNING_LIMIT(min_interval, format, ...) BK_XLOG_LIMIT(min_interval, BK_XLOG_DETAIL_NS::WRN, format, ##__VA_ARGS__)
#else
    #define BK_XLOG_WARNING(format, ...) (void)0
    #define BK_XLOG_WARNING_ONCE(format, ...) (void)0
    #define BK_XLOG_WARNING_LIMIT(min_interval, format, ...) (void)0
#endif

#if BK_XLOG_ACTIVE_LEVEL <= BK_XLOG_LEVEL_ERROR
    #define BK_XLOG_ERROR(format, ...) BK_XLOG(BK_XLOG_DETAIL_NS::ERR, format, ##__VA_ARGS__)
    #define BK_XLOG_ERROR_ONCE(format, ...) BK_XLOG_ONCE(BK_XLOG_DETAIL_NS::ERR, format, ##__VA_ARGS__)
    #define BK_XLOG_ERROR_LIMIT(min_interval, format, ...) BK_XLOG_LIMIT(min_interval, BK_XLOG_DETAIL_NS::ERR, format, ##__VA_ARGS__)
#else
    #define BK_XLOG_ERROR(format, ...) (void)0
    #define BK_XLOG_ERROR_ONCE(format, ...) (void)0
    #define BK_XLOG_ERROR_LIMIT(min_interval, format, ...) (void)0
#endif
