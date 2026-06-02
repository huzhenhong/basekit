#include <basekit/ext/bk_tracy.h>

#include <cstdint>
#include <iostream>
#include <thread>

namespace
{

    std::uint64_t accumulate()
    {
        ZoneScoped;

        std::uint64_t value = 0;
        for (std::uint64_t i = 0; i < 10000; ++i)
        {
            value += i;
        }
        TracyPlot("example.accumulate", static_cast<double>(value));
        return value;
    }

}  // namespace

int main()
{
    ZoneScoped;

    TracyMessageL("tracy example starting");
    for (std::uint64_t i = 0; i < 10000; ++i)
    {
        ZoneScopedN("work_iteration");
        const auto result = accumulate();
        std::cout << "tracy example result=" << result << '\n';
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    FrameMark;

    TracyMessageL("tracy example finished");
    return 0;
}
