#include <catch2/catch_test_macros.hpp>

#include <basekit/config/config_store.h>
#include <basekit/core/version.h>
#include <basekit/ext/bk_cli11.h>
#include <basekit/ext/bk_fmt.h>
#include <basekit/log/logger.h>
#include <basekit/xlog/xlog.h>

#include <string>

TEST_CASE("all components work together in one flow")
{
    basekit::log::Logger logger{"test_all"};
    REQUIRE_NOTHROW(logger.info("starting integrated test"));

    BK_XLOG_INFO("integrated test with xlog, version {}", basekit::core::version_string());
    basekit::xlog::poll(true);

    CHECK(std::string{basekit::core::version_string()} == "0.1.0");

    basekit::config::ConfigStore config;
    REQUIRE(config.load_json_file("config.test.json"));
    REQUIRE(config.load_toml_file("config.test.toml"));

    CLI::App    app{"integrated test"};
    std::string mode;
    app.add_option("--mode", mode);
    const char* argv_args[] = {"tool", "--mode", "all"};
    REQUIRE_NOTHROW(app.parse(3, argv_args));

    const auto summary = fmt::format("{}:{}:{}",
                                     config.get_string("service.name"),
                                     config.get_int("service.port"),
                                     mode);
    CHECK(summary == "basekit-test:9000:all");
    REQUIRE_NOTHROW(logger.info("integrated test passed"));
}
