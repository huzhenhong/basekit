#pragma once
// 吸收自 xlog（fmtlog 重构版），详见 include/basekit/xlog/xlog.h。
// 构造/析构及配置方法在 src/xlog/xlog.cpp 中定义（Distribution 为内部实现，不在公开头暴露）。
#include "basekit/xlog/detail/Common.h"
#include "basekit/xlog/detail/SPSCVarQueueOPT.h"
#include "basekit/xlog/detail/TSCNS.h"
#include "basekit/xlog/detail/argutil.h"
#include "basekit/xlog/detail/fmtlogDetail.h"
#include "basekit/xlog/xlog_export.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>

// define BK_XLOG_BLOCK=1 if log statment should be blocked when queue is full, instead of discarding the msg
#ifndef BK_XLOG_BLOCK
    #define BK_XLOG_BLOCK false
#endif

namespace basekit::xlog::detail
{

    class Distribution;

    class fmtlog
    {
      public:
        fmtlog();
        ~fmtlog();

        void setLogFile(const char* filename, bool truncate = false);

        void setLogFile(FILE* fp, bool manageFp);

        void setFlushDelay(int64_t ns) noexcept;

        void flushOn(LogLevel flushLogLevel) noexcept;

        void setFlushBufSize(uint32_t bytes) noexcept;

        void closeLogFile() noexcept;

        void poll(bool forceFlush = false);

        void preallocate() noexcept;

        void SetHeaderPattern(const char* pPattern);

        void setThreadName(const char* name) noexcept;

        inline void setLogLevel(LogLevel logLevel) noexcept
        {
            m_level = logLevel;
        }

        inline LogLevel getLogLevel() noexcept
        {
            return m_level;
        }

        inline bool IsForbidLevel(LogLevel logLevel) noexcept
        {
#ifdef BK_XLOG_NO_CHECK_LEVEL
            return false;
#else
            return logLevel < m_level;
#endif
        }


        template<typename... Args>
        inline void Log(uint32_t&                                        logId,
                        int64_t                                          tsc,
                        const char*                                      location,
                        const char*                                      funcName,
                        LogLevel                                         level,   // 引用反而慢
                        fmt::format_string<fmt::remove_cvref_t<Args>...> format,  // fmt::remove_cvref_t<Args>... 为去除const 以及引用
                        Args&&... args) noexcept
        {
            if (level < m_level) return;

            if (!logId)  // logId 是局部静态变量的引用，任何一条日志首次运行到这里时 logId 均为 0，也就是一定会执行下面的注册流程
            {
                // 去除命名参数，不对命名参数重排序
                auto unnamedFmtStr = UnNameFormat<false>(fmt::string_view(format), nullptr, args...);

                // FormatTo<Args...> 是利用 Args... 作为模版参数先实例化一个函数，函数里面做 DecodeArgs 的时候会用到 Args...
                fmtlogDetailWrapper::impl.RegisterLogInfo(logId, Format<Args...>, location, funcName, level, unnamedFmtStr);
            }


            // cstring 需要手动释放内存，因为归根结底就是个指针
            constexpr size_t num_cstring = CountBools<IsCstring<Args>()...>();  // 计算有多少个 cstring 类型的参数
            size_t           cstringSizes[std::max(num_cstring, (size_t)1)];    // 需要保证 cstringSizes 不为空，这块代码逻辑应该还有优化空间

            // 从第一个参数开始判断，cstringSizes 记录所有 cstring 类型参数的长度
            uint32_t         alloc_size = 8 + (uint32_t)GetArgSize<0>(cstringSizes, args...);  // 这里的 8 是用来放时间戳的，GetArgSize 计算所有参数需要的内存
            do
            {
                if (auto header = fmtlogDetailWrapper::impl.AllocMsg(alloc_size))
                {
                    // 第一个 blank 记录着 logId 和 msg 大小
                    header->logId = logId;

                    // 写入时戳
                    char* pOut      = (char*)(header + 1);
                    *(int64_t*)pOut = tsc;
                    pOut += 8;

                    // 写入参数
                    EncodeArgs<0>(cstringSizes, pOut, std::forward<Args>(args)...);

                    // 移动写入指针位置
                    header->Push(alloc_size);

                    break;
                }
            } while (BK_XLOG_BLOCK);  // 是否阻塞当前线程直到 push 成功
        }


        // logOnce 就是没有了 id, 不会重复利用之前的资源
        template<typename... Args>
        inline void LogOnce(const char*                 location,
                            LogLevel                    level,
                            fmt::format_string<Args...> format,
                            Args&&... args)
        {
            fmt::string_view sv(format);
            auto&&           fmt_args   = fmt::make_format_args(args...);
            uint32_t         fmt_size   = FormattedSize(sv, fmt_args);
            uint32_t         alloc_size = 8 + 8 + fmt_size;  // 时戳 + 位置 + 格式化数据
            do
            {
                if (auto header = fmtlogDetailWrapper::impl.AllocMsg(alloc_size))
                {
                    // 高位哨兵：注册日志点的 logId 从 0 递增，与级别值会冲突，
                    // once 消息用最高位标记，处理时走无注册信息的 once 分支
                    header->logId = 0x80000000u | (uint32_t)level;
                    char* out     = (char*)(header + 1);  // 跳过消息头

                    *(int64_t*)out = TimeStampCounterWrapper::impl.Rdtsc();
                    out += 8;
                    *(const char**)out = location;
                    out += 8;
                    VformatTo(out, fmt_size, sv, fmt_args);
                    header->Push(alloc_size);
                    break;
                }
            } while (BK_XLOG_BLOCK);
        }

      private:
        volatile LogLevel             m_level = INF;

        std::unique_ptr<Distribution> m_distributionUptr = nullptr;
    };


    struct BK_XLOG_EXPORT fmtlogWrapper
    {
        // C++11 后定义static变量多线程安全, 本质上来说应该是原子操作
        static fmtlog impl;  // 只是内部声明(并未分配内存), 所以需要外部再次定义(分配内存)
    };

}  // namespace basekit::xlog::detail
