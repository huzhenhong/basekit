#include <basekit/ext/bk_cli11.h>

#include <iostream>
#include <string>

int main(int argc, char** argv)
{
    CLI::App    app{"basekit CLI11 passthrough example"};
    std::string name = "world";
    app.add_option("--name", name, "name to greet");
    CLI11_PARSE(app, argc, argv);

    std::cout << "hello, " << name << '\n';
    return 0;
}
