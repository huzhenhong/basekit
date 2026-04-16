#include <basekit/log/logger.h>

#include <benchmark/benchmark.h>

namespace
{

    void BM_LogInfo(benchmark::State& state)
    {
        basekit::log::Logger logger{"benchmark_log"};
        for (auto _ : state)
        {
            logger.info("benchmark message");
        }
    }

    void BM_LogError(benchmark::State& state)
    {
        basekit::log::Logger logger{"benchmark_log"};
        for (auto _ : state)
        {
            logger.error("benchmark message");
        }
    }

}  // namespace

BENCHMARK(BM_LogInfo);
BENCHMARK(BM_LogError);

BENCHMARK_MAIN();
