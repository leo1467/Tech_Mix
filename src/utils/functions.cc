#include "utils/functions.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <sstream>

namespace fs = std::filesystem;

std::vector<std::vector<std::string>> read_data(const fs::path &filePath)
{
    std::ifstream infile(filePath);
    std::vector<std::vector<std::string>> data;
    if (!infile)
    {
        std::cout << filePath << " not found" << std::endl;
        std::exit(1);
    }

    std::string row;
    std::string cell;
    std::vector<std::string> oneRow;
    while (std::getline(infile, row))
    {
        std::stringstream lineStream(row);
        while (std::getline(lineStream, cell, ','))
        {
            if (cell != "\r")
            {
                if (cell.find('\r') != std::string::npos)
                {
                    cell.pop_back();
                }
                oneRow.emplace_back(cell);
            }
        }
        data.emplace_back(oneRow);
        row.clear();
        cell.clear();
        oneRow.clear();
    }
    return data;
}

std::vector<fs::path> get_path(const fs::path &targetPath)
{
    if (!fs::exists(targetPath))
    {
        std::cout << targetPath << " does not exist" << std::endl;
        std::exit(1);
    }
    std::vector<fs::path> filePath;
    std::copy(fs::directory_iterator(targetPath), fs::directory_iterator(), std::back_inserter(filePath));
    std::sort(filePath.begin(), filePath.end());
    filePath.erase(
        std::remove_if(filePath.begin(), filePath.end(), [](const fs::path &p) { return p.filename() == ".DS_Store"; }),
        filePath.end());
    return filePath;
}

bool is_double(const std::string &s)
{
    auto it = s.begin();
    std::size_t dotsCnt = 0;
    while (it != s.end() && (std::isdigit(static_cast<unsigned char>(*it)) || *it == '.'))
    {
        if (*it == '.')
        {
            ++dotsCnt;
            if (dotsCnt > 1 || dotsCnt == s.size())
            {
                break;
            }
        }
        ++it;
    }
    return !s.empty() && it == s.end();
}

std::string set_precision(const double inputDouble, const int n)
{
    std::stringstream ss;
    ss << std::fixed << std::setprecision(n) << inputDouble;
    return ss.str();
}

std::vector<int> find_train_and_test_len(const std::string &window, char &delimiter)
{
    delimiter = '\0';
    for (std::size_t i = 0; i < window.length(); i++)
    {
        if (std::isalpha(static_cast<unsigned char>(window[i])))
        {
            delimiter = window[i];
            break;
        }
    }
    std::string segment;
    std::vector<std::string> segmentList;
    std::stringstream toCut(window);
    while (std::getline(toCut, segment, delimiter))
    {
        segmentList.emplace_back(segment);
    }
    std::vector<int> trainTest;
    for (const auto &i : segmentList)
    {
        if (i.empty())
        {
            trainTest.emplace_back(0);
        }
        else
        {
            trainTest.emplace_back(std::stoi(i));
        }
    }
    return trainTest;
}

std::vector<std::string> cut_string(const std::string &input, char delimiter)
{
    std::string segment;
    std::vector<std::string> segmentList;
    std::stringstream toCut(input);
    while (std::getline(toCut, segment, delimiter))
    {
        segmentList.emplace_back(segment);
    }
    return segmentList;
}

void check_startRowSize_endRowSize(int startRowSize, int endRowSize)
{
    if (startRowSize > endRowSize)
    {
        std::cout << "startRowSize > endRowSize" << std::endl;
        std::exit(1);
    }
    else if (startRowSize < endRowSize)
    {
        std::cout << "startRowSize < endRowSize" << std::endl;
        std::exit(1);
    }
}

std::vector<int> save_startRow_EndRow(const std::vector<int> &startRow, const std::vector<int> &endRow)
{
    std::vector<int> interval;
    interval.reserve(startRow.size() * 2);
    for (std::size_t i = 0; i < startRow.size(); i++)
    {
        interval.emplace_back(startRow[i]);
        interval.emplace_back(endRow[i]);
    }
    return interval;
}

int cal_weekday(const std::string &date)
{
    int y = std::stoi(date.substr(0, 4));
    int m = std::stoi(date.substr(5, 2)) - 1;
    int d = std::stoi(date.substr(8, 2));
    std::tm time_in{};
    time_in.tm_mday = d;
    time_in.tm_mon = m;
    time_in.tm_year = y - 1900;
    std::time_t time_temp = std::mktime(&time_in);
    const std::tm *time_out = std::localtime(&time_temp);
    return time_out->tm_wday;
}

bool is_over_7_days(const std::string &date1, const std::string &date2)
{
    std::tm d1{};
    d1.tm_mday = std::stoi(date1.substr(8, 2));
    d1.tm_mon = std::stoi(date1.substr(5, 2)) - 1;
    d1.tm_year = std::stoi(date1.substr(0, 4)) - 1900;

    std::tm d2{};
    d2.tm_mday = std::stoi(date2.substr(8, 2));
    d2.tm_mon = std::stoi(date2.substr(5, 2)) - 1;
    d2.tm_year = std::stoi(date2.substr(0, 4)) - 1900;

    std::time_t t1 = std::mktime(&d1);
    std::time_t t2 = std::mktime(&d2);
    double daysApart = std::abs(std::difftime(t1, t2) / (60.0 * 60.0 * 24.0));

    return daysApart >= 7.0;
}

int find_index_of_string_in_vec(const std::vector<std::string> &stringVector, const std::string &targetString)
{
    auto iter = std::find(stringVector.begin(), stringVector.end(), targetString);
    if (iter == stringVector.end())
    {
        std::cout << "cant find " << targetString << std::endl;
        std::exit(1);
    }
    return static_cast<int>(std::distance(stringVector.begin(), iter));
}

std::vector<std::string> set_certain_range_of_vec(const std::string &inputString, std::vector<std::string> &targetVector)
{
    if (inputString.find(',') != std::string::npos)
    {
        return cut_string(inputString, ',');
    }
    std::string inputForSetTarget = [&]()
    {
        if (inputString == "all")
        {
            return targetVector.front() + " to " + targetVector.back();
        }
        return inputString;
    }();
    std::vector<std::string> setTarget = cut_string(inputForSetTarget);
    if (auto iter = std::find_if(setTarget.begin(), setTarget.end(), [](const std::string &i) { return i == "to"; });
        iter != setTarget.end())
    {
        setTarget.erase(iter);
    }
    auto find_target = [&](const std::string &targetString)
    {
        return std::find_if(targetVector.begin(), targetVector.end(),
                            [&](const std::string &str) { return str == targetString; });
    };
    auto firstWindowIter = find_target(setTarget.front());
    auto lastWindowIter = find_target(setTarget.back());
    if (firstWindowIter == targetVector.end() || lastWindowIter == targetVector.end())
    {
        std::cout << "cant find inpuString in targetVector" << std::endl;
        std::exit(1);
    }
    return std::vector<std::string>(firstWindowIter, lastWindowIter + 1);
}

std::string remove_zeros_at_end(double n)
{
    std::string stringWOzeroAtEnd = set_precision(n);
    stringWOzeroAtEnd.erase(stringWOzeroAtEnd.find_last_not_of('0') + 1, std::string::npos);
    return stringWOzeroAtEnd;
}

std::string get_date(const std::vector<std::string> &date, int startRow, int endRow)
{
    return date[startRow] + "_" + date[endRow];
}

std::vector<int> change_vec_string_to_int(const std::vector<std::string> &aStrategyStrings)
{
    if (!aStrategyStrings.empty())
    {
        std::vector<int> aStrategyInt;
        aStrategyInt.reserve(aStrategyStrings.size());
        for (const auto &s : aStrategyStrings)
        {
            aStrategyInt.emplace_back(std::stoi(s));
        }
        return aStrategyInt;
    }
    return {};
}
