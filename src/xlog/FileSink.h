#pragma once
// 吸收自 xlog（fmtlog 重构版），详见 include/basekit/xlog/xlog.h。
// 修复：m_flushLevel 原先未初始化（垃圾值比较）；新增 FILE* 构造以支持 stdout 默认输出。
#include "ISink.h"
#include "basekit/xlog/detail/TSCNS.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>

namespace basekit::xlog::detail
{

    class FileSink : public ISink
    {
      public:
        FileSink(const char* filename, bool truncate)
        {
            Open(filename, truncate);
        }

        // 用于 stdout/stderr 等外部管理的 FILE*（manageFp 为 false 时不负责关闭）
        FileSink(FILE* fp, bool manageFp)
            : m_outputFp(fp)
            , m_isManageFp(manageFp)
        {
            m_flushLevel = DBG;
            m_fpos       = fp ? ftell(fp) : 0;
        }

        ~FileSink()
        {
            Close();
        }

        void Sink(LogLevel level, fmt::string_view msg) override
        {
            if (level >= m_flushLevel)
            {
                m_membuf.append(msg);
                m_membuf.push_back('\n');

                if (m_membuf.size() >= m_flushBufSize)
                {
                    // 保护磁盘
                    int64_t tsc = TimeStampCounterWrapper::impl.Rdtsc();
                    int64_t now = TimeStampCounterWrapper::impl.Tsc2ns(tsc);
                    if (now > m_nextFlushTime)
                    {
                        Flush();
                    }
                    else if (m_nextFlushTime == std::numeric_limits<int64_t>::max())  // 首次执行
                    {
                        m_nextFlushTime = now + m_flushDelay;
                    }
                }
            }
        }

        size_t GetFilePos() noexcept
        {
            return m_fpos;
        }

        void SetFlushDelay(int64_t ns) noexcept override
        {
            m_flushDelay = ns;
        }

        void SetFlushLevel(LogLevel flushLevel) noexcept override
        {
            m_flushLevel = flushLevel;
        }

        void SetFlushBufSize(uint32_t bufSize) noexcept override
        {
            m_flushBufSize = bufSize;
        }

      private:
        bool Open(const char* filename, bool truncate)
        {
            m_flushLevel = DBG;
            m_outputFp   = fopen(filename, truncate ? "w" : "a");
            if (!m_outputFp)
            {
                std::string err = fmt::format("Unable to open file: {}: {}", filename, strerror(errno));
                throw fmt::format_error(err);
            }

            setbuf(m_outputFp, nullptr);
            m_fpos       = ftell(m_outputFp);
            m_isManageFp = true;
            return true;
        }

        void Close()
        {
            if (m_membuf.size())
            {
                Flush(true);
            }

            if (m_isManageFp && m_outputFp)
            {
                fclose(m_outputFp);
            }

            m_outputFp   = nullptr;
            m_isManageFp = false;
        }

        void Flush(bool forceFlush = false)
        {
            if (m_membuf.size() == 0)
                return;

            if (m_outputFp)
            {
                fwrite(m_membuf.data(), 1, m_membuf.size(), m_outputFp);

                if (!m_isManageFp || forceFlush)
                    fflush(m_outputFp);
                else
                    m_fpos += m_membuf.size();
            }

            m_membuf.clear();
            m_nextFlushTime = (std::numeric_limits<int64_t>::max)();
        }

      private:
        LogLevel                              m_flushLevel = DBG;
        fmt::basic_memory_buffer<char, 10000> m_membuf;
        uint32_t                              m_flushBufSize  = 8 * 1024;
        FILE*                                 m_outputFp      = nullptr;
        bool                                  m_isManageFp    = false;
        size_t                                m_fpos          = 0;            // file position of membuf, used only when manageFp == true
        int64_t                               m_flushDelay    = 100'000'000;  // ns
        int64_t                               m_nextFlushTime = (std::numeric_limits<int64_t>::max)();
    };

}  // namespace basekit::xlog::detail
