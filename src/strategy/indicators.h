#ifndef TECH_MIX_STRATEGY_INDICATORS_H
#define TECH_MIX_STRATEGY_INDICATORS_H

#include <vector>

#include "data/tech_table.h"

class MA
{
public:
    static const inline std::vector<int> eachVariableBitsNum_ = {8, 8, 8, 8};
    static const inline std::vector<std::vector<int>> traditionStrategy_ = {
        {5, 20, 5, 20},   {5, 60, 5, 60},   {10, 20, 10, 20},  {10, 60, 10, 60},
        {20, 120, 20, 120}, {20, 240, 20, 240}, {60, 120, 60, 120}, {60, 240, 60, 240}};
    static const inline int paraNum = 2;

    static bool buy_condition0(std::vector<TechTable> *tables, int tableIndex, std::vector<int> &decimal, int i)
    {
        double maBuy1PreDay = (*tables)[tableIndex].techTable_[i - 1][decimal[0]];
        double maBuy2PreDay = (*tables)[tableIndex].techTable_[i - 1][decimal[1]];
        double maBuy1Today = (*tables)[tableIndex].techTable_[i][decimal[0]];
        double maBuy2Today = (*tables)[tableIndex].techTable_[i][decimal[1]];
        return maBuy1PreDay <= maBuy2PreDay && maBuy1Today > maBuy2Today;
    }

    static bool sell_condition0(std::vector<TechTable> *tables, int tableIndex, std::vector<int> &decimal, int i)
    {
        double maSell1PreDay = (*tables)[tableIndex].techTable_[i - 1][decimal[0]];
        double maSell2PreDay = (*tables)[tableIndex].techTable_[i - 1][decimal[1]];
        double maSell1Today = (*tables)[tableIndex].techTable_[i][decimal[0]];
        double maSell2Today = (*tables)[tableIndex].techTable_[i][decimal[1]];
        return maSell1PreDay >= maSell2PreDay && maSell1Today < maSell2Today;
    }
};

class RSI
{
public:
    static const inline std::vector<int> eachVariableBitsNum_ = {4, 7, 7};
    static const inline std::vector<std::vector<int>> traditionStrategy_ = {
        {5, 20, 80}, {5, 30, 70}, {6, 20, 80}, {6, 30, 70}, {14, 20, 80}, {14, 30, 70}};
    static const inline int paranNum = 3;

    static bool buy_condition0(std::vector<TechTable> *tables, int tableIndex, std::vector<int> &decimal, int i)
    {
        double rsi = (*tables)[tableIndex].techTable_[i][decimal[0]];
        return rsi <= decimal[1];
    }

    static bool sell_condition0(std::vector<TechTable> *tables, int tableIndex, std::vector<int> &decimal, int i)
    {
        double rsi = (*tables)[tableIndex].techTable_[i][decimal[0]];
        return rsi >= decimal[2];
    }
};

#endif // TECH_MIX_STRATEGY_INDICATORS_H
