#include <catch2/catch_test_macros.hpp>

#include <basekit/config/config_store.h>

TEST_CASE("config store loads json and toml samples")
{
    basekit::config::ConfigStore config;
    REQUIRE(config.load_json_file("config.test.json"));
    REQUIRE(config.load_toml_file("config.test.toml"));

    CHECK(config.get_string("service.name") == "basekit-test");
    CHECK(config.get_int("service.port") == 9000);
    CHECK(config.get_bool("feature.enabled"));
}
