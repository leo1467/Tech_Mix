#include "runner/train.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <thread>
#include <tuple>

#include "algo/train_period.h"
#include "utils/functions.h"

namespace fs = std::filesystem;

MixedTechChooseTrainFile::MixedTechChooseTrainFile(CompanyInfo *company, TrainWindow *window,
                                                   std::vector<std::string> &techTrainFilePath)
    : company_(company), window_(window)
{
    std::vector<std::string> trainFilePaths;
    if (company_->info_->mixType_ == 3)
    {
        trainFilePaths.emplace_back(techTrainFilePath[6]);
        trainFilePaths.emplace_back(techTrainFilePath[3]);
        trainFilePaths.emplace_back(techTrainFilePath[0]);
        trainFilePaths.emplace_back(techTrainFilePath[5]);
    }

    int trainFilePathsSize = static_cast<int>(trainFilePaths.size());

    std::vector<std::vector<fs::path>> diffTechTrainFilePath;
    for (const auto &trainPath : trainFilePaths)
    {
        diffTechTrainFilePath.emplace_back(get_path(trainPath + window->windowName_));
    }
    std::vector<std::vector<std::vector<std::string>>> aPeriodTrainFiles(trainFilePathsSize);
    for (int colIndex = 0; colIndex < window_->intervalSize_ / 2; colIndex++)
    {
        for (int rowIndex = 0; rowIndex < trainFilePathsSize; rowIndex++)
        {
            aPeriodTrainFiles[rowIndex] = read_data(diffTechTrainFilePath[rowIndex][colIndex]);
        }
        switch (company_->info_->mixType_)
        {
            case 0:
            case 3:
                find_good_train_file(diffTechTrainFilePath, aPeriodTrainFiles, colIndex);
                break;
            case 1:
                find_mixed_startegies(aPeriodTrainFiles);
                break;
        }
    }
}

void MixedTechChooseTrainFile::find_good_train_file(
    std::vector<std::vector<fs::path>> &diffTechTrainFilePath,
    std::vector<std::vector<std::vector<std::string>>> &aPeriodTrainFiles, int colIndex)
{
    goodTrainFiles_.resize(window_->intervalSize_ / 2);
    std::size_t bestRoRIndex = 0;
    std::vector<double> everyRoR;
    for (auto &trainFile : aPeriodTrainFiles)
    {
        everyRoR.emplace_back(std::stod(trainFile[10][1]));
    }
    bestRoRIndex = std::distance(everyRoR.begin(), std::max_element(everyRoR.begin(), everyRoR.end()));
    goodTrainFiles_[colIndex] = diffTechTrainFilePath[bestRoRIndex][colIndex];
}

void MixedTechChooseTrainFile::find_mixed_startegies(
    std::vector<std::vector<std::vector<std::string>>> &aPeriodTrainFiles)
{
    std::vector<Strategy> strategies;
    Strategy tmp;
    for (auto iter = aPeriodTrainFiles.begin(); iter != aPeriodTrainFiles.end(); iter++)
    {
        std::string tech = (*iter)[12][0];
        tmp.buy_.techIndex_ = find_index_of_string_in_vec(company_->info_->allTech_, tech);
        tmp.buy_.decimal_ = change_vec_string_to_int((*iter)[13]);

        tech = (*iter)[14][0];
        tmp.sell_.techIndex_ = find_index_of_string_in_vec(company_->info_->allTech_, tech);
        tmp.sell_.decimal_ = change_vec_string_to_int((*iter)[15]);

        strategies.emplace_back(tmp);
    }
    std::vector<Strategy> tmps;
    for (auto iIter = strategies.begin(); iIter != strategies.end(); iIter++)
    {
        for (auto jIter = strategies.begin(); jIter != strategies.end(); jIter++)
        {
            tmp.buy_ = (*iIter).buy_;
            tmp.sell_ = (*jIter).sell_;
            tmps.emplace_back(tmp);
        }
    }
    tmps.insert(tmps.begin() + 1, *(tmps.end() - 1));
    tmps.pop_back();
    mixedStrategies_.emplace_back(tmps);
}

TrainMixed::TrainMixed(CompanyInfo *company, std::vector<TechTable> *tablesPtr,
                       std::vector<std::string> trainFilePath, std::string outputPath, TrainWindow *window)
    : company_(company),
      tablesPtr_(tablesPtr),
      trainFilePath_(std::move(trainFilePath)),
      outputPath_(std::move(outputPath)),
      window_(window),
      mixedTechChooseTrainFile_(company, window, trainFilePath_)
{
    switch (company_->info_->mixType_)
    {
        case 1:
            train_mixed_strategies(mixedTechChooseTrainFile_);
            break;
        case 0:
        case 3:
        default:
            break;
    }
}

void TrainMixed::train_mixed_strategies(MixedTechChooseTrainFile &mixedTechChooseTrainFile)
{
    eachIntervalBestP.resize(window_->intervalSize_ / 2);
    Particle p;
    p.init(company_, false);
    p.tables_ = tablesPtr_;
    Particle bestP = p;
    auto [mixedStratagiesIter, intervalIter, intervalIndex] =
        std::tuple{mixedTechChooseTrainFile.mixedStrategies_.begin(), window_->interval_.begin(), 0};
    for (; mixedStratagiesIter != mixedTechChooseTrainFile.mixedStrategies_.end() &&
           intervalIter != window_->interval_.end();
         mixedStratagiesIter++, intervalIter += 2, intervalIndex++)
    {
        bestP.reset();
        for (auto &strategyIter : (*mixedStratagiesIter))
        {
            p.reset();
            p.set_strategy(strategyIter.buy_.techIndex_, strategyIter.buy_.decimal_, strategyIter.sell_.techIndex_,
                           strategyIter.sell_.decimal_);
            p.trade(*intervalIter, *(intervalIter + 1));
            if (p.RoR_ > bestP.RoR_)
            {
                bestP = p;
            }
        }
        if (bestP.RoR_ == 0)
        {
            bestP.set_strategy((*mixedStratagiesIter)[0].buy_.techIndex_, (*mixedStratagiesIter)[0].buy_.decimal_,
                               (*mixedStratagiesIter)[0].sell_.techIndex_, (*mixedStratagiesIter)[0].sell_.decimal_);
        }
        bestP.record_train_test_data(*intervalIter, *(intervalIter + 1));
        eachIntervalBestP[intervalIndex] = bestP;
    }
}

Train::Train(CompanyInfo *company) : company_(company) {}

Train::Train(CompanyInfo company, std::vector<TechTable> &tables, Semaphore &sem) : tablesPtr_(&tables)
{
    Info info = *company.info_;
    company.info_ = &info;
    company_ = &company;
    sem.wait();
    train_a_company();
    sem.notify();
}

Train::Train(CompanyInfo &company, const std::string &startDate, const std::string &endDate)
    : company_(&company), sem_(company.info_->windowThreadNum_)
{
    set_tables();
    int startRow = find_index_of_string_in_vec((*tablesPtr_)[0].date_, startDate);
    int endRow = find_index_of_string_in_vec((*tablesPtr_)[0].date_, endDate);
    std::srand(343);
    company_->paths_.trainFilePaths_[company_->info_->techIndex_].clear();
    TrainAPeriod trainAPeriod(*company_, *tablesPtr_, startRow, endRow);
    print_date_train_file(trainAPeriod.trainData_, startDate, endDate);
}

Train::Train(CompanyInfo &company) : company_(&company), sem_(company.info_->windowThreadNum_)
{
    std::cout << "train " << company_->info_->techType_ << std::endl;
    if (!company_->info_->mixedTech_)
    {
        set_tables();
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
            case 2:
                set_tables();
                break;
            default:
                break;
        }
    }
    train_a_company();
}

void Train::set_tables(std::vector<int> additionTable)
{
    std::vector<int> tmpTechIndexes = company_->info_->techIndexs_;
    for (auto additionTech : additionTable)
    {
        tmpTechIndexes.emplace_back(additionTech);
    }
    std::sort(tmpTechIndexes.begin(), tmpTechIndexes.end());

    auto get_table = [company_ = this->company_](std::vector<TechTable> &tables, int i, Semaphore &sem)
    {
        sem.wait();
        tables[i] = TechTable(company_, i);
        sem.notify();
    };
    tables_.resize(company_->info_->allTech_.size());
    std::vector<std::thread> threads;
    Semaphore sem(static_cast<int>(tmpTechIndexes.size()));
    for (auto i : tmpTechIndexes)
    {
        if (company_->info_->companyThreadNum_ * tmpTechIndexes.size() < std::thread::hardware_concurrency())
        {
            threads.emplace_back(std::thread(get_table, std::ref(tables_), i, std::ref(sem)));
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        else
        {
            tables_[i] = TechTable(company_, i);
        }
    }
    for (auto &t : threads)
    {
        t.join();
    }

    int tableDates = tables_[company_->info_->techIndexs_[0]].days_;
    for (auto &table : tables_)
    {
        if (table.company_ != nullptr && table.days_ != tableDates)
        {
            std::cout << "table days are different" << std::endl;
            std::exit(1);
        }
    }

    if (tables_[company_->info_->techIndex_].company_ == nullptr)
    {
        tables_[company_->info_->techIndex_].date_ = tables_[company_->info_->techIndexs_.front()].date_;
        tables_[company_->info_->techIndex_].price_ = tables_[company_->info_->techIndexs_.front()].price_;
    }

    tablesPtr_ = &tables_;
}

void Train::print_date_train_file(std::string &trainData, const std::string &startDate, const std::string &endDate)
{
    std::string title = company_->info_->techType_ + "_";
    title += company_->companyName_ + "_";
    title += company_->info_->algoType_ + "_";
    title += remove_zeros_at_end(company_->info_->delta_) + "_";
    title += startDate + "_";
    title += endDate + ".csv";
    std::ofstream out(title);
    out << trainData;
    out.close();
}

void Train::train_a_company()
{
    std::vector<std::thread> windowThreads;
    for (const auto &windowName : company_->info_->slidingWindows_)
    {
        TrainWindow window(*company_, windowName);
        if (window.interval_[0] >= 0)
        {
            windowThreads.emplace_back(std::thread(&Train::train_a_window, this, window));
        }
        else
        {
            std::cout << window.windowName_ << " train window is too old, skip this window" << std::endl;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    for (auto &t : windowThreads)
    {
        t.join();
    }
}

void Train::train_a_window(TrainWindow window)
{
    sem_.wait();
    std::cout << window.windowName_ << std::endl;
    std::string outputPath = [&]()
    {
        std::string dir;
        if (company_->info_->testDeltaLoop_)
        {
            dir = window.windowName_ + "_" + std::to_string(company_->info_->delta_) + "/";
        }
        else
        {
            dir = company_->paths_.trainFilePaths_[company_->info_->techIndex_] + window.windowName_ + "/";
        }
        fs::create_directories(dir);
        return dir;
    }();
    if (company_->info_->mixedTech_ && !(company_->info_->mixType_ == 2))
    {
        train_mixed(outputPath, window, company_->paths_.trainFilePaths_);
    }
    else
    {
        train_normal(outputPath, window);
    }
    sem_.notify();
}

void Train::train_mixed(std::string &outputPath, TrainWindow &window, std::vector<std::string> &trainFilePaths)
{
    TrainMixed trainMixed(company_, tablesPtr_, trainFilePaths, outputPath, &window);
    switch (company_->info_->mixType_)
    {
        case 0:
        case 3:
        {
            std::cout << "copying " << window.windowName_ << " train files" << std::endl;
            for (const auto &from : trainMixed.mixedTechChooseTrainFile_.goodTrainFiles_)
            {
                fs::copy(from, outputPath, fs::copy_options::overwrite_existing);
            }
            break;
        }
        case 1:
        {
            auto intervalIter = window.interval_.begin();
            for (auto &bestP : trainMixed.eachIntervalBestP)
            {
                output_train_file(intervalIter, outputPath, bestP.trainOrTestData_);
                intervalIter += 2;
            }
            break;
        }
        default:
            break;
    }
}

void Train::train_normal(std::string &outputPath, TrainWindow &window)
{
    window.print_train();
    std::srand(343);
    for (auto intervalIter = window.interval_.begin(); intervalIter != window.interval_.end(); intervalIter += 2)
    {
        TrainAPeriod trainAPeriod(*company_, *tablesPtr_, *intervalIter, *(intervalIter + 1), window.windowName_);
        std::cout << company_->companyName_ << "_" << window.windowName_ << "_";
        std::cout << (*tablesPtr_)[company_->info_->techIndex_].date_[*intervalIter] << "~"
                  << (*tablesPtr_)[company_->info_->techIndex_].date_[*(intervalIter + 1)] << "_";
        std::cout << trainAPeriod.globalP_[0].RoR_ << "%" << std::endl;
        output_train_file(intervalIter, outputPath, trainAPeriod.trainData_);
    }
}

void Train::output_train_file(std::vector<int>::iterator &intervalIter, std::string &ouputPath,
                              std::string &trainData)
{
    std::ofstream out(ouputPath +
                      get_date((*tablesPtr_)[company_->info_->techIndex_].date_, *intervalIter, *(intervalIter + 1)) +
                      ".csv");
    out << trainData;
    out.close();
}

TrainLoop::TrainLoop(CompanyInfo &company)
    : company_(company),
      tables_({TechTable(&company, company.info_->techIndex_)}),
      sem_(company.info_->companyThreadNum_)
{
    std::vector<std::thread> loopThread;
    company_.paths_.trainFilePaths_[company_.info_->techIndex_].clear();
    for (int loop = 0; loop < company_.info_->testDeltaLoop_; loop++)
    {
        loopThread.emplace_back(std::thread([&]() { Train(company_, tables_, sem_); }));
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        company_.info_->delta_ -= company_.info_->testDeltaGap_;
    }
    for (auto &t : loopThread)
    {
        t.join();
    }
}
