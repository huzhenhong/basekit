#include <catch2/catch_test_macros.hpp>

#include <fmt/format.h>

TEST_CASE("fmt passthrough formats strings")
{
    CHECK(fmt::format("value={}", 7) == "value=7");
}
