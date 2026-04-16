#include <basekit/config/config_store.h>

#include <cstdlib>
#include <filesystem>
#include <iostream>

int main(int argc, char** argv)
{
    const auto                   exe_dir = std::filesystem::absolute(argv[0]).parent_path();

    basekit::config::ConfigStore config;
    if (!config.load_json_file((exe_dir / "config.sample.json").string()))
    {
        std::cerr << "failed to load config.sample.json\n";
        return EXIT_FAILURE;
    }
    if (!config.load_toml_file((exe_dir / "config.sample.toml").string()))
    {
        std::cerr << "failed to load config.sample.toml\n";
        return EXIT_FAILURE;
    }

    std::cout << "service.name=" << config.get_string("service.name") << '\n';
    std::cout << "service.port=" << config.get_int("service.port") << '\n';
    std::cout << "feature.enabled=" << config.get_bool("feature.enabled") << '\n';
    return 0;
}
