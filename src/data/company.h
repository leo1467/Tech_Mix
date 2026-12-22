#ifndef TECH_MIX_DATA_COMPANY_H
#define TECH_MIX_DATA_COMPANY_H

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "config/info.h"

class CompanyInfo
{
public:
    class Path
    {
    public:
        std::vector<std::string> techOuputPaths_;
        std::vector<std::string> resultOutputPaths_;
        std::vector<std::string> companyRootPaths_;

        std::vector<std::string> trainFilePaths_;
        std::vector<std::string> testFilePaths_;

        std::vector<std::string> trainTraditionFilePaths_;
        std::vector<std::string> testTraditionFilePaths_;

        std::vector<std::string> trainHoldFilePaths_;
        std::vector<std::string> testHoldFilePaths_;

        std::vector<std::string> trainTraditionHoldFilePaths_;
        std::vector<std::string> testTraditionHoldFilePaths_;

        std::vector<std::string> trainBestHold_;
        std::vector<std::string> testBestHold_;

        std::vector<std::string> trainTraditionBestHold_;
        std::vector<std::string> testTraditionBestHold_;
    };

    Info *info_ = nullptr;
    std::string companyName_;
    Path paths_;

    int totalDays_ = 0;
    std::vector<std::string> date_;
    std::vector<double> price_;
    int testStartRow_ = -1;
    int testEndRow_ = -1;
    int testDays_ = 0;
    double oneYearDays_ = 0.0;
    std::vector<std::vector<double>> techTable_;
    int tableStartRow_ = -1;

    using calTech = std::vector<void (CompanyInfo::*)(std::vector<double> &)>;
    calTech cal_tech_{&CompanyInfo::cal_SMA, &CompanyInfo::cal_WMA, &CompanyInfo::cal_EMA, &CompanyInfo::cal_RSI};

    void set_paths(Path &paths);
    void store_date_price(const std::filesystem::path &priceFilePath);
    void create_folder(Path &paths);
    void find_table_start_row();
    void store_tech_to_vector(int techIndex);
    void cal_SMA(std::vector<double> &tmp);
    void cal_WMA(std::vector<double> &tmp);
    void cal_EMA(std::vector<double> &tmp);
    void cal_RSI(std::vector<double> &tmp);
    void output_tech_file(int techIndex);
    void set_techFile_title(std::ofstream &out, int techPerid, int techIndex);

    CompanyInfo(const std::filesystem::path &pricePath, Info &info);
};

#endif // TECH_MIX_DATA_COMPANY_H
