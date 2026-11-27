// 吸收自 xlog（fmtlog 重构版），详见 include/basekit/xlog/xlog.h。
// 修复：原 AdjustHeap 在最后一个非叶子节点只有左孩子时越界访问 vector，
// 且在 Front() 为空时解引用空指针，此处重写为带边界与空指针检查的下沉操作。
#include "basekit/xlog/detail/fmtlogDetail.h"
#include "PatternFormatter.h"
#include "basekit/xlog/detail/Common.h"
#include "basekit/xlog/detail/TSCNS.h"
#include "basekit/xlog/detail/argutil.h"

#include <fmt/core.h>

#include <cstring>
#include <memory>
#include <utility>

#ifdef _WIN32
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
#else
    #include <sys/syscall.h>
    #include <unistd.h>
#endif

namespace basekit::xlog::detail
{

    struct ThreadBuffer
    {
        SpScVarQueue msgQueue;              // 通过 volatile 实现的无锁队列
        bool         isThreadExit = false;  // 线程是否退出
        size_t       nameSize     = 0;
        char         name[32]     = {};
    };


    class ThreadLifeMonitor
    {
      public:
        explicit ThreadLifeMonitor() {}

        void Activate() {}

        ~ThreadLifeMonitor()
        {
            if (fmtlogDetail::m_pThreadBuffer != nullptr)
            {
                fmtlogDetail::m_pThreadBuffer->isThreadExit = true;
                fmtlogDetail::m_pThreadBuffer               = nullptr;
            }
        }
    };


    fmtlogDetail::fmtlogDetail()
    {
        // 先校准时钟，PatternFormatter::ResetDate 依赖它换算日期
        TimeStampCounterWrapper::impl.Reset();

        m_patternFormaterSptr = std::make_shared<PatternFormatter>();

        m_newLogInfo.reserve(32);
        m_allLogInfoVec.reserve(128);
        m_newThreadBufVec.reserve(8);
        m_allThreadBufVec.reserve(8);
        memset(m_membuf.data(), 0, m_membuf.capacity());
    }

    fmtlogDetail::~fmtlogDetail()
    {
        stopPollingThread();
    }

    void fmtlogDetail::SetHeaderPattern(const char* pPattern)
    {
        m_patternFormaterSptr->SetHeaderPattern(pPattern);
    }

    void fmtlogDetail::RegisterLogInfo(uint32_t&        logId,
                                       FormatToFn       fn,
                                       const char*      location,
                                       const char*      funcName,
                                       LogLevel         level,
                                       fmt::string_view fmtString)
    {
        std::lock_guard<std::mutex> lock(m_logInfoMutex);  // 注册时必须加锁
        if (logId)
            return;  // 其实根本不存在这种可能

        // m_newLogInfo 在 poll 的时候都会移到 bgLogInfos m_allLogInfoVec 不会删除日志，所以logId 只增不减
        logId = m_newLogInfo.size() + m_allLogInfoVec.size();

        m_newLogInfo.emplace_back(fn, location, funcName, level, fmtString);
    }

    SpScVarQueue::MsgHeader* fmtlogDetail::AllocMsg(uint32_t size)
    {
        if (!m_pThreadBuffer)
            PreAllocate();

        return m_pThreadBuffer->msgQueue.AllocMsg(size);  // 当前线程新打印一条日志
    }

    void fmtlogDetail::PreAllocate()
    {
        if (m_pThreadBuffer)  // 这里其实不用再判断了
            return;

        // 多线程环境创建各自的缓冲区
        m_pThreadBuffer = new ThreadBuffer();


#ifdef _WIN32
        uint32_t tid = static_cast<uint32_t>(::GetCurrentThreadId());
#else
        uint32_t tid = static_cast<uint32_t>(::syscall(SYS_gettid));
#endif

        m_pThreadBuffer->nameSize = fmt::format_to_n(m_pThreadBuffer->name,
                                                     sizeof(m_pThreadBuffer->name),
                                                     "{}",
                                                     tid)
                                        .size;

        // 这里的用途就是为了在线程退出时会根据
        // fmtlog::threadBuffer->shouldDeallocate = true;
        // 释放 HeapNode 里的 ThreadBuffer，也就是 fmtlog::m_pThreadBuffer
        thread_local ThreadLifeMonitor monitor;  // 定义为局部变量自带 static 属性
        monitor.Activate();                      // 延迟初始化 threadlocal，static 变量只有在第一次使用时才会初始化

        std::unique_lock<std::mutex> guard(m_threadBufMtx);
        m_newThreadBufVec.push_back(m_pThreadBuffer);
    }


    void fmtlogDetail::SetThreadName(const char* name) noexcept
    {
        PreAllocate();

        if (m_pThreadBuffer == nullptr) return;

        auto& buf = *m_pThreadBuffer;
        buf.nameSize =
            fmt::format_to_n(buf.name, sizeof(buf.name), "{}", name).size;
    }


    void fmtlogDetail::startPollingThread(int64_t pollInterval)
    {
        stopPollingThread();

        m_isThreadRunning = true;

        m_thr = std::thread([pollInterval, this]()
                            {
                                while (m_isThreadRunning)
                                {
                                    int64_t before = TimeStampCounterWrapper::impl.Rdns();

                                    Poll(false);

                                    int64_t delay = TimeStampCounterWrapper::impl.Rdns() - before;

                                    if (delay < pollInterval)
                                    {
                                        std::this_thread::sleep_for(std::chrono::nanoseconds(pollInterval - delay));
                                    }
                                }

                                Poll(true); });
    }

    void fmtlogDetail::stopPollingThread()
    {
        if (!m_isThreadRunning) return;

        m_isThreadRunning = false;

        if (m_thr.joinable()) m_thr.join();
    }


    void fmtlogDetail::HandleOneLog(fmt::string_view               threadName,
                                    const SpScVarQueue::MsgHeader* pHeader)
    {
        // once 消息没有注册信息，用 formatToFn 为空的栈上伪 info 标识，
        // PatternFormatter 依此走 once 分支（读 location 指针 + 已格式化的消息体）
        StaticLogInfo onceInfo(nullptr,
                               "",
                               "",
                               (LogLevel)(pHeader->logId & ~0x80000000u),
                               fmt::string_view());

        StaticLogInfo& info = (pHeader->logId & 0x80000000u) ? onceInfo
                                                             : m_allLogInfoVec[pHeader->logId];  // m_allLogInfoVec 都是按顺序 push 的

        int64_t        logTimeNs;
        size_t         headPos = m_membuf.size();
        size_t         bodyPos;

        m_patternFormaterSptr->Format(threadName, pHeader, info, m_membuf, logTimeNs, bodyPos);

        // 可以将单条日志推送上去
        if (m_logCB && info.m_logLevel >= m_minCBLogLevel)
        {
            m_logCB(logTimeNs,
                    info.m_logLevel,
                    info.GetLocation(),
                    info.GetFuncName(),
                    threadName,
                    fmt::string_view(m_membuf.data() + headPos, m_membuf.size() - headPos),
                    bodyPos - headPos);
        }
    }


    void fmtlogDetail::AdjustHeap(size_t i)
    {
        const size_t size = m_allThreadBufVec.size();

        while (true)
        {
            size_t leftChildIdx = 2 * i + 1;  // 当前节点的第一个左孩子
            if (leftChildIdx >= size) break;

            auto pLeftChild = m_allThreadBufVec[leftChildIdx]->msgQueue.Front();

            size_t rightChildIdx = leftChildIdx + 1;
            size_t smallChildIdx = leftChildIdx;
            if (rightChildIdx < size)
            {
                auto pRightChild = m_allThreadBufVec[rightChildIdx]->msgQueue.Front();
                // 右孩子存在且有日志，且时戳比左孩子小（左孩子可能没有日志）
                if (pRightChild && (!pLeftChild || *(int64_t*)(pRightChild + 1) < *(int64_t*)(pLeftChild + 1)))
                {
                    smallChildIdx = rightChildIdx;
                }
            }

            auto pSmallChild = m_allThreadBufVec[smallChildIdx]->msgQueue.Front();
            auto pCurRoot    = m_allThreadBufVec[i]->msgQueue.Front();

            if (pSmallChild && (!pCurRoot || *(int64_t*)(pCurRoot + 1) > *(int64_t*)(pSmallChild + 1)))
            {
                std::swap(m_allThreadBufVec[i], m_allThreadBufVec[smallChildIdx]);
                i = smallChildIdx;
            }
            else
            {
                break;
            }
        }
    }

    void fmtlogDetail::Poll(bool forceFlush)
    {
        // 后台轮询线程与用户手动 poll() 可能并发调用，这里串行化，
        // 日志写入线程不受影响（只操作自己的无锁队列）
        std::lock_guard<std::mutex> pollLock(m_pollMtx);

        TimeStampCounterWrapper::impl.Calibrate();  // 持续校准

        int64_t tsc = TimeStampCounterWrapper::impl.Rdtsc();

        // 将新添加的日志移到日志容器
        if (m_newLogInfo.size() > 0)
        {
            std::unique_lock<std::mutex> lock(m_logInfoMutex);  // registerLogInfo 的时候也会用到 m_newLogInfo
            for (auto& info : m_newLogInfo)
            {
                info.ProcessLocation();
            }
            m_allLogInfoVec.insert(m_allLogInfoVec.end(), m_newLogInfo.begin(), m_newLogInfo.end());
            m_newLogInfo.clear();
        }

        // 将新创建的线程 buf 移到 buf 容器里去
        if (m_newThreadBufVec.size() > 0)
        {
            std::unique_lock<std::mutex> lock(m_threadBufMtx);
            for (auto threadBuf : m_newThreadBufVec)
            {
                m_allThreadBufVec.emplace_back(threadBuf);
            }
            m_newThreadBufVec.clear();
        }

        // 删除退出线程
        for (size_t i = 0; i < m_allThreadBufVec.size(); ++i)
        {
            auto pHeader = m_allThreadBufVec[i]->msgQueue.Front();
            if (pHeader)
            {
                // 此时新添加的线程 node.pHeader 必然不为 nullptr
                // 已有线程每次处理后都会指向下一条日志，这里就是对 buf 里还有日志的线程不做处理
                continue;
            }

            // 下面是已经处理完所有日志的线程，但是 msgQueue 为无锁队列，有可能又放入了新的日志

            pHeader = m_allThreadBufVec[i]->msgQueue.Front();  // 查看有没有新日志

            if (m_allThreadBufVec[i]->isThreadExit &&  // 为真说明线程已经退出了
                !pHeader)                              // 为空说明 msgQueue 里没有数据了
            {
                delete m_allThreadBufVec[i];
                m_allThreadBufVec[i] = m_allThreadBufVec.back();  // 将最后面的 buf 指针放到当前位置
                m_allThreadBufVec.pop_back();                     // 删除最后面的，这样可以避免不必要的拷贝
                --i;
            }
        }

        if (m_allThreadBufVec.empty()) return;

        // build heap，小顶堆
        // 最后一个非叶子节点（size / 2 - 1）
        for (int i = m_allThreadBufVec.size() / 2 - 1; i >= 0; --i)
        {
            AdjustHeap(i);
        }
        // 现在 m_allThreadBufVec[0]->msgQueue.Front() 是最小的

        // 这里没有采用先排好序再一次性处理的原因就是因为排序数组不是固定的
        // 当前线程的第2条日志可能比其余线程的第1条日志时间都要早
        // 所以相当于要对一个二维数组排序，而且不好直接原地排，重新申请内存存放也不是个好主意
        // 最好就是找到一条一条的处理吧
        while (true)
        {
            auto pHeader = m_allThreadBufVec[0]->msgQueue.Front();

            if (!pHeader ||                       // 队列为空，msg 已经处理完了
                                                  // pHeader->logId >= m_allLogInfoVec.size() ||  // 大于不可能
                *(int64_t*)(pHeader + 1) >= tsc)  // header 之后保存着时戳，时钟跳变，只能重头堆化了，跳变错误的日志只能让它错下去，只保证日志文件里时戳有序
            {
                break;
            }

            // 处理当前线程 buf
            auto pThreadBuf = m_allThreadBufVec[0];

            HandleOneLog(fmt::string_view(pThreadBuf->name, pThreadBuf->nameSize), pHeader);

            pThreadBuf->msgQueue.Pop();  // 擦除标记，不是释放

            pThreadBuf->msgQueue.Front();  // 指向下一条日志

            AdjustHeap(0);  // 下沉，再次拿到最小的放在开始位置
        }
    }

    void fmtlogDetail::SetLogCB(LogCBFn logCB, LogLevel minCBLogLevel)
    {
        m_logCB         = logCB;
        m_minCBLogLevel = minCBLogLevel;
    }

}  // namespace basekit::xlog::detail
