#include <basekit/xlog/xlog.h>

#include <chrono>
#include <thread>

int main()
{
    basekit::xlog::set_level(basekit::xlog::Level::debug);
    basekit::xlog::set_thread_name("example");

    BK_XLOG_INFO("xlog example started");
    BK_XLOG_DEBUG("a string, a pointer, a number and a float: '{}', {}, {}, {}",
                  "basekit", static_cast<const void*>(&main), 512, 3.14159);

    for (int i = 0; i < 3; ++i)
    {
        BK_XLOG_INFO_ONCE("log once: {}", i);
        BK_XLOG_WARNING_LIMIT(1000000000, "rate limited to once per second: {}", i);
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }

    BK_XLOG_ERROR("xlog example finished");
    return 0;
}
