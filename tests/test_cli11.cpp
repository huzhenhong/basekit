#include <catch2/catch_test_macros.hpp>

#include <basekit/ext/bk_cli11.h>

#include <string>

TEST_CASE("cli11 passthrough parses named options")
{
    CLI::App    app{"basekit cli11 test"};
    std::string name;
    app.add_option("--name", name);

    const char* argv[] = {"tool", "--name", "basekit"};
    REQUIRE_NOTHROW(app.parse(3, argv));
    CHECK(name == "basekit");
}
