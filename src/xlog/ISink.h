#pragma once
// 吸收自 xlog（fmtlog 重构版），详见 include/basekit/xlog/xlog.h。
#include "basekit/xlog/detail/Common.h"

namespace basekit::xlog::detail
{

    class ISink
    {
      public:
        ISink() {}

        virtual ~ISink() {}

        virtual void Sink(LogLevel level, fmt::string_view msg) = 0;

        virtual void SetFlushDelay(int64_t ns) noexcept {}

        virtual void SetFlushLevel(LogLevel flushLevel) noexcept {}

        virtual void SetFlushBufSize(uint32_t bufSize) noexcept {}
    };

}  // namespace basekit::xlog::detail
