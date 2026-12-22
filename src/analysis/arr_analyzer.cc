#include "analysis/arr_analyzer.h"

#include <algorithm>
#include <cmath>
#include <iostream>

#include "data/tech_table.h"
#include "runner/test.h"
#include "utils/functions.h"

namespace fs = std::filesystem;

CalARR::CalARR(std::vector<fs::path> &companyPricePaths, std::string trainOrTest, Info &info)
    : info_(info), companyPricePaths_(companyPricePaths), trainOrTest_(std::move(trainOrTest))
{
    trainOrTestIndex_ = find_index_of_string_in_vec(trainOrTestVec_, trainOrTest_);
    for (auto &companyPricePath : companyPricePaths_)
    {
        CompanyInfo company(companyPricePath, info_);
        TechTable checkStartRow(&company, company.info_->techIndex_ > 3 ? 0 : company.info_->techIndex_, true);
        CalOneCompanyARR calOneCompanyARR(company, allCompanyWindowsARR_, allCompanyWindowRank_, trainOrTestIndex_);
        auto output_company_all_window_ARR = [](std::ofstream &out, const std::string &outputData)
        {
            out << outputData;
            out.close();
        };
        std::ofstream out(company.paths_.companyRootPaths_[company.info_->techIndex_] + company.companyName_ + "_" +
                          trainOrTest_ + "RoR.csv");
        output_company_all_window_ARR(out, calOneCompanyARR.allRoRData_.algoRoRoutData_);
        out.open(company.paths_.companyRootPaths_[company.info_->techIndex_] + company.companyName_ + "_" +
                 trainOrTest_ + "TraditionRoR.csv");
        output_company_all_window_ARR(out, calOneCompanyARR.allRoRData_.traditionRoRoutData_);
    }
    output_all_ARR();
    output_all_window_rank(0);
}

void CalARR::output_all_ARR()
{
    std::ofstream ARRout(info_.rootFolder_ + trainOrTest_ + "_ARR_ARR_sorted_" + info_.techType_ + ".csv");
    output_ARR(ARRout);
    std::for_each(allCompanyWindowsARR_.begin(), allCompanyWindowsARR_.end(),
                  [](CompanyWindowARRContainer &eachCompanyContainer)
                  {
                      std::sort(eachCompanyContainer.windowsARR_.begin(), eachCompanyContainer.windowsARR_.end(),
                                [](const WindowARR &w1, const WindowARR &w2)
                                { return w1.windowName_ < w2.windowName_; });
                  });
    ARRout.open(info_.rootFolder_ + trainOrTest_ + "_ARR_name_sorted_" + info_.techType_ + ".csv");
    output_ARR(ARRout);
}

void CalARR::output_ARR(std::ofstream &ARRout)
{
    for (auto &company : allCompanyWindowsARR_)
    {
        ARRout << "=====" << company.companyName_ << "=====";
        ARRout << "," << info_.techType_ << " algo," << info_.techType_ << " Tradition,";
        if (trainOrTest_ == "train")
            ARRout << "B&H";
        ARRout << "\n";
        for (auto &eachARR : company.windowsARR_)
        {
            ARRout << eachARR.windowName_ << ",";
            ARRout << set_precision(eachARR.algoARR_) << ",";
            ARRout << set_precision(eachARR.traditionARR_) << ",";
            if (trainOrTest_ == "train")
                ARRout << set_precision(eachARR.BHARR_) << ",";
            ARRout << "\n";
        }
    }
    ARRout.close();
}

void CalARR::output_all_window_rank(int rankType)
{
    std::vector<std::string> windowSort = remove_A2A_and_sort();
    std::ofstream rankOut(info_.rootFolder_ + trainOrTest_ + "_windowRank_" + info_.techType_ + ".csv");
    rankOut << "algo window rank\n,";
    for (auto &windowName : windowSort)
    {
        rankOut << windowName << ",";
    }
    rankOut << std::endl;
    switch (rankType)
    {
        case 0:
        {
            for (auto &i : allCompanyWindowRank_)
            {
                rankOut << i.companyName_ << ",";
                for (auto &j : i.algoWindowRank_)
                {
                    rankOut << j << ",";
                }
                rankOut << std::endl;
            }
            rankOut << "\n\ntradition window rank\n";
            for (auto &i : allCompanyWindowRank_)
            {
                rankOut << i.companyName_ << ",";
                for (auto &j : i.traditionWindowRank_)
                {
                    rankOut << j << ",";
                }
                rankOut << std::endl;
            }
            break;
        }
        case 1:
        {
            for (auto &company : allCompanyWindowsARR_)
            {
                rankOut << company.companyName_ << ",";
                if (trainOrTest_ == "train")
                    rankOut << "B&H";
                for (auto &eachARR : company.windowsARR_)
                {
                    rankOut << set_precision(eachARR.algoARR_) << ",";
                    if (trainOrTest_ == "train")
                        rankOut << set_precision(eachARR.BHARR_) << ",";
                }
                rankOut << "\n";
            }
            rankOut << "\n\ntradition window rank\n";
            for (auto &company : allCompanyWindowsARR_)
            {
                rankOut << company.companyName_ << ",";
                if (trainOrTest_ == "train")
                    rankOut << "B&H";
                for (auto &eachARR : company.windowsARR_)
                {
                    rankOut << set_precision(eachARR.traditionARR_) << ",";
                    if (trainOrTest_ == "train")
                        rankOut << set_precision(eachARR.BHARR_) << ",";
                }
                rankOut << "\n";
            }
            break;
        }
    }
    rankOut.close();
}

std::vector<std::string> CalARR::remove_A2A_and_sort()
{
    std::vector<std::string> windowSort = info_.slidingWindows_;
    auto A2Aiter = std::find(windowSort.begin(), windowSort.end(), "A2A");
    if (A2Aiter != windowSort.end())
        windowSort.erase(A2Aiter);
    windowSort.emplace_back("B&H");
    std::sort(windowSort.begin(), windowSort.end());
    return windowSort;
}

CalARR::CalOneCompanyARR::CalOneCompanyARR(CompanyInfo &company,
                                           std::vector<CompanyWindowARRContainer> &allCompanyWindowsARR,
                                           std::vector<Rank> &allCompanyWindowRank, int trainOrTestIndex)
    : company_(company),
      allCompanyWindowsARR_(allCompanyWindowsARR),
      allCompanyWindowRank_(allCompanyWindowRank),
      trainOrTestIndex_(trainOrTestIndex)
{
    set_filePath();
    thisCompanyWindowARR_.companyName_ = company_.companyName_;
    for (auto &windowName : company_.info_->slidingWindows_)
    {
        if (windowName != "A2A")
        {
            TrainWindow window(company_, windowName);
            if (window.interval_[0] >= 0)
            {
                cal_windows_ARR(window);
            }
            else
            {
                std::cout << "no " << window.windowName_ << " train window in " << company_.companyName_;
                std::cout << ", skip this window" << std::endl;
            }
        }
    }
    thisCompanyWindowARR_.windowsARR_.emplace_back(cal_BH_ARR());
    rank_algo_and_tradition_window(thisCompanyWindowARR_.windowsARR_);
    allCompanyWindowsARR_.emplace_back(thisCompanyWindowARR_);
}

void CalARR::CalOneCompanyARR::set_filePath()
{
    if (trainOrTestIndex_ == 0)
    {
        trainOrTestPaths_ = {company_.paths_.trainFilePaths_[company_.info_->techIndex_],
                             company_.paths_.trainTraditionFilePaths_[company_.info_->techIndex_]};
    }
    else
    {
        trainOrTestPaths_ = {company_.paths_.testFilePaths_[company_.info_->techIndex_],
                             company_.paths_.testTraditionFilePaths_[company_.info_->techIndex_]};
    }
}

void CalARR::CalOneCompanyARR::cal_windows_ARR(TrainWindow &window)
{
    tmpWinodwARR_.algoARR_ = cal_one_ARR(allRoRData_.algoRoRoutData_, window, trainOrTestPaths_.front(), false);
    tmpWinodwARR_.traditionARR_ = cal_one_ARR(allRoRData_.traditionRoRoutData_, window, trainOrTestPaths_.back(), true);
    if (trainOrTestIndex_ == 0)
    {
        std::string trainStartDate = company_.date_[window.interval_.front() + company_.tableStartRow_];
        std::string trainEndDate = company_.date_[window.interval_.back() + company_.tableStartRow_];
        BH bh(company_, trainStartDate, trainEndDate);
        tmpWinodwARR_.BHARR_ =
            std::pow(bh.BHRoR + 1.0,
                     1.0 / static_cast<double>(window.interval_.back() - window.interval_.front() + 1) *
                         company_.oneYearDays_) -
            1.0;
    }
    tmpWinodwARR_.windowName_ = window.windowName_;
    thisCompanyWindowARR_.windowsARR_.emplace_back(tmpWinodwARR_);
}

double CalARR::CalOneCompanyARR::cal_one_ARR(std::string &RoRoutData, TrainWindow &window, std::string &stratgyFilePath,
                                             bool tradition)
{
    RoRoutData += window.windowName_ + ",";
    double totalRoR = 0;
    if (!fs::exists(stratgyFilePath + window.windowName_))
    {
        return -1;
    }
    std::vector<fs::path> strategyPaths = get_path(stratgyFilePath + window.windowName_);
    auto [filePathIter, intervalIter] = std::tuple{strategyPaths.begin(), window.interval_.begin()};
    for (; filePathIter != strategyPaths.end(); filePathIter++, intervalIter += 2)
    {
        RoRoutData += compute_and_record_window_RoR(strategyPaths, filePathIter, totalRoR, tradition, intervalIter);
    }
    double windowARR = 0;
    if (trainOrTestIndex_ == 0)
    {
        totalRoR = totalRoR / (window.intervalSize_ / 2);
        windowARR = std::pow(totalRoR--, company_.oneYearDays_) - 1.0;
    }
    else
    {
        windowARR = std::pow(totalRoR--, 1.0 / company_.info_->testLength_) - 1.0;
    }
    RoRoutData += ",,,,,,,,,," + window.windowName_ + "," + set_precision(totalRoR) + "," + set_precision(windowARR) +
                  "\n\n";
    return windowARR;
}

std::string CalARR::CalOneCompanyARR::compute_and_record_window_RoR(std::vector<fs::path> &strategyPaths,
                                                                    const std::vector<fs::path>::iterator &filePathIter,
                                                                    double &totalRoR, bool /*tradition*/,
                                                                    std::vector<int>::iterator &intervalIter)
{
    std::vector<std::vector<std::string>> file = read_data(*filePathIter);
    double RoR = std::stod(file[10][1]);
    std::string push;
    auto cal_ARR = [](double periodDays, double periodRoR) { return std::pow(periodRoR / 100.0 + 1.0, 1.0 / periodDays); };
    if (filePathIter == strategyPaths.begin())
    {
        if (trainOrTestIndex_ == 0)
        {
            totalRoR = cal_ARR(*(intervalIter + 1) - *(intervalIter) + 1.0, RoR);
        }
        else
        {
            totalRoR = RoR / 100.0 + 1.0;
        }
        push += filePathIter->stem().string() + ",";
    }
    else
    {
        if (trainOrTestIndex_ == 0)
        {
            totalRoR += cal_ARR(*(intervalIter + 1) - *(intervalIter) + 1.0, RoR);
        }
        else
        {
            totalRoR = totalRoR * (RoR / 100.0 + 1.0);
        }
        push += "," + filePathIter->stem().string() + ",";
    }

    push += file[10][1] + ",";
    for (const auto &s : file[13])
    {
        push += s + ",";
    }
    push += ",";
    for (const auto &s : file[15])
    {
        push += s + ",";
    }
    push += "\n";
    return push;
}

CalARR::WindowARR CalARR::CalOneCompanyARR::cal_BH_ARR()
{
    BH bh(company_, company_.date_[company_.testStartRow_], company_.date_[company_.testEndRow_]);
    tmpWinodwARR_.windowName_ = "B&H";
    tmpWinodwARR_.algoARR_ = std::pow(bh.BHRoR + 1.0, 1.0 / company_.info_->testLength_) - 1.0;
    tmpWinodwARR_.traditionARR_ = tmpWinodwARR_.algoARR_;
    tmpWinodwARR_.BHARR_ = tmpWinodwARR_.algoARR_;
    return tmpWinodwARR_;
}

void CalARR::CalOneCompanyARR::rank_algo_and_tradition_window(std::vector<WindowARR> &windowsARR)
{
    Rank tmpRank;
    tmpRank.companyName_ = company_.companyName_;
    sort_by_tradition_ARR(windowsARR);
    rank_window(windowsARR);
    sort_by_window_name(windowsARR);
    for (auto &windowARR : windowsARR)
    {
        tmpRank.traditionWindowRank_.emplace_back(windowARR.rank_);
    }
    sort_by_algo_ARR(windowsARR);
    rank_window(windowsARR);
    sort_by_window_name(windowsARR);
    for (auto &windowARR : windowsARR)
    {
        tmpRank.algoWindowRank_.emplace_back(windowARR.rank_);
    }
    sort_by_algo_ARR(windowsARR);
    allCompanyWindowRank_.emplace_back(tmpRank);
}

void CalARR::CalOneCompanyARR::sort_by_tradition_ARR(std::vector<WindowARR> &windowsARR)
{
    std::sort(windowsARR.begin(), windowsARR.end(),
              [](const WindowARR &w1, const WindowARR &w2) { return w1.traditionARR_ > w2.traditionARR_; });
}

void CalARR::CalOneCompanyARR::rank_window(std::vector<WindowARR> &windowsARR)
{
    for (std::size_t i = 0; i < windowsARR.size(); i++)
    {
        windowsARR[i].rank_ = static_cast<int>(i) + 1;
    }
}

void CalARR::CalOneCompanyARR::sort_by_window_name(std::vector<WindowARR> &windowsARR)
{
    std::sort(windowsARR.begin(), windowsARR.end(),
              [](const WindowARR &w1, const WindowARR &w2) { return w1.windowName_ < w2.windowName_; });
}

void CalARR::CalOneCompanyARR::sort_by_algo_ARR(std::vector<WindowARR> &windowsARR)
{
    std::sort(windowsARR.begin(), windowsARR.end(),
              [](const WindowARR &w1, const WindowARR &w2) { return w1.algoARR_ > w2.algoARR_; });
}

MergeARRFile::MergeARRFile(Info *info) : info_(info)
{
    if (info_->techIndexs_.size() > 1)
    {
        std::vector<std::vector<std::vector<std::string>>> files;
        for (auto &techIndex : info_->techIndexs_)
        {
            files.emplace_back(read_data(info_->rootFolder_ + info_->allTech_[techIndex] + "_test_ARR.csv"));
        }
        std::vector<std::vector<std::string>> newFile =
            read_data(info_->rootFolder_ + info_->techType_ + "_test_ARR.csv");
        for (auto &file : files)
        {
            for (std::size_t row = 0; row < file.size(); row++)
            {
                for (std::size_t col = 0; col < file[row].size(); col++)
                {
                    newFile[row].emplace_back(file[row][col]);
                }
            }
        }
        std::ofstream n(info_->rootFolder_ + "merge_" + info_->techType_ + "_ARR.csv");
        for (auto &row : newFile)
        {
            for (auto &col : row)
            {
                n << col << ",";
            }
            n << "\n";
        }
        n.close();
    }
}

SortARRFileBy::SortARRFileBy(std::vector<std::vector<std::string>> &inputFile, int colToSort) : colToSort_(colToSort)
{
    equalIterType equalSignIter = findEqualSign(inputFile);
    sortByARR(inputFile, equalSignIter);
}

SortARRFileBy::SortARRFileBy(Info *info, std::string inpuFileName, int colToSort) : info_(info), colToSort_(colToSort)
{
    sortBy_ = [](int col)
    {
        if (col == 0)
            return "name";
        return "ARR";
    }(colToSort_);
    inpuFileName += ".csv";
    std::vector<std::vector<std::string>> inputFile = read_data(info_->rootFolder_ + inpuFileName);
    equalIterType equalSignIter = findEqualSign(inputFile);
    if (colToSort_ == 0)
        sortByName(inputFile, equalSignIter);
    else
        sortByARR(inputFile, equalSignIter);

    std::ofstream sortedFile(info_->rootFolder_ + cut_string(inpuFileName, '.')[0] + "_sorted_by_" + sortBy_ + ".csv");
    for (auto &row : inputFile)
    {
        for (auto &col : row)
        {
            sortedFile << col << ",";
        }
        sortedFile << "\n";
    }
    sortedFile.close();
}

SortARRFileBy::equalIterType SortARRFileBy::findEqualSign(std::vector<std::vector<std::string>> &inputFile)
{
    equalIterType equalSignIter;
    for (auto iter = inputFile.begin(); iter != inputFile.end(); iter++)
    {
        if ((*iter).front().front() == '=')
        {
            equalSignIter.emplace_back(iter);
        }
    }
    equalSignIter.emplace_back(inputFile.end());
    return equalSignIter;
}

void SortARRFileBy::sortByName(std::vector<std::vector<std::string>> &inputFile, equalIterType &equalSignIter)
{
    (void)inputFile;
    for (std::size_t eachEqualIndex = 0; eachEqualIndex < equalSignIter.size() - 1; eachEqualIndex++)
    {
        std::sort(equalSignIter[eachEqualIndex] + 1, equalSignIter[eachEqualIndex + 1],
                  [](const std::vector<std::string> &s1, const std::vector<std::string> &s2) { return s1[0] < s2[0]; });
    }
}

void SortARRFileBy::sortByARR(std::vector<std::vector<std::string>> &inputFile, equalIterType &equalSignIter)
{
    (void)inputFile;
    for (std::size_t eachEqualIndex = 0; eachEqualIndex < equalSignIter.size() - 1; eachEqualIndex++)
    {
        std::sort(equalSignIter[eachEqualIndex] + 1, equalSignIter[eachEqualIndex + 1],
                  [&](const std::vector<std::string> &s1, const std::vector<std::string> &s2)
                  { return std::stod(s1[colToSort_]) > std::stod(s2[colToSort_]); });
    }
}

FindBestHold::FindBestHold(Info *info, std::string ARRFileName, std::string algoOrTrad)
    : info_(info), trainOrTest_(cut_string(ARRFileName, '_')[0]), algoOrTrad_(std::move(algoOrTrad))
{
    ARRFileName += ".csv";
    techUse_ = [&]()
    {
        std::string sorted = "sorted_";
        std::size_t found = ARRFileName.find(sorted) + sorted.length();
        return cut_string(ARRFileName.substr(found, ARRFileName.length() - found), '.')[0];
    }();
    std::vector<std::vector<std::string>> ARRFile = read_data(info_->rootFolder_ + ARRFileName);
    std::vector<std::vector<std::string>> companyBestWindow1 = findBestWindow(ARRFile);
    SortARRFileBy sortARRFileBy(ARRFile, 2);
    std::vector<std::vector<std::string>> companyBestWindow2 = findBestWindow(ARRFile);
    auto [bestIter1, bestIter2] = std::tuple{companyBestWindow1.begin(), companyBestWindow2.begin()};
    for (; bestIter1 != companyBestWindow1.end(); bestIter1++, bestIter2++)
    {
        (*bestIter1).emplace_back((*bestIter2)[1]);
    }
    copyBestHold(companyBestWindow1);
}

std::vector<std::vector<std::string>> FindBestHold::findBestWindow(std::vector<std::vector<std::string>> &ARRFile)
{
    std::vector<std::vector<std::string>> companyBestWindow;
    for (auto rowIter = ARRFile.begin(); rowIter != ARRFile.end(); rowIter++)
    {
        if ((*rowIter)[0].front() == '=')
        {
            std::vector<std::string> toPush;
            toPush.emplace_back((*rowIter)[0]);
            toPush[0].erase(std::remove(toPush[0].begin(), toPush[0].end(), '='), toPush[0].end());
            for (int addRow = 1; addRow < 5; addRow++)
            {
                if ((*(rowIter + addRow))[0] != "B&H")
                {
                    toPush.emplace_back((*(rowIter + addRow))[0]);
                    break;
                }
            }
            companyBestWindow.emplace_back(toPush);
        }
    }
    return companyBestWindow;
}

void FindBestHold::copyBestHold(std::vector<std::vector<std::string>> &companyBestPeriod)
{
    for (auto &companyBest : companyBestPeriod)
    {
        std::string companyRootPath = info_->rootFolder_ + "result_" + techUse_ + "/" + companyBest[0] + "/";
        if (algoOrTrad_ == "algo")
        {
            start_copy(companyRootPath, "Hold/", "BestHold/", trainOrTest_, companyBest[0], companyBest[1]);
        }
        else if (algoOrTrad_ == "tradition")
        {
            start_copy(companyRootPath, "TraditionHold/", "TraditionBestHold/", trainOrTest_, companyBest[0],
                       companyBest[2]);
        }
    }
}

void FindBestHold::start_copy(const std::string &companyRootPath, const std::string &fromFolder,
                              const std::string &toFolder, const std::string & /*trainOrTest*/,
                              const std::string &company, const std::string &window)
{
    std::string from = companyRootPath + trainOrTest_ + fromFolder + techUse_ + "_" + trainOrTest_ + "_" + company +
                       "_" + window + "_hold.csv";
    std::string to = companyRootPath + trainOrTest_ + toFolder;
    fs::create_directories(to);
    fs::copy(from, to, fs::copy_options::overwrite_existing);
}

ResetFile::ResetFile(CompanyInfo *company) : company_(company)
{
    TechTable checkStartRow(company_, company_->info_->techIndex_ > 3 ? 0 : company_->info_->techIndex_, true);
    std::cout << company_->companyName_ << std::endl;
    for (int i = 0; i < 4; i++)
    {
        for (const auto &windowName : company_->info_->slidingWindows_)
        {
            TrainWindow window(*company_, windowName);
            switch (i)
            {
                case 0:
                    nowPath = company_->paths_.trainFilePaths_[company_->info_->techIndex_];
                    break;
                case 1:
                    nowPath = company_->paths_.trainTraditionFilePaths_[company_->info_->techIndex_];
                    break;
                case 2:
                    nowPath = company_->paths_.testFilePaths_[company_->info_->techIndex_];
                    break;
                case 3:
                    nowPath = company_->paths_.testTraditionFilePaths_[company_->info_->techIndex_];
                    break;
            }
            nowPath += window.windowName_ + "/";
            if (!fs::is_directory(nowPath))
            {
                continue;
            }
            else if (window.interval_[0] > 0)
            {
                std::cout << window.windowName_ << std::endl;
                std::vector<fs::path> allTrainFile = get_path(nowPath);
                for (const auto &filePath : allTrainFile)
                {
                    reset_file(filePath);
                }
            }
        }
    }
}

int ResetFile::reset_file(const fs::path &fileName)
{
    std::vector<std::vector<std::string>> file = read_data(fileName);
    if (file[13].size() > 2)
    {
        file[15] = std::vector<std::string>(file[13].begin() + 2, file[13].begin() + 4);
        file[13] = std::vector<std::string>(file[13].begin(), file[13].begin() + 2);
    }
    else
    {
        return 0;
    }
    out_.open(fileName);
    for (auto &s : file)
    {
        for (const auto &ss : s)
        {
            out_ << ss << ",";
        }
        out_ << "\n";
    }
    out_.close();
    return 0;
}
