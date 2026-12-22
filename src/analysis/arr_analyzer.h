#ifndef TECH_MIX_ANALYSIS_ARR_ANALYZER_H
#define TECH_MIX_ANALYSIS_ARR_ANALYZER_H

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "config/info.h"
#include "data/company.h"
#include "data/sliding_window.h"
#include "strategy/indicators.h"

class CalARR
{
public:
    class WindowARR
    {
    public:
        std::string windowName_;
        double algoARR_ = 0.0;
        double traditionARR_ = 0.0;
        double BHARR_ = 0.0;
        int rank_ = 0;
    };

    class CompanyWindowARRContainer
    {
    public:
        std::string companyName_;
        std::vector<WindowARR> windowsARR_;
    };

    class Rank
    {
    public:
        std::string companyName_;
        std::vector<int> algoWindowRank_;
        std::vector<int> traditionWindowRank_;
    };

    class CompanyAllRoRData
    {
    public:
        std::string algoRoRoutData_;
        std::string traditionRoRoutData_;
    };

    class CalOneCompanyARR
    {
    public:
        CompanyInfo &company_;
        std::vector<CompanyWindowARRContainer> &allCompanyWindowsARR_;
        std::vector<Rank> &allCompanyWindowRank_;
        CompanyWindowARRContainer thisCompanyWindowARR_;
        CompanyAllRoRData allRoRData_;
        WindowARR tmpWinodwARR_;

        std::vector<std::size_t> eachVariableNum_{MA::eachVariableBitsNum_.size(), MA::eachVariableBitsNum_.size(),
                                                  MA::eachVariableBitsNum_.size(), RSI::eachVariableBitsNum_.size()};

        int trainOrTestIndex_ = 0;
        std::vector<std::string> trainOrTestPaths_;

        void set_filePath();
        void cal_windows_ARR(TrainWindow &window);
        double cal_one_ARR(std::string &RoRoutData, TrainWindow &window, std::string &stratgyFilePath, bool tradition);
        std::string compute_and_record_window_RoR(std::vector<std::filesystem::path> &strategyPaths,
                                                  const std::vector<std::filesystem::path>::iterator &filePathIter,
                                                  double &totalRoR, bool tradition,
                                                  std::vector<int>::iterator &intervalIter);
        WindowARR cal_BH_ARR();
        void rank_algo_and_tradition_window(std::vector<WindowARR> &windowsARR);
        void sort_by_tradition_ARR(std::vector<WindowARR> &windowsARR);
        void rank_window(std::vector<WindowARR> &windowsARR);
        void sort_by_window_name(std::vector<WindowARR> &windowsARR);
        void sort_by_algo_ARR(std::vector<WindowARR> &windowsARR);

        CalOneCompanyARR(CompanyInfo &company, std::vector<CompanyWindowARRContainer> &allCompanyWindowsARR,
                         std::vector<Rank> &allCompanyWindowRank, int trainOrTestIndex);
    };

    Info info_;
    std::vector<std::filesystem::path> &companyPricePaths_;
    std::vector<Rank> allCompanyWindowRank_;
    std::vector<CompanyWindowARRContainer> allCompanyWindowsARR_;

    int trainOrTestIndex_ = 0;
    std::vector<std::string> trainOrTestVec_ = {"train", "test"};
    std::string trainOrTest_;

    void output_all_ARR();
    void output_ARR(std::ofstream &ARRout);
    void output_all_window_rank(int rankType);
    std::vector<std::string> remove_A2A_and_sort();

    CalARR(std::vector<std::filesystem::path> &companyPricePaths, std::string trainOrTest, Info &info);
};

class MergeARRFile
{
public:
    Info *info_ = nullptr;
    explicit MergeARRFile(Info *info);
};

class SortARRFileBy
{
public:
    using equalIterType = std::vector<std::vector<std::vector<std::string>>::iterator>;
    Info *info_ = nullptr;
    std::string sortBy_;
    int colToSort_ = 0;

    equalIterType findEqualSign(std::vector<std::vector<std::string>> &inputFile);
    void sortByName(std::vector<std::vector<std::string>> &inputFile, equalIterType &equalSignIter);
    void sortByARR(std::vector<std::vector<std::string>> &inputFile, equalIterType &equalSignIter);

    SortARRFileBy(Info *info, std::string inpuFileName, int colToSort);
    SortARRFileBy(std::vector<std::vector<std::string>> &inputFile, int colToSort);
};

class FindBestHold
{
public:
    Info *info_ = nullptr;
    std::string trainOrTest_;
    std::string algoOrTrad_;
    std::string techUse_;

    void start_copy(const std::string &companyRootPath, const std::string &fromFolder, const std::string &toFolder,
                    const std::string &trainOrTest, const std::string &company, const std::string &window);
    void copyBestHold(std::vector<std::vector<std::string>> &companyBestPeriod);
    std::vector<std::vector<std::string>> findBestWindow(std::vector<std::vector<std::string>> &ARRFile);

    FindBestHold(Info *info, std::string ARRFileName, std::string algoOrTrad);
};

class ResetFile
{
public:
    CompanyInfo *company_ = nullptr;
    std::string nowPath;
    int variNum_ = 0;
    std::string tech_;
    std::ofstream out_;
    inline static bool ifAsked_ = false;

    int reset_file(const std::filesystem::path &fileName);

    explicit ResetFile(CompanyInfo *company);
};

#endif // TECH_MIX_ANALYSIS_ARR_ANALYZER_H
