#ifndef TECH_MIX_RUNNER_TRAIN_H
#define TECH_MIX_RUNNER_TRAIN_H

#include <filesystem>
#include <string>
#include <vector>

#include "data/company.h"
#include "data/sliding_window.h"
#include "data/tech_table.h"
#include "strategy/particle.h"
#include "strategy/strategy.h"
#include "utils/semaphore.h"

class MixedTechChooseTrainFile
{
private:
    CompanyInfo *company_ = nullptr;
    TrainWindow *window_ = nullptr;

public:
    std::vector<std::filesystem::path> goodTrainFiles_;
    std::vector<std::vector<Strategy>> mixedStrategies_;

    void find_good_train_file(std::vector<std::vector<std::filesystem::path>> &diffTechTrainFilePath,
                              std::vector<std::vector<std::vector<std::string>>> &aPeriodTrainFiles, int colIndex);
    void find_mixed_startegies(std::vector<std::vector<std::vector<std::string>>> &aPeriodTrainFiles);

    MixedTechChooseTrainFile(CompanyInfo *company, TrainWindow *window, std::vector<std::string> &techTrainFilePath);
};

class TrainMixed
{
private:
    CompanyInfo *company_ = nullptr;
    std::vector<TechTable> *tablesPtr_ = nullptr;
    std::vector<std::string> trainFilePath_;
    std::string outputPath_;
    TrainWindow *window_ = nullptr;

    void train_mixed_strategies(MixedTechChooseTrainFile &mixedTechChooseTrainFile);

public:
    MixedTechChooseTrainFile mixedTechChooseTrainFile_;
    std::vector<Particle> eachIntervalBestP;

    TrainMixed(CompanyInfo *company, std::vector<TechTable> *tablesPtr, std::vector<std::string> trainFilePath,
               std::string outputPath, TrainWindow *window);
};

class Train
{
protected:
    CompanyInfo *company_ = nullptr;
    std::vector<TechTable> tables_;
    std::vector<TechTable> *tablesPtr_ = nullptr;

    Semaphore sem_;

    void set_tables(std::vector<int> additionTable = {});
    void print_date_train_file(std::string &trainFileData, const std::string &startDate, const std::string &endDate);
    void train_a_company();
    void train_a_window(TrainWindow window);
    void train_mixed(std::string &outputPath, TrainWindow &window, std::vector<std::string> &trainFilePaths);
    void train_normal(std::string &outputPath, TrainWindow &window);
    void output_train_file(std::vector<int>::iterator &intervalIter, std::string &ouputPath, std::string &trainData);

public:
    explicit Train(CompanyInfo *company);
    Train(CompanyInfo company, std::vector<TechTable> &tables, Semaphore &sem);
    Train(CompanyInfo &company, const std::string &startDate, const std::string &endDate);
    explicit Train(CompanyInfo &company);
};

class TrainLoop
{
private:
    CompanyInfo &company_;
    std::vector<TechTable> tables_;
    Semaphore sem_;

public:
    explicit TrainLoop(CompanyInfo &company);
};

#endif // TECH_MIX_RUNNER_TRAIN_H
