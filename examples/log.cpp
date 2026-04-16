#include <basekit/log/logger.h>

int main()
{
    basekit::log::Logger logger{"example_log"};
    logger.info("log example started");
    logger.warning("log example finished");
    return 0;
}
