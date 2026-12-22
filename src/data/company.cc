#include "data/company.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

#include "utils/functions.h"

namespace fs = std::filesystem;

CompanyInfo::CompanyInfo(const fs::path &pricePath, Info &info)
    : info_(&info), companyName_(pricePath.stem().string())
{
    set_paths(paths_);
    store_date_price(pricePath);
    find_table_start_row();
    std::cout << companyName_ << std::endl;
}

void CompanyInfo::set_paths(Path &paths)
{
    for (const auto &tech : info_->allTech_)
    {
        paths.techOuputPaths_.emplace_back(info_->techFolder_ + tech + "/" + companyName_ + "/");
        paths.resultOutputPaths_.emplace_back(info_->rootFolder_ + "result_" + tech + "/");

        std::string companyRootFolder = info_->rootFolder_ + "result_" + tech + "/" + companyName_ + "/";
        paths.companyRootPaths_.emplace_back(companyRootFolder);

        paths.trainFilePaths_.emplace_back(companyRootFolder + "train/");
        paths.testFilePaths_.emplace_back(companyRootFolder + "test/");

        paths.trainTraditionFilePaths_.emplace_back(companyRootFolder + "trainTradition/");
        paths.testTraditionFilePaths_.emplace_back(companyRootFolder + "testTradition/");

        paths.trainHoldFilePaths_.emplace_back(companyRootFolder + "trainHold/");
        paths.testHoldFilePaths_.emplace_back(companyRootFolder + "testHold/");

        paths.trainTraditionHoldFilePaths_.emplace_back(companyRootFolder + "trainTraditionHold/");
        paths.testTraditionHoldFilePaths_.emplace_back(companyRootFolder + "testTraditionHold/");

        paths.trainBestHold_.emplace_back(companyRootFolder + "trainBestHold/");
        paths.testBestHold_.emplace_back(companyRootFolder + "testBestHold/");

        paths.trainTraditionBestHold_.emplace_back(companyRootFolder + "trainTraditionBestHold/");
        paths.testTraditionBestHold_.emplace_back(companyRootFolder + "testTraditionBestHold/");
    }
    if (info_->debug_)
    {
        paths.trainFilePaths_[info_->techIndex_].clear();
    }
}

void CompanyInfo::store_date_price(const fs::path &priceFilePath)
{
    std::vector<std::vector<std::string>> priceFile = read_data(priceFilePath);
    totalDays_ = static_cast<int>(priceFile.size()) - 1;
    date_.resize(totalDays_);
    price_.resize(totalDays_);
    for (int i = 1, j = 0; i <= totalDays_; i++)
    {
        date_[i - 1] = priceFile[i][0];
        if (!is_double(priceFile[i][4]))
        {
            price_[i - 1] = price_[i - 2];
        }
        else
        {
            price_[i - 1] = std::stod(priceFile[i][4]);
        }
        if (j == 0 && date_[i - 1].substr(0, 7) == info_->testStartYear_)
        {
            testStartRow_ = i - 1;
            j++;
        }
        else if (j == 1 && date_[i - 1].substr(0, 7) == info_->testEndYear_)
        {
            testEndRow_ = i - 2;
            j++;
        }
    }
    testDays_ = testEndRow_ - testStartRow_ + 1;
    oneYearDays_ = testDays_ / info_->testLength_;
}

void CompanyInfo::create_folder(Path &paths)
{
    if (!info_->mixedTech_)
    {
        fs::create_directories(paths.techOuputPaths_[info_->techIndex_]);
    }
    fs::create_directories(paths.trainHoldFilePaths_[info_->techIndex_]);
    fs::create_directories(paths.testHoldFilePaths_[info_->techIndex_]);
    fs::create_directories(paths.trainTraditionHoldFilePaths_[info_->techIndex_]);
    fs::create_directories(paths.testTraditionHoldFilePaths_[info_->techIndex_]);
    fs::create_directories(paths.trainBestHold_[info_->techIndex_]);
    fs::create_directories(paths.testBestHold_[info_->techIndex_]);
    fs::create_directories(paths.trainTraditionBestHold_[info_->techIndex_]);
    fs::create_directories(paths.testTraditionBestHold_[info_->techIndex_]);
    for (const auto &i : info_->slidingWindows_)
    {
        fs::create_directories(paths.trainFilePaths_[info_->techIndex_] + i);
        fs::create_directories(paths.testFilePaths_[info_->techIndex_] + i);
        fs::create_directories(paths.trainTraditionFilePaths_[info_->techIndex_] + i);
        fs::create_directories(paths.testTraditionFilePaths_[info_->techIndex_] + i);
    }
}

void CompanyInfo::find_table_start_row()
{
    int longestTrainMonth = -1;
    for (const auto &windowComponent : info_->slidingWindowPairs_)
    {
        int trainMonth;
        if (std::get<1>(windowComponent.second) == 'M')
        {
            trainMonth = std::get<2>(windowComponent.second);
        }
        else
        {
            trainMonth = 12;
        }
        if (std::get<1>(windowComponent.second) == 'M' && trainMonth > longestTrainMonth)
        {
            longestTrainMonth = trainMonth;
        }
    }
    if (longestTrainMonth == -1)
    {
        longestTrainMonth = 12;
    }
    for (int i = testStartRow_ - 1, monthCount = 0; i >= 1; i--)
    {
        if (date_[i].substr(5, 2) != date_[i - 1].substr(5, 2))
        {
            monthCount++;
            if (monthCount == longestTrainMonth)
            {
                tableStartRow_ = i - 20;
                break;
            }
        }
    }
    if (tableStartRow_ == -1)
    {
        std::cout << "can't find longestTrainRow_" << std::endl;
        std::exit(1);
    }
}

void CompanyInfo::store_tech_to_vector(int techIndex)
{
    if (techIndex < 0 || techIndex >= static_cast<int>(cal_tech_.size()))
    {
        std::cout << "invalid techIndex for output_tech_file: " << techIndex
                  << " (mixed tech cannot generate a single tech file)" << std::endl;
        std::exit(1);
    }
    std::cout << "calculating " << companyName_ << " " << info_->techType_ << std::endl;
    std::vector<double> tmp;
    techTable_.emplace_back(tmp);
    (this->*cal_tech_[techIndex])(tmp);
    std::cout << "done calculating" << std::endl;
}

void CompanyInfo::cal_SMA(std::vector<double> &tmp)
{
    for (int period = 1; period < 257; period++)
    {
        for (int dateRow = period - 1; dateRow < totalDays_; dateRow++)
        {
            double maRangePriceSum = 0;
            for (int i = dateRow, j = period; j > 0; i--, j--)
            {
                maRangePriceSum += price_[i];
            }
            tmp.emplace_back(maRangePriceSum / period);
        }
        techTable_.emplace_back(tmp);
        tmp.clear();
    }
}

void CompanyInfo::cal_WMA(std::vector<double> &tmp)
{
    for (int period = 1; period < 257; period++)
    {
        for (int dateRow = period - 1; dateRow < totalDays_; dateRow++)
        {
            double weightedPriceSum = 0;
            int totalWeight = 0;
            for (int weight = period, tmpDateRow = dateRow; weight > 0; weight--, tmpDateRow--)
            {
                weightedPriceSum += price_[tmpDateRow] * weight;
                totalWeight += weight;
            }
            tmp.emplace_back(weightedPriceSum / totalWeight);
        }
        techTable_.emplace_back(tmp);
        tmp.clear();
    }
}

void CompanyInfo::cal_EMA(std::vector<double> &tmp)
{
    for (int period = 1; period < 257; period++)
    {
        double alpha = 2.0 / (static_cast<double>(period) + 1.0);
        double ema = 0;
        for (int dateRow = 0; dateRow < totalDays_; dateRow++)
        {
            if (dateRow == 0)
            {
                ema = price_[dateRow];
            }
            else
            {
                ema = price_[dateRow] * alpha + (1.0 - alpha) * tmp[dateRow - 1];
            }
            tmp.emplace_back(ema);
        }
        techTable_.emplace_back(tmp);
        tmp.clear();
    }
}

void CompanyInfo::cal_RSI(std::vector<double> &tmp)
{
    std::vector<double> priceGainLoss(totalDays_ - 1);
    for (int priceDateRow = 1; priceDateRow < totalDays_; priceDateRow++)
    {
        priceGainLoss[priceDateRow - 1] = price_[priceDateRow] - price_[priceDateRow - 1];
    }
    for (int rsiPeriod = 1; rsiPeriod < 257; rsiPeriod++)
    {
        double rsi, gain = 0, loss = 0, avgGain = 0, avgLoss = 0;
        for (int row = 0; row < rsiPeriod; row++)
        {
            if (priceGainLoss[row] >= 0)
            {
                gain += priceGainLoss[row];
            }
            else
            {
                loss += -priceGainLoss[row];
            }
        }
        avgGain = gain / rsiPeriod;
        avgLoss = loss / rsiPeriod;
        rsi = 100.0 - (100.0 / (1 + (avgGain / avgLoss)));
        tmp.emplace_back(rsi);
        double preAvgGain = avgGain, preAvgLoss = avgLoss;
        for (int i = rsiPeriod; i < totalDays_ - 1; i++)
        {
            if (priceGainLoss[i] >= 0)
            {
                rsi = 100.0 - (100.0 / (1 + (((preAvgGain * (rsiPeriod - 1) + priceGainLoss[i]) /
                                              (preAvgLoss * (rsiPeriod - 1))))));
                preAvgGain = (preAvgGain * (rsiPeriod - 1) + priceGainLoss[i]) / rsiPeriod;
                preAvgLoss = (preAvgLoss * (rsiPeriod - 1)) / rsiPeriod;
            }
            else
            {
                rsi = 100.0 - (100.0 / (1 + ((preAvgGain * (rsiPeriod - 1)) /
                                             (preAvgLoss * (rsiPeriod - 1) - priceGainLoss[i]))));
                preAvgGain = (preAvgGain * (rsiPeriod - 1)) / rsiPeriod;
                preAvgLoss = (preAvgLoss * (rsiPeriod - 1) - priceGainLoss[i]) / rsiPeriod;
            }
            if (std::isnan(rsi))
            {
                rsi = 100;
            }
            tmp.emplace_back(rsi);
        }
        techTable_.emplace_back(tmp);
        tmp.clear();
    }
}

void CompanyInfo::output_tech_file(int techIndex)
{
    if (techIndex < 0 || techIndex >= static_cast<int>(cal_tech_.size()))
    {
        std::cout << "invalid techIndex for output_tech_file: " << techIndex << std::endl;
        std::exit(1);
    }
    fs::create_directories(paths_.techOuputPaths_[techIndex]);
    store_tech_to_vector(techIndex);
    std::cout << "saving " << info_->techType_ << " file" << std::endl;
    for (int techPeriod = 1; techPeriod < 257; techPeriod++)
    {
        if (techPeriod % 10 == 0)
        {
            std::cout << ".";
        }
        std::ofstream out;
        set_techFile_title(out, techPeriod, techIndex);
        int techSize = static_cast<int>(techTable_[techPeriod].size());
        int dateRow = 0;
        switch (techIndex)
        {
            case 0:
            case 1:
                dateRow = techPeriod - 1;
                break;
            case 2:
                dateRow = 0;
                break;
            case 3:
                dateRow = techPeriod;
                break;
            default:
                std::cout << "output_tech exception" << std::endl;
                std::exit(1);
        }
        for (int i = 0; i < techSize; i++, dateRow++)
        {
            out << date_[dateRow] << "," << set_precision(techTable_[techPeriod][i]) << std::endl;
        }
        out.close();
    }
    std::cout << std::endl;
    techTable_.clear();
}

void CompanyInfo::set_techFile_title(std::ofstream &out, int techPerid, int techIndex)
{
    std::string fileName = paths_.techOuputPaths_[techIndex] + companyName_ + "_" + info_->allTech_[techIndex];
    if (techPerid < 10)
    {
        out.open(fileName + "_00" + std::to_string(techPerid) + ".csv");
    }
    else if (techPerid >= 10 && techPerid < 100)
    {
        out.open(fileName + "_0" + std::to_string(techPerid) + ".csv");
    }
    else
    {
        out.open(fileName + "_" + std::to_string(techPerid) + ".csv");
    }
}
