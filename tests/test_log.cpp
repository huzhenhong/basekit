#include <catch2/catch_test_macros.hpp>

#include <basekit/log/logger.h>

TEST_CASE("log logger accepts all supported levels")
{
    basekit::log::Logger logger{"test_log"};
    REQUIRE_NOTHROW(logger.trace("trace"));
    REQUIRE_NOTHROW(logger.debug("debug"));
    REQUIRE_NOTHROW(logger.info("info"));
    REQUIRE_NOTHROW(logger.warning("warning"));
    REQUIRE_NOTHROW(logger.error("error"));
    REQUIRE_NOTHROW(logger.critical("critical"));
}
