#include "runner/test.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <tuple>

#include "utils/functions.h"

namespace fs = std::filesystem;

Test::Test(CompanyInfo *company) : Train(company) {}

Test::Test(CompanyInfo *company, std::string algoOrTrad, std::vector<int> /*additionTable*/)
    : Train(company), algoOrTrad_(std::move(algoOrTrad))
{
    std::cout << "test " << company_->info_->techType_ << std::endl;
    set_tables();
    set_particle();
    set_train_test_file_path();
    for (const auto &windowName : company_->info_->slidingWindows_)
    {
        if (windowName != "A2A")
        {
            TrainWindow window(*company_, windowName);
            if (window.interval_[0] >= 0)
            {
                test_a_window(window);
            }
            else
            {
                std::cout << "no " << window.windowName_ << " train window in " << company_->companyName_;
                std::cout << ", skip this window" << std::endl;
            }
        }
    }
}

void Test::set_particle()
{
    p_.init(company_, company_->info_->techIndex_);
    p_.tables_ = &tables_;
}

void Test::set_train_test_file_path()
{
    if (algoOrTrad_ == "algo")
    {
        paths_.trainFilePaths_ = company_->paths_.trainFilePaths_[company_->info_->techIndex_];
        paths_.testFileOutputPath_ = company_->paths_.testFilePaths_[company_->info_->techIndex_];
    }
    else if (algoOrTrad_ == "tradition")
    {
        paths_.trainFilePaths_ = company_->paths_.trainTraditionFilePaths_[company_->info_->techIndex_];
        paths_.testFileOutputPath_ = company_->paths_.testTraditionFilePaths_[company_->info_->techIndex_];
    }
}

void Test::test_a_window(TrainWindow &window)
{
    std::cout << window.windowName_ << std::endl;
    std::string outputPath = paths_.testFileOutputPath_ + window.windowName_ + "/";
    fs::create_directories(outputPath);
    std::vector<fs::path> trainFilePaths = get_path(paths_.trainFilePaths_ + window.windowName_);
    std::vector<std::vector<std::string>> thisTrainFiles;
    check_exception(trainFilePaths, window);
    auto [intervalIter, filePathIndex] = std::tuple{window.TestWindow::interval_.begin(), 0};
    for (; intervalIter != window.TestWindow::interval_.end(); intervalIter += 2, filePathIndex++)
    {
        thisTrainFiles = read_data(trainFilePaths[filePathIndex]);
        p_.reset();
        set_strategies(thisTrainFiles);
        p_.record_train_test_data(*intervalIter, *(intervalIter + 1), nullptr, &thisTrainFiles);
        output_train_file(intervalIter, outputPath, p_.trainOrTestData_);
    }
}

void Test::check_exception(std::vector<fs::path> &trainFilePaths, TestWindow &window)
{
    if (static_cast<int>(trainFilePaths.size()) != window.intervalSize_ / 2)
    {
        std::cout << company_->companyName_ << " " << window.windowName_
                  << " test interval number is not equal to train file number" << std::endl;
        std::exit(1);
    }
}

void Test::set_strategies(std::vector<std::vector<std::string>> &thisTrainFile)
{
    int buyIndex = find_index_of_string_in_vec(company_->info_->allTech_, thisTrainFile[12][0]);
    std::vector<int> buyStrategy = change_vec_string_to_int(thisTrainFile[13]);
    int sellIndex = find_index_of_string_in_vec(company_->info_->allTech_, thisTrainFile[14][0]);
    std::vector<int> sellStrategy = change_vec_string_to_int(thisTrainFile[15]);
    p_.set_strategy(buyIndex, buyStrategy, sellIndex, sellStrategy);
}

BH::BH(CompanyInfo &company, const std::string &startDate, const std::string &endDate)
{
    int startRow = find_index_of_string_in_vec(company.date_, startDate);
    int endRow = find_index_of_string_in_vec(company.date_, endDate);
    int stockHold = static_cast<int>(company.info_->iniFundLV_ / company.price_[startRow]);
    double remain = company.info_->iniFundLV_ - stockHold * company.price_[startRow];
    remain += stockHold * company.price_[endRow];
    BHRoR = ((remain - company.info_->iniFundLV_) / company.info_->iniFundLV_);
}

Tradition::Tradition(CompanyInfo *company) : Train(company)
{
    std::cout << "train tradition " << company_->info_->techType_ << std::endl;
    if (!company_->info_->mixedTech_ || (company_->info_->mixedTech_ && company_->info_->mixType_ == 2))
    {
        set_tables();
        set_tradition_strategy();
        create_particles();
    }
    else
    {
        switch (company_->info_->mixType_)
        {
            case 0:
            case 3:
            {
                TechTable checkStartRow(company_, 0, true);
                break;
            }
            case 1:
                set_tables();
                break;
            default:
                break;
        }
    }
    for (const auto &windowName : company_->info_->slidingWindows_)
    {
        TrainWindow window(*company_, windowName);
        if (window.interval_[0] >= 0)
        {
            train_a_tradition_window(window);
        }
        else
        {
            std::cout << window.windowName_ << " train window is too old, skip this window" << std::endl;
        }
    }
}

void Tradition::set_tradition_strategy()
{
    if (company_->info_->mixedTech_ && company_->info_->mixType_ == 2)
    {
        for (const auto &buyStrategy : allTraditionStrategy_[company_->info_->techIndexs_[0]])
        {
            for (const auto &sellStrategy : allTraditionStrategy_[company_->info_->techIndexs_[1]])
            {
                std::vector<int> tmpStrategy;
                tmpStrategy.insert(tmpStrategy.end(), buyStrategy.begin(), buyStrategy.end());
                tmpStrategy.insert(tmpStrategy.end(), sellStrategy.begin(), sellStrategy.end());
                if (company_->info_->techIndexs_[0] == 0)
                {
                    tmpStrategy = std::vector<int>(tmpStrategy.begin() + 2, tmpStrategy.end());
                }
                else if (company_->info_->techIndexs_[1] == 0)
                {
                    tmpStrategy = std::vector<int>(tmpStrategy.begin(), tmpStrategy.end() - 2);
                }
                traditionStrategy_.emplace_back(tmpStrategy);
            }
        }
    }
    else if (!company_->info_->mixedTech_)
    {
        traditionStrategy_ = allTraditionStrategy_[company_->info_->techIndex_];
    }
    traditionStrategyNum_ = static_cast<int>(traditionStrategy_.size());
}

void Tradition::create_particles()
{
    Particle p(company_, company_->info_->techIndex_);
    p.tables_ = &tables_;
    for (int i = 0; i < traditionStrategyNum_; i++)
    {
        particles_.emplace_back(p);
    }
}

void Tradition::train_a_tradition_window(TrainWindow &window)
{
    std::cout << window.windowName_ << std::endl;
    std::string outputPath =
        company_->paths_.trainTraditionFilePaths_[company_->info_->techIndex_] + window.windowName_ + "/";
    fs::create_directories(outputPath);
    if (company_->info_->mixedTech_ && company_->info_->mixType_ != 2)
    {
        train_mixed(outputPath, window, company_->paths_.trainTraditionFilePaths_);
    }
    else
    {
        for (auto intervalIter = window.interval_.begin(); intervalIter != window.interval_.end(); intervalIter += 2)
        {
            for (int strategyIndex = 0; strategyIndex < traditionStrategyNum_; strategyIndex++)
            {
                particles_[strategyIndex].reset();
                if (!company_->info_->mixedTech_)
                {
                    particles_[strategyIndex].set_strategy(company_->info_->techIndex_,
                                                           traditionStrategy_[strategyIndex],
                                                           company_->info_->techIndex_,
                                                           traditionStrategy_[strategyIndex]);
                }
                else if (company_->info_->mixedTech_ && company_->info_->mixType_ == 2)
                {
                    std::vector<int> buystrategy(
                        traditionStrategy_[strategyIndex].begin(),
                        traditionStrategy_[strategyIndex].begin() + particles_[strategyIndex].buyVariNum_);
                    std::vector<int> sellstrategy(
                        traditionStrategy_[strategyIndex].begin() + particles_[strategyIndex].buyVariNum_,
                        traditionStrategy_[strategyIndex].end());
                    particles_[strategyIndex].set_strategy(company_->info_->techIndexs_[0], buystrategy,
                                                           company_->info_->techIndexs_[1], sellstrategy);
                }
                particles_[strategyIndex].trade(*intervalIter, *(intervalIter + 1));
            }
            std::stable_sort(particles_.begin(), particles_.end(),
                             [](const Particle &a, const Particle &b) { return a.RoR_ > b.RoR_; });
            particles_[0].record_train_test_data(*intervalIter, *(intervalIter + 1));
            output_train_file(intervalIter, outputPath, particles_[0].trainOrTestData_);
        }
    }
}

HoldFile::HoldFile(CompanyInfo *company, std::string trainOrTest, const std::string &algoOrTrad)
    : Test(company),
      trainOrTest_(std::move(trainOrTest)),
      isTrain_([&]()
               {
                   if (trainOrTest_ == "train")
                       return true;
                   if (trainOrTest_ == "test")
                       return false;
                   std::exit(1);
               }()),
      isTradition_([&]()
                   {
                       if (algoOrTrad == "algo")
                           return false;
                       if (algoOrTrad == "tradition")
                           return true;
                       std::exit(1);
                   }())
{
    set_paths_create_Folder();
    set_tables();
    set_particle();
    std::vector<std::vector<std::string>> thisTargetFile;
    for (const auto &windowName : company_->info_->slidingWindows_)
    {
        if (windowName == "A2A" && !isTrain_)
        {
            continue;
        }
        TrainWindow window(*company_, windowName);
        if (window.interval_[0] > 0)
        {
            std::vector<fs::path> filePaths = get_path(targetWindowPaths_ + windowName);
            p_.push_holdData_column_Name(true, holdData_, holdDataPtr_, windowName);
            cal_hold(filePaths, thisTargetFile, window);
        }
    }
}

void HoldFile::set_paths_create_Folder()
{
    auto set_path = [](const std::string &targetWindowPaths, const std::string &holdFileOuputPath)
    {
        fs::create_directories(holdFileOuputPath);
        return std::tuple{targetWindowPaths, holdFileOuputPath};
    };
    std::string trainFilePaths;
    std::string holdFilePath;
    if (isTrain_ && !isTradition_)
    {
        trainFilePaths = company_->paths_.trainFilePaths_[company_->info_->techIndex_];
        holdFilePath = company_->paths_.trainHoldFilePaths_[company_->info_->techIndex_];
    }
    else if (!isTrain_ && !isTradition_)
    {
        trainFilePaths = company_->paths_.testFilePaths_[company_->info_->techIndex_];
        holdFilePath = company_->paths_.testHoldFilePaths_[company_->info_->techIndex_];
    }
    else if (isTrain_ && isTradition_)
    {
        trainFilePaths = company_->paths_.trainTraditionFilePaths_[company_->info_->techIndex_];
        holdFilePath = company_->paths_.trainTraditionHoldFilePaths_[company_->info_->techIndex_];
    }
    else
    {
        trainFilePaths = company_->paths_.testTraditionFilePaths_[company_->info_->techIndex_];
        holdFilePath = company_->paths_.testTraditionHoldFilePaths_[company_->info_->techIndex_];
    }
    std::tie(targetWindowPaths_, holdFileOuputPath_) = set_path(trainFilePaths, holdFilePath);
}

void HoldFile::cal_hold(std::vector<fs::path> &filePaths, std::vector<std::vector<std::string>> &thisTargetFile,
                        TrainWindow &window)
{
    std::cout << "output " << window.windowName_ << " hold" << std::endl;
    std::vector<int> interval = isTrain_ ? window.interval_ : window.TestWindow::interval_;
    auto [filePathIter, intervalIter] = std::tuple{filePaths.begin(), interval.begin()};
    double fundLV = company_->info_->iniFundLV_;
    p_.BHremain_ = company_->info_->iniFundLV_;
    for (int periodIndex = 0; periodIndex < window.intervalSize_ / 2; periodIndex++, filePathIter++, intervalIter += 2)
    {
        thisTargetFile = read_data(*filePathIter);
        p_.reset();
        p_.remain_ = fundLV;
        set_strategies(thisTargetFile);
        p_.hold1OrHold2_ = 1;
        p_.record_train_test_data(*intervalIter, *(intervalIter + 1), holdDataPtr_, &thisTargetFile);
        fundLV = p_.remain_;
    }
    out_.open(holdFileOuputPath_ + company_->info_->techType_ + "_" + trainOrTest_ + "_" + company_->companyName_ +
              "_" + window.windowName_ + "_hold.csv");
    out_ << holdData_;
    out_.close();
}
