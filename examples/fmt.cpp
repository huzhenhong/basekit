#include <fmt/format.h>

#include <iostream>

int main()
{
    std::cout << fmt::format("fmt example value={}", 42) << '\n';
    return 0;
}
