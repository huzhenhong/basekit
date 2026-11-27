#pragma once
// 吸收自 xlog（fmtlog 重构版），详见 include/basekit/xlog/xlog.h。
// ThreadBuffer / ThreadLifeMonitor 的定义与全部成员函数实现均在 src/xlog/fmtlogDetail.cpp，
// 此头文件只保留宏展开（模板 Log/LogOnce）所需的声明。
#include "basekit/xlog/detail/Common.h"
#include "basekit/xlog/detail/SPSCVarQueueOPT.h"
#include "basekit/xlog/detail/StaticLogInfo.h"
#include "basekit/xlog/xlog_export.h"

#include <mutex>
#include <thread>
#include <vector>

namespace basekit::xlog::detail
{

    struct ThreadBuffer;

    class PatternFormatter;

    class fmtlogDetail
    {
      public:
        fmtlogDetail();
        ~fmtlogDetail();

        void SetHeaderPattern(const char* pPattern);

        // RegisterLogInfo / AllocMsg 会被消费方编译单元里的模板 Log/LogOnce 调用，需要导出
        BK_XLOG_EXPORT void RegisterLogInfo(uint32_t&        logId,
                                            FormatToFn       fn,
                                            const char*      location,
                                            const char*      funcName,
                                            LogLevel         level,
                                            fmt::string_view fmtString);

        BK_XLOG_EXPORT SpScVarQueue::MsgHeader* AllocMsg(uint32_t size);

        void PreAllocate();

        void SetThreadName(const char* name) noexcept;

        void startPollingThread(int64_t pollInterval);

        void stopPollingThread();

        void HandleOneLog(fmt::string_view threadName, const SpScVarQueue::MsgHeader* header);

        void AdjustHeap(size_t i);

        void Poll(bool forceFlush);

        void SetLogCB(LogCBFn logCB, LogLevel minCBLogLevel);

      public:
        static FAST_THREAD_LOCAL ThreadBuffer* m_pThreadBuffer;  // __thread 时只能修饰static成员变量

      private:
        std::mutex                            m_threadBufMtx;

        std::vector<ThreadBuffer*>            m_newThreadBufVec;

        std::vector<ThreadBuffer*>            m_allThreadBufVec;

        std::mutex                            m_logInfoMutex;

        std::vector<StaticLogInfo>            m_newLogInfo;

        std::vector<StaticLogInfo>            m_allLogInfoVec;

        LogCBFn                               m_logCB = nullptr;

        LogLevel                              m_minCBLogLevel;

        fmt::basic_memory_buffer<char, 10000> m_membuf;  // 日志写入的地方

        std::mutex                            m_pollMtx;  // 后台线程与手动 poll() 并发保护

        volatile bool                         m_isThreadRunning = false;

        std::thread                           m_thr;

        std::shared_ptr<PatternFormatter>     m_patternFormaterSptr;
    };


    struct BK_XLOG_EXPORT fmtlogDetailWrapper
    {
        static fmtlogDetail impl;
    };

}  // namespace basekit::xlog::detail
