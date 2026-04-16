#pragma once

#include "basekit/config/config_export.h"

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

namespace basekit::config
{

    class BK_CONFIG_EXPORT ConfigStore
    {
      public:
        ConfigStore();
        ~ConfigStore();

        ConfigStore(ConfigStore&&) noexcept;
        ConfigStore& operator=(ConfigStore&&) noexcept;

        ConfigStore(const ConfigStore&)                          = delete;
        ConfigStore&               operator=(const ConfigStore&) = delete;

        void                       clear();

        bool                       load_toml_file(std::string_view path);
        bool                       load_json_file(std::string_view path);

        void                       set_string(std::string key, std::string value);
        void                       set_int(std::string key, std::int64_t value);
        void                       set_double(std::string key, double value);
        void                       set_bool(std::string key, bool value);

        [[nodiscard]] bool         contains(std::string_view key) const;
        [[nodiscard]] std::string  get_string(std::string_view key, std::string default_value = {}) const;
        [[nodiscard]] std::int64_t get_int(std::string_view key, std::int64_t default_value = 0) const;
        [[nodiscard]] double       get_double(std::string_view key, double default_value = 0.0) const;
        [[nodiscard]] bool         get_bool(std::string_view key, bool default_value = false) const;

      private:
        class Impl;
        std::unique_ptr<Impl> impl_;
    };

}  // namespace basekit::config
