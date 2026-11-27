// 吸收自 xlog（fmtlog 重构版），详见 include/basekit/xlog/xlog.h。
#include "Distribution.h"

#include <cstdio>

namespace basekit::xlog::detail
{

    Distribution::Distribution()
        : m_fileSinkSptr(std::make_shared<FileSink>(stdout, false))
    {
    }

    Distribution::~Distribution()
    {
    }

    void Distribution::setLogFile(const char* filename, bool truncate)
    {
        // 旧 sink（可能是文件）析构时会落盘关闭
        m_fileSinkSptr = std::make_shared<FileSink>(filename, truncate);
    }

    void Distribution::setLogFile(FILE* fp, bool manageFp)
    {
        m_fileSinkSptr = std::make_shared<FileSink>(fp, manageFp);
    }

    void Distribution::SetFlushDelay(int64_t ns) noexcept
    {
        m_fileSinkSptr->SetFlushDelay(ns);
    }

    void Distribution::SetFlushLevel(LogLevel flushLevel) noexcept
    {
        m_fileSinkSptr->SetFlushLevel(flushLevel);
    }

    void Distribution::SetFlushBufSize(uint32_t bufSize) noexcept
    {
        m_fileSinkSptr->SetFlushBufSize(bufSize);
    }

    void Distribution::closeLogFile() noexcept
    {
        // 旧 sink 析构时会把缓冲落盘并关闭文件，然后回到标准输出
        m_fileSinkSptr = std::make_shared<FileSink>(stdout, false);
    }

    void Distribution::LogCB(int64_t          ns,
                             LogLevel         level,
                             fmt::string_view location,
                             fmt::string_view funcname,
                             fmt::string_view threadName,
                             fmt::string_view msg,
                             size_t           bodyOffSet)
    {
        m_fileSinkSptr->Sink(level, msg);
    }

}  // namespace basekit::xlog::detail
