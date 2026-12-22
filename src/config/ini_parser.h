#ifndef TECH_MIX_CONFIG_INI_PARSER_H
#define TECH_MIX_CONFIG_INI_PARSER_H

#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>

class IniConfig
{
public:
    bool load(const std::filesystem::path &filePath);

    std::optional<std::string> get_string(const std::string &section, const std::string &key) const;
    std::optional<int> get_int(const std::string &section, const std::string &key) const;
    std::optional<double> get_double(const std::string &section, const std::string &key) const;
    std::optional<bool> get_bool(const std::string &section, const std::string &key) const;

    bool has_section(const std::string &section) const;

private:
    std::unordered_map<std::string, std::unordered_map<std::string, std::string>> data_;

    static std::string trim(const std::string &s);
};

#endif // TECH_MIX_CONFIG_INI_PARSER_H
