#include <basekit/xlog/xlog.h>

#include <benchmark/benchmark.h>

// Measures the producer-side hot path: argument encoding into the
// per-thread lock-free queue. Formatting happens on the background thread.
static void xlog_hot_path(benchmark::State& state)
{
    basekit::xlog::set_level(basekit::xlog::Level::info);
    // Route output to a file so console IO does not dominate the measurement.
    basekit::xlog::set_log_file("xlog_benchmark.log", true);
    basekit::xlog::set_flush_buf_size(16 * 1024 * 1024);

    for (auto _ : state)
    {
        BK_XLOG_INFO("benchmark message: int = {}, double = {}, str = {}",
                     state.iterations(), 3.14, "payload");
    }

    basekit::xlog::poll(true);
    state.SetItemsProcessed(state.iterations());
}
BENCHMARK(xlog_hot_path);

BENCHMARK_MAIN();
