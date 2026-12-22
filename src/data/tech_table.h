#ifndef TECH_MIX_DATA_TECH_TABLE_H
#define TECH_MIX_DATA_TECH_TABLE_H

#include <filesystem>
#include <string>
#include <tuple>
#include <vector>

#include "data/company.h"

class TechTable
{
public:
    CompanyInfo *company_ = nullptr;
    int techIndex_ = 0;
    std::string techType_;
    int days_ = 0;
    std::vector<std::string> date_;
    std::vector<double> price_;
    std::vector<std::vector<double>> techTable_;

    bool checkStartRow_ = false;

    std::tuple<std::vector<std::filesystem::path>, int> get_file_path_and_check();
    void create_techTable(std::vector<std::filesystem::path> &techFilePath, int techFilePathSize);
    void ask_generate_tech_file();
    void read_techFile(std::vector<std::filesystem::path> &techFilePath, int techFilePathSize);
    void output_techTable();

    TechTable(CompanyInfo *company, int techIndex, bool checkStartRow = false);
    TechTable() = default;
};

#endif // TECH_MIX_DATA_TECH_TABLE_H
