#include <basekit/config/config_store.h>
#include <basekit/core/version.h>
#include <basekit/ext/bk_cli11.h>
#include <basekit/ext/bk_fmt.h>
#include <basekit/log/logger.h>

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

int main(int argc, char** argv)
{
    CLI::App    app{"basekit combined example"};
    std::string mode = "demo";
    app.add_option("--mode", mode, "execution mode");
    CLI11_PARSE(app, argc, argv);

    const auto           exe_dir = std::filesystem::absolute(argv[0]).parent_path();

    basekit::log::Logger logger{"example_all"};
    logger.info(fmt::format("running in mode {}", mode));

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

    std::cout << fmt::format("basekit version: {}", basekit::core::version_string()) << '\n';
    std::cout << fmt::format("service={} port={}",
                             config.get_string("service.name"),
                             config.get_int("service.port"))
              << '\n';
    return 0;
}
