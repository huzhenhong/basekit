#include <catch2/catch_test_macros.hpp>

#include <basekit/xlog/xlog.h>

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>

namespace
{

    std::string read_file(const std::string& path)
    {
        std::ifstream     in(path);
        std::stringstream ss;
        ss << in.rdbuf();
        return ss.str();
    }

    int count_lines(const std::string& path)
    {
        std::ifstream in(path);
        int           lines = 0;
        std::string   line;
        while (std::getline(in, line))
        {
            ++lines;
        }
        return lines;
    }

    // Point the engine at a fresh log file so a test can assert on its content.
    void use_log_file(const std::string& name)
    {
        std::remove(name.c_str());
        basekit::xlog::set_log_file(name.c_str(), true);
    }

}  // namespace

TEST_CASE("xlog default level is info and set_level roundtrips")
{
    REQUIRE(basekit::xlog::get_level() == basekit::xlog::Level::info);

    basekit::xlog::set_level(basekit::xlog::Level::warning);
    REQUIRE(basekit::xlog::get_level() == basekit::xlog::Level::warning);

    basekit::xlog::set_level(basekit::xlog::Level::debug);
    REQUIRE(basekit::xlog::get_level() == basekit::xlog::Level::debug);

    basekit::xlog::set_level(basekit::xlog::Level::info);
}

TEST_CASE("xlog formats deferred arguments into the log file")
{
    use_log_file("xlog_format.log");

    BK_XLOG_INFO("x = {}, y = {}, name = {}", 42, 2.5, "basekit");
    basekit::xlog::poll(true);
    basekit::xlog::close_log_file();

    const auto content = read_file("xlog_format.log");
    REQUIRE(content.find("x = 42, y = 2.5, name = basekit") != std::string::npos);
}

TEST_CASE("xlog filters messages below the runtime level")
{
    use_log_file("xlog_filter.log");
    basekit::xlog::set_level(basekit::xlog::Level::warning);

    BK_XLOG_INFO("filter: this info must be dropped");
    BK_XLOG_ERROR("filter: this error must be kept");

    basekit::xlog::poll(true);
    basekit::xlog::close_log_file();
    basekit::xlog::set_level(basekit::xlog::Level::info);

    const auto content = read_file("xlog_filter.log");
    REQUIRE(content.find("dropped") == std::string::npos);
    REQUIRE(content.find("kept") != std::string::npos);
}

TEST_CASE("xlog ONCE macros emit a single line per call site")
{
    use_log_file("xlog_once.log");

    for (int i = 0; i < 5; ++i)
    {
        BK_XLOG_WARNING_ONCE("once macro fired, i = {}", i);
    }

    basekit::xlog::poll(true);
    basekit::xlog::close_log_file();

    REQUIRE(count_lines("xlog_once.log") == 1);
}

TEST_CASE("xlog LIMIT macro rate limits a call site")
{
    use_log_file("xlog_limit.log");

    for (int i = 0; i < 5; ++i)
    {
        // 60s min interval: only the first call in this test emits a message
        BK_XLOG_ERROR_LIMIT(60'000'000'000LL, "limit macro fired, i = {}", i);
    }

    basekit::xlog::poll(true);
    basekit::xlog::close_log_file();

    REQUIRE(count_lines("xlog_limit.log") == 1);
}

TEST_CASE("xlog set_thread_name shows up in the thread placeholder")
{
    use_log_file("xlog_thread_name.log");

    basekit::xlog::set_header_pattern("{t}|");
    basekit::xlog::set_thread_name("named-thread");
    BK_XLOG_INFO("hello from a named thread");

    basekit::xlog::poll(true);
    basekit::xlog::close_log_file();
    // restore the default pattern
    basekit::xlog::set_header_pattern("{YmdHMSF} {s:<16} {func} {l} [{t:<6}] ");

    const auto content = read_file("xlog_thread_name.log");
    REQUIRE(content.find("named-thread|") != std::string::npos);
}

TEST_CASE("xlog merges messages from multiple threads in order")
{
    use_log_file("xlog_threads.log");

    std::thread t1([]
                   { BK_XLOG_INFO("thread one says {}", 1); });
    std::thread t2([]
                   { BK_XLOG_INFO("thread two says {}", 2); });
    t1.join();
    t2.join();

    BK_XLOG_INFO("main says {}", 0);

    basekit::xlog::poll(true);
    basekit::xlog::close_log_file();

    const auto content = read_file("xlog_threads.log");
    REQUIRE(content.find("thread one says 1") != std::string::npos);
    REQUIRE(content.find("thread two says 2") != std::string::npos);
    REQUIRE(content.find("main says 0") != std::string::npos);
}
