#include "config/ini_parser.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <stdexcept>

std::string IniConfig::trim(const std::string &s)
{
    auto first = std::find_if_not(s.begin(), s.end(), [](unsigned char ch) { return std::isspace(ch); });
    auto last = std::find_if_not(s.rbegin(), s.rend(), [](unsigned char ch) { return std::isspace(ch); }).base();
    if (first >= last)
    {
        return {};
    }
    return std::string(first, last);
}

bool IniConfig::load(const std::filesystem::path &filePath)
{
    std::ifstream infile(filePath);
    if (!infile)
    {
        return false;
    }

    data_.clear();
    std::string currentSection;
    std::string line;
    while (std::getline(infile, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        std::string trimmed = trim(line);
        if (trimmed.empty() || trimmed[0] == ';' || trimmed[0] == '#')
        {
            continue;
        }
        if (trimmed.front() == '[' && trimmed.back() == ']')
        {
            currentSection = trim(trimmed.substr(1, trimmed.size() - 2));
            continue;
        }
        auto eqPos = trimmed.find('=');
        if (eqPos == std::string::npos)
        {
            continue;
        }
        std::string key = trim(trimmed.substr(0, eqPos));
        std::string val = trim(trimmed.substr(eqPos + 1));
        if (!key.empty())
        {
            data_[currentSection][key] = val;
        }
    }
    return true;
}

bool IniConfig::has_section(const std::string &section) const
{
    return data_.find(section) != data_.end();
}

std::optional<std::string> IniConfig::get_string(const std::string &section, const std::string &key) const
{
    auto secIt = data_.find(section);
    if (secIt == data_.end())
    {
        return std::nullopt;
    }
    auto keyIt = secIt->second.find(key);
    if (keyIt == secIt->second.end() || keyIt->second.empty())
    {
        return std::nullopt;
    }
    return keyIt->second;
}

std::optional<int> IniConfig::get_int(const std::string &section, const std::string &key) const
{
    auto val = get_string(section, key);
    if (!val)
    {
        return std::nullopt;
    }
    try
    {
        return std::stoi(*val);
    }
    catch (const std::exception &)
    {
        return std::nullopt;
    }
}

std::optional<double> IniConfig::get_double(const std::string &section, const std::string &key) const
{
    auto val = get_string(section, key);
    if (!val)
    {
        return std::nullopt;
    }
    try
    {
        return std::stod(*val);
    }
    catch (const std::exception &)
    {
        return std::nullopt;
    }
}

std::optional<bool> IniConfig::get_bool(const std::string &section, const std::string &key) const
{
    auto val = get_string(section, key);
    if (!val)
    {
        return std::nullopt;
    }
    std::string lower = *val;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    if (lower == "true" || lower == "1" || lower == "yes")
    {
        return true;
    }
    if (lower == "false" || lower == "0" || lower == "no")
    {
        return false;
    }
    return std::nullopt;
}
