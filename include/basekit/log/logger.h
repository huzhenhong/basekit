#pragma once

#include "basekit/log/log_export.h"

#include <memory>
#include <string>
#include <string_view>
#include <cstdint>

namespace basekit::log
{

    enum class Level : std::uint8_t
    {
        trace,
        debug,
        info,
        warning,
        error,
        critical,
    };

    class BK_LOG_EXPORT Logger
    {
      public:
        explicit Logger(std::string name);
        ~Logger();

        Logger(Logger&&) noexcept;
        Logger& operator=(Logger&&) noexcept;

        Logger(const Logger&)            = delete;
        Logger& operator=(const Logger&) = delete;

        void    log(Level level, std::string_view message) const;
        void    trace(std::string_view message) const;
        void    debug(std::string_view message) const;
        void    info(std::string_view message) const;
        void    warning(std::string_view message) const;
        void    error(std::string_view message) const;
        void    critical(std::string_view message) const;

      private:
        class Impl;
        std::unique_ptr<Impl> impl_;
    };

}  // namespace basekit::log
