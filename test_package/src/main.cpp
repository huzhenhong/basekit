#include <basekit/config/config_store.h>
#include <basekit/core/version.h>
#include <basekit/log/logger.h>
#include <basekit/xlog/xlog.h>

#include <cstdlib>
#include <iostream>
#include <string>

namespace
{

    bool check(bool condition, const char* message)
    {
        if (!condition)
        {
            std::cerr << "check failed: " << message << '\n';
            return false;
        }
        return true;
    }

}  // namespace

int main()
{
    basekit::log::Logger logger{"test_package"};
    logger.info("basekit test package started");

    if (!check(std::string{basekit::core::version_string()} == "0.1.0", "unexpected version"))
    {
        return EXIT_FAILURE;
    }

    basekit::config::ConfigStore config;
    if (!check(config.load_json_file("sample.json"), "failed to load sample.json"))
    {
        return EXIT_FAILURE;
    }
    if (!check(config.load_toml_file("sample.toml"), "failed to load sample.toml"))
    {
        return EXIT_FAILURE;
    }

    config.set_string("runtime.mode", "test");
    config.set_int("runtime.retries", 3);
    config.set_bool("runtime.enabled", true);

    if (!check(config.get_string("runtime.mode") == "test", "runtime.mode mismatch"))
    {
        return EXIT_FAILURE;
    }
    if (!check(config.get_int("runtime.retries") == 3, "runtime.retries mismatch"))
    {
        return EXIT_FAILURE;
    }
    if (!check(config.get_bool("runtime.enabled"), "runtime.enabled mismatch"))
    {
        return EXIT_FAILURE;
    }
    if (!check(config.get_string("service.name") == "basekit-test", "service.name mismatch"))
    {
        return EXIT_FAILURE;
    }
    if (!check(config.get_int("service.port") == 9000, "service.port mismatch"))
    {
        return EXIT_FAILURE;
    }
    if (!check(config.get_bool("feature.enabled"), "feature.enabled mismatch"))
    {
        return EXIT_FAILURE;
    }

    BK_XLOG_INFO("xlog in package mode: version {}", basekit::core::version_string());
    basekit::xlog::poll(true);

    logger.info("basekit test package passed");
    std::cout << "basekit test package passed\n";
    return EXIT_SUCCESS;
}
