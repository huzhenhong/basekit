#include <catch2/catch_test_macros.hpp>

#include <basekit/core/version.h>

#include <string>

TEST_CASE("core exposes the expected version string")
{
    CHECK(std::string{basekit::core::version_string()} == "0.1.0");
}
