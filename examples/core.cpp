#include <basekit/core/version.h>

#include <iostream>

int main()
{
    std::cout << "basekit version: " << basekit::core::version_string() << '\n';
    return 0;
}
