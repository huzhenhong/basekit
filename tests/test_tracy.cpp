#include <catch2/catch_test_macros.hpp>

#include <basekit/ext/bk_tracy.h>

#include <cstdint>

namespace
{

    std::uint64_t traced_sum(std::uint64_t limit)
    {
        ZoneScoped;

        std::uint64_t total = 0;
        for (std::uint64_t i = 0; i <= limit; ++i)
        {
            total += i;
        }

        TracyPlot("test.tracy.sum", static_cast<double>(total));
        return total;
    }

}  // namespace

TEST_CASE("tracy client macros compile and execute")
{
    TracyMessageL("tracy test start");
    const auto total = traced_sum(100);
    FrameMark;
    TracyMessageL("tracy test end");

    CHECK(total == 5050);
}
