#ifndef TECH_MIX_RUNNER_TEST_H
#define TECH_MIX_RUNNER_TEST_H

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "data/company.h"
#include "data/sliding_window.h"
#include "runner/train.h"
#include "strategy/indicators.h"
#include "strategy/particle.h"

class Test : public Train
{
protected:
    class Path
    {
    public:
        std::string trainFilePaths_;
        std::string testFileOutputPath_;
    };

    Path paths_;
    Particle p_;
    std::string algoOrTrad_;

    void set_particle();
    void set_train_test_file_path();
    void test_a_window(TrainWindow &window);
    void check_exception(std::vector<std::filesystem::path> &eachTrainFilePath, TestWindow &window);
    void set_strategies(std::vector<std::vector<std::string>> &thisTrainFile);

public:
    Test(CompanyInfo *company, std::string algoOrTrad, std::vector<int> additionTable = {});
    explicit Test(CompanyInfo *company);
};

class BH
{
public:
    double BHRoR = 0.0;
    BH(CompanyInfo &company, const std::string &startDate, const std::string &endDate);
};

class Tradition : public Train
{
private:
    std::vector<Particle> particles_;
    std::vector<std::vector<int>> traditionStrategy_;
    int traditionStrategyNum_ = -1;
    std::ofstream out_;

    std::vector<std::vector<std::vector<int>>> allTraditionStrategy_{MA::traditionStrategy_, MA::traditionStrategy_,
                                                                    MA::traditionStrategy_, RSI::traditionStrategy_};

    void create_particles();
    void set_tradition_strategy();
    void train_a_tradition_window(TrainWindow &window);

public:
    explicit Tradition(CompanyInfo *company);
};

class HoldFile : public Test
{
private:
    std::string trainOrTest_;
    bool isTrain_ = false;
    bool isTradition_ = false;
    std::string targetWindowPaths_;
    std::string holdFileOuputPath_;

    std::string holdData_;
    std::string *holdDataPtr_ = nullptr;

    std::ofstream out_;

public:
    void cal_hold(std::vector<std::filesystem::path> &filePaths, std::vector<std::vector<std::string>> &thisTargetFile,
                  TrainWindow &window);
    void set_paths_create_Folder();

    HoldFile(CompanyInfo *company, std::string trainOrTest, const std::string &algoOrTrad);
};

#endif // TECH_MIX_RUNNER_TEST_H
