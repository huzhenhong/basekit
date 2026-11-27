#pragma once
// 吸收自 xlog（fmtlog 重构版），详见 include/basekit/xlog/xlog.h。
// 原 WIP 版本：默认 sink 截断 CWD 下 fmtlog.txt、setLogFile/SetFlushDelay 等为空桩，
// 此处改为默认输出 stdout，并补齐实现。
#include "FileSink.h"
#include "ISink.h"
#include "basekit/xlog/detail/Common.h"

#include <memory>

namespace basekit::xlog::detail
{

    class Distribution
    {
      public:
        Distribution();
        ~Distribution();

        void setLogFile(const char* filename, bool truncate = false);

        void setLogFile(FILE* fp, bool manageFp);

        void SetFlushDelay(int64_t ns) noexcept;

        void SetFlushLevel(LogLevel flushLevel) noexcept;

        void SetFlushBufSize(uint32_t bufSize) noexcept;

        // 落盘并切回 stdout
        void closeLogFile() noexcept;

        void LogCB(int64_t          ns,
                   LogLevel         level,
                   fmt::string_view location,
                   fmt::string_view funcname,
                   fmt::string_view threadName,
                   fmt::string_view msg,
                   size_t           bodyOffSet);

      private:
        std::shared_ptr<ISink> m_fileSinkSptr = nullptr;
    };

}  // namespace basekit::xlog::detail
