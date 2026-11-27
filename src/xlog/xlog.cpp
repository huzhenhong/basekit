// 吸收自 xlog（fmtlog 重构版），详见 include/basekit/xlog/xlog.h。
// 单例静态成员必须与构造顺序相关的对象定义在同一个编译单元中：
// fmtlogDetail 先于 fmtlog 构造（fmtlog 构造时会用到它），TimeStampCounter 仅为 POD 存储。
#include "basekit/xlog/detail/fmtlogDetail.h"
#include "Distribution.h"
#include "basekit/xlog/detail/TSCNS.h"
#include "basekit/xlog/detail/fmtlog.h"
#include "basekit/xlog/xlog.h"

#include <cstdio>

namespace basekit::xlog::detail
{

    // 按顺序构造
    FAST_THREAD_LOCAL ThreadBuffer* fmtlogDetail::m_pThreadBuffer;  // 外部定义
    fmtlogDetail                    fmtlogDetailWrapper::impl;      // 外部定义
    fmtlog                          fmtlogWrapper::impl;            // 外部定义
    TimeStampCounter                TimeStampCounterWrapper::impl;  // 外部定义


    fmtlog::fmtlog()
    {
        m_distributionUptr = std::make_unique<Distribution>();

        fmtlogDetailWrapper::impl.SetLogCB([this](auto&& PH1,
                                                  auto&& PH2,
                                                  auto&& PH3,
                                                  auto&& PH4,
                                                  auto&& PH5,
                                                  auto&& PH6,
                                                  auto&& PH7)
                                           { m_distributionUptr->LogCB(std::forward<decltype(PH1)>(PH1),
                                                                       std::forward<decltype(PH2)>(PH2),
                                                                       std::forward<decltype(PH3)>(PH3),
                                                                       std::forward<decltype(PH4)>(PH4),
                                                                       std::forward<decltype(PH5)>(PH5),
                                                                       std::forward<decltype(PH6)>(PH6),
                                                                       std::forward<decltype(PH7)>(PH7)); },
                                           LogLevel::DBG);

        fmtlogDetailWrapper::impl.startPollingThread(1000'000'000);
    }

    fmtlog::~fmtlog()
    {
        fmtlogDetailWrapper::impl.stopPollingThread();
        // 残余日志必须在这里处理完：此时 Distribution（成员）尚未析构，
        // 放到 ~fmtlogDetail 里会经 LogCB 访问已销毁的 sink
        fmtlogDetailWrapper::impl.Poll(true);
    }

    void fmtlog::setLogFile(const char* filename, bool truncate)
    {
        m_distributionUptr->setLogFile(filename, truncate);
    }

    void fmtlog::setLogFile(FILE* fp, bool manageFp)
    {
        m_distributionUptr->setLogFile(fp, manageFp);
    }

    void fmtlog::setFlushDelay(int64_t ns) noexcept
    {
        m_distributionUptr->SetFlushDelay(ns);
    }

    void fmtlog::flushOn(LogLevel flushLogLevel) noexcept
    {
        m_distributionUptr->SetFlushLevel(flushLogLevel);
    }

    void fmtlog::setFlushBufSize(uint32_t bytes) noexcept
    {
        m_distributionUptr->SetFlushBufSize(bytes);
    }

    void fmtlog::closeLogFile() noexcept
    {
        m_distributionUptr->closeLogFile();
    }

    void fmtlog::poll(bool forceFlush)
    {
        fmtlogDetailWrapper::impl.Poll(forceFlush);
    }

    void fmtlog::preallocate() noexcept
    {
        fmtlogDetailWrapper::impl.PreAllocate();
    }

    void fmtlog::SetHeaderPattern(const char* pPattern)
    {
        fmtlogDetailWrapper::impl.SetHeaderPattern(pPattern);
    }

    void fmtlog::setThreadName(const char* name) noexcept
    {
        fmtlogDetailWrapper::impl.SetThreadName(name);
    }

}  // namespace basekit::xlog::detail

namespace basekit::xlog
{

    namespace
    {

        detail::LogLevel to_detail_level(Level level) noexcept
        {
            return static_cast<detail::LogLevel>(static_cast<std::uint8_t>(level));
        }

        Level from_detail_level(detail::LogLevel level) noexcept
        {
            return static_cast<Level>(static_cast<std::uint8_t>(level));
        }

    }  // namespace


    void set_level(Level level) noexcept
    {
        detail::fmtlogWrapper::impl.setLogLevel(to_detail_level(level));
    }

    Level get_level() noexcept
    {
        return from_detail_level(detail::fmtlogWrapper::impl.getLogLevel());
    }

    void set_log_file(const char* filename, bool truncate)
    {
        detail::fmtlogWrapper::impl.setLogFile(filename, truncate);
    }

    void close_log_file() noexcept
    {
        detail::fmtlogWrapper::impl.closeLogFile();
    }

    void set_header_pattern(const char* pattern)
    {
        detail::fmtlogWrapper::impl.SetHeaderPattern(pattern);
    }

    void set_flush_delay(std::int64_t delay_ns) noexcept
    {
        detail::fmtlogWrapper::impl.setFlushDelay(delay_ns);
    }

    void flush_on(Level level) noexcept
    {
        detail::fmtlogWrapper::impl.flushOn(to_detail_level(level));
    }

    void set_flush_buf_size(std::uint32_t bytes) noexcept
    {
        detail::fmtlogWrapper::impl.setFlushBufSize(bytes);
    }

    void set_thread_name(const char* name) noexcept
    {
        detail::fmtlogWrapper::impl.setThreadName(name);
    }

    void poll(bool force_flush)
    {
        detail::fmtlogWrapper::impl.poll(force_flush);
    }

    void preallocate()
    {
        detail::fmtlogWrapper::impl.preallocate();
    }

}  // namespace basekit::xlog
