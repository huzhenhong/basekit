#include "basekit/config/config_store.h"

#include <nlohmann/json.hpp>
#include <toml++/toml.hpp>

#include <cstdint>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <unordered_map>
#include <variant>

namespace basekit::config
{

    namespace
    {

        using ConfigValue = std::variant<std::string, std::int64_t, double, bool>;

        std::string stringify_json_value(const nlohmann::json& value)
        {
            if (value.is_string())
            {
                return value.get<std::string>();
            }
            return value.dump();
        }

        void flatten_json_object(
            const nlohmann::json&                         node,
            std::string_view                              prefix,
            std::unordered_map<std::string, ConfigValue>& values)
        {
            if (node.is_object())
            {
                for (const auto& [key, child] : node.items())
                {
                    auto child_key = prefix.empty() ? key : std::string(prefix) + "." + key;
                    flatten_json_object(child, child_key, values);
                }
                return;
            }

            if (node.is_boolean())
            {
                values[std::string(prefix)] = node.get<bool>();
                return;
            }
            if (node.is_number_integer())
            {
                values[std::string(prefix)] = node.get<std::int64_t>();
                return;
            }
            if (node.is_number_float())
            {
                values[std::string(prefix)] = node.get<double>();
                return;
            }

            values[std::string(prefix)] = stringify_json_value(node);
        }

        void flatten_toml_node(
            const toml::node&                             node,
            std::string_view                              prefix,
            std::unordered_map<std::string, ConfigValue>& values)
        {
            if (const auto* table = node.as_table())
            {
                for (const auto& [key, child] : *table)
                {
                    auto child_key = prefix.empty() ? std::string(key.str()) : std::string(prefix) + "." + std::string(key.str());
                    flatten_toml_node(child, child_key, values);
                }
                return;
            }

            if (const auto* value = node.as_boolean())
            {
                values[std::string(prefix)] = value->get();
                return;
            }
            if (const auto* value = node.as_integer())
            {
                values[std::string(prefix)] = value->get();
                return;
            }
            if (const auto* value = node.as_floating_point())
            {
                values[std::string(prefix)] = value->get();
                return;
            }
            if (const auto* value = node.as_string())
            {
                values[std::string(prefix)] = std::string(value->get());
                return;
            }

            std::ostringstream output;
            output << toml::json_formatter{node};
            values[std::string(prefix)] = output.str();
        }

        template<typename T>
        const T* get_if(const ConfigValue* value)
        {
            return value ? std::get_if<T>(value) : nullptr;
        }

    }  // namespace

    class ConfigStore::Impl
    {
      public:
        void clear()
        {
            values_.clear();
        }

        bool load_toml_file(std::string_view path)
        {
            try
            {
                auto table = toml::parse_file(std::string(path));
                flatten_toml_node(table, "", values_);
                return true;
            }
            catch (...)
            {
                return false;
            }
        }

        bool load_json_file(std::string_view path)
        {
            try
            {
                std::ifstream input{std::string(path)};
                if (!input)
                {
                    return false;
                }

                auto doc = nlohmann::json::parse(input);
                flatten_json_object(doc, "", values_);
                return true;
            }
            catch (...)
            {
                return false;
            }
        }

        void set_string(std::string key, std::string value)
        {
            values_[std::move(key)] = std::move(value);
        }

        void set_int(std::string key, std::int64_t value)
        {
            values_[std::move(key)] = value;
        }

        void set_double(std::string key, double value)
        {
            values_[std::move(key)] = value;
        }

        void set_bool(std::string key, bool value)
        {
            values_[std::move(key)] = value;
        }

        [[nodiscard]] bool contains(std::string_view key) const
        {
            return values_.find(std::string(key)) != values_.end();
        }

        [[nodiscard]] std::string get_string(std::string_view key, std::string default_value) const
        {
            auto it = values_.find(std::string(key));
            if (it == values_.end())
            {
                return default_value;
            }

            if (const auto* value = get_if<std::string>(&it->second))
            {
                return *value;
            }
            if (const auto* value = get_if<std::int64_t>(&it->second))
            {
                return std::to_string(*value);
            }
            if (const auto* value = get_if<double>(&it->second))
            {
                return std::to_string(*value);
            }
            if (const auto* value = get_if<bool>(&it->second))
            {
                return *value ? "true" : "false";
            }

            return default_value;
        }

        [[nodiscard]] std::int64_t get_int(std::string_view key, std::int64_t default_value) const
        {
            auto it = values_.find(std::string(key));
            if (it == values_.end())
            {
                return default_value;
            }

            if (const auto* value = get_if<std::int64_t>(&it->second))
            {
                return *value;
            }

            return default_value;
        }

        [[nodiscard]] double get_double(std::string_view key, double default_value) const
        {
            auto it = values_.find(std::string(key));
            if (it == values_.end())
            {
                return default_value;
            }

            if (const auto* value = get_if<double>(&it->second))
            {
                return *value;
            }
            if (const auto* value = get_if<std::int64_t>(&it->second))
            {
                return static_cast<double>(*value);
            }

            return default_value;
        }

        [[nodiscard]] bool get_bool(std::string_view key, bool default_value) const
        {
            auto it = values_.find(std::string(key));
            if (it == values_.end())
            {
                return default_value;
            }

            if (const auto* value = get_if<bool>(&it->second))
            {
                return *value;
            }

            return default_value;
        }

      private:
        std::unordered_map<std::string, ConfigValue> values_;
    };

    ConfigStore::ConfigStore()
        : impl_(std::make_unique<Impl>())
    {
    }

    ConfigStore::~ConfigStore() = default;

    ConfigStore::ConfigStore(ConfigStore&&) noexcept = default;

    ConfigStore& ConfigStore::operator=(ConfigStore&&) noexcept = default;

    void         ConfigStore::clear()
    {
        impl_->clear();
    }

    bool ConfigStore::load_toml_file(std::string_view path)
    {
        return impl_->load_toml_file(path);
    }

    bool ConfigStore::load_json_file(std::string_view path)
    {
        return impl_->load_json_file(path);
    }

    void ConfigStore::set_string(std::string key, std::string value)
    {
        impl_->set_string(std::move(key), std::move(value));
    }

    void ConfigStore::set_int(std::string key, std::int64_t value)
    {
        impl_->set_int(std::move(key), value);
    }

    void ConfigStore::set_double(std::string key, double value)
    {
        impl_->set_double(std::move(key), value);
    }

    void ConfigStore::set_bool(std::string key, bool value)
    {
        impl_->set_bool(std::move(key), value);
    }

    bool ConfigStore::contains(std::string_view key) const
    {
        return impl_->contains(key);
    }

    std::string ConfigStore::get_string(std::string_view key, std::string default_value) const
    {
        return impl_->get_string(key, std::move(default_value));
    }

    std::int64_t ConfigStore::get_int(std::string_view key, std::int64_t default_value) const
    {
        return impl_->get_int(key, default_value);
    }

    double ConfigStore::get_double(std::string_view key, double default_value) const
    {
        return impl_->get_double(key, default_value);
    }

    bool ConfigStore::get_bool(std::string_view key, bool default_value) const
    {
        return impl_->get_bool(key, default_value);
    }

}  // namespace basekit::config
