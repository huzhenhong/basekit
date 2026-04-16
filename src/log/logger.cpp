#include "basekit/log/logger.h"

#include <fmt/core.h>
#include <fmt/format.h>
#include <quill/Backend.h>
#include <quill/Frontend.h>
#include <quill/LogMacros.h>
#include <quill/Logger.h>
#include <quill/sinks/ConsoleSink.h>

#include <mutex>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace basekit::log
{

    namespace
    {

        void ensure_backend_started()
        {
            static std::once_flag once;
            std::call_once(once, []
                           { quill::Backend::start(); });
        }

        const char* level_name(Level level) noexcept
        {
            switch (level)
            {
                case Level::trace:
                    return "trace";
                case Level::debug:
                    return "debug";
                case Level::info:
                    return "info";
                case Level::warning:
                    return "warning";
                case Level::error:
                    return "error";
                case Level::critical:
                    return "critical";
            }
            return "info";
        }

    }  // namespace

    class Logger::Impl
    {
      public:
        explicit Impl(std::string name)
            : name_(std::move(name))
        {
            ensure_backend_started();
            logger_ = quill::Frontend::create_or_get_logger(
                name_,
                quill::Frontend::create_or_get_sink<quill::ConsoleSink>("basekit.console"));
        }

        void log(Level level, std::string_view message) const
        {
            auto formatted = fmt::format("[{}] {}", level_name(level), message);

            switch (level)
            {
                case Level::trace:
                    LOG_TRACE_L3(logger_, "{}", formatted);
                    break;
                case Level::debug:
                    LOG_DEBUG(logger_, "{}", formatted);
                    break;
                case Level::info:
                    LOG_INFO(logger_, "{}", formatted);
                    break;
                case Level::warning:
                    LOG_WARNING(logger_, "{}", formatted);
                    break;
                case Level::error:
                    LOG_ERROR(logger_, "{}", formatted);
                    break;
                case Level::critical:
                    LOG_CRITICAL(logger_, "{}", formatted);
                    break;
            }
        }

      private:
        std::string    name_;
        quill::Logger* logger_{nullptr};
    };

    Logger::Logger(std::string name)
        : impl_(std::make_unique<Impl>(std::move(name)))
    {
    }

    Logger::~Logger() = default;

    Logger::Logger(Logger&&) noexcept = default;

    Logger& Logger::operator=(Logger&&) noexcept = default;

    void    Logger::log(Level level, std::string_view message) const
    {
        impl_->log(level, message);
    }

    void Logger::trace(std::string_view message) const
    {
        impl_->log(Level::trace, message);
    }

    void Logger::debug(std::string_view message) const
    {
        impl_->log(Level::debug, message);
    }

    void Logger::info(std::string_view message) const
    {
        impl_->log(Level::info, message);
    }

    void Logger::warning(std::string_view message) const
    {
        impl_->log(Level::warning, message);
    }

    void Logger::error(std::string_view message) const
    {
        impl_->log(Level::error, message);
    }

    void Logger::critical(std::string_view message) const
    {
        impl_->log(Level::critical, message);
    }

}  // namespace basekit::log
