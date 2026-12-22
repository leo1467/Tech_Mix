#include "data/tech_table.h"

#include <cstdlib>
#include <fstream>
#include <iostream>

#include "utils/functions.h"

namespace fs = std::filesystem;

TechTable::TechTable(CompanyInfo *company, int techIndex, bool checkStartRow)
    : company_(company),
      techIndex_(techIndex),
      techType_(company->info_->allTech_[techIndex]),
      days_(company->totalDays_ - company->tableStartRow_),
      checkStartRow_(checkStartRow)
{
    if (!company_->info_->mixedTech_)
    {
        fs::create_directories(company_->paths_.techOuputPaths_[techIndex_]);
    }
    auto [techFilePath, techFilePathSize] = get_file_path_and_check();
    if (!checkStartRow)
    {
        create_techTable(techFilePath, techFilePathSize);
    }
}

std::tuple<std::vector<fs::path>, int> TechTable::get_file_path_and_check()
{
    std::vector<fs::path> techFilePath = get_path(company_->paths_.techOuputPaths_[techIndex_]);
    int techFilePathSize = static_cast<int>(techFilePath.size());
    while (techFilePathSize == 0)
    {
        std::cout << "no " << techType_ << " tech file" << std::endl;
        ask_generate_tech_file();
        techFilePath = get_path(company_->paths_.techOuputPaths_[techIndex_]);
        techFilePathSize = static_cast<int>(techFilePath.size());
    }
    if (std::vector<std::vector<std::string>> lastTechFile = read_data(techFilePath.back());
        static_cast<int>(lastTechFile.size()) - days_ < 0)
    {
        company_->tableStartRow_ = find_index_of_string_in_vec(company_->date_, lastTechFile[0][0]) + 5;
        days_ = company_->totalDays_ - company_->tableStartRow_;
    }
    return std::tuple{techFilePath, techFilePathSize};
}

void TechTable::ask_generate_tech_file()
{
    std::cout << "generate new tech file now?\n1.y\n2.n" << std::endl;
    char choose = '\0';
    std::cin >> choose;
    switch (choose)
    {
        case 'y':
        {
            company_->output_tech_file(techIndex_);
            break;
        }
        case 'n':
        {
            std::cout << "exit program" << std::endl;
            std::exit(1);
        }
        default:
        {
            std::cout << "wrong choise" << std::endl;
        }
    }
}

void TechTable::create_techTable(std::vector<fs::path> &techFilePath, int techFilePathSize)
{
    date_.resize(days_);
    price_.resize(days_);
    for (int i = company_->tableStartRow_, j = 0; i < company_->totalDays_; i++, j++)
    {
        date_[j] = company_->date_[i];
        price_[j] = company_->price_[i];
    }
    techTable_.resize(days_);
    for (int i = 0; i < days_; i++)
    {
        techTable_[i].resize(257);
    }
    read_techFile(techFilePath, techFilePathSize);
    std::cout << std::endl;
}

void TechTable::read_techFile(std::vector<fs::path> &techFilePath, int techFilePathSize)
{
    std::cout << "reading " << techType_ << " files";
    for (int i = 0; i < techFilePathSize; i++)
    {
        if (i % 16 == 0)
        {
            std::cout << ".";
        }
        std::vector<std::vector<std::string>> techFile = read_data(techFilePath[i]);
        int techFileSize = static_cast<int>(techFile.size());
        if (i == 0 && techFile.back()[0] != date_.back())
        {
            std::cout << "last date of price file and " << techType_
                      << " techFile are different, need to generate new techFile" << std::endl;
            ask_generate_tech_file();
            i--;
            continue;
        }
        for (int j = 0, k = techFileSize - days_; k < techFileSize; j++, k++)
        {
            techTable_[j][i + 1] = std::stod(techFile[k][1]);
        }
    }
}

void TechTable::output_techTable()
{
    std::ofstream out;
    out.open(company_->companyName_ + "_" + company_->info_->techType_ + "_table.csv");
    out << techType_ << ",";
    for (int i = 1; i < 257; i++)
    {
        out << i << ",";
    }
    out << std::endl;
    for (int i = 0; i < days_; i++)
    {
        out << date_[i] << ",";
        for (int j = 1; j < 257; j++)
        {
            out << set_precision(techTable_[i][j]) << ",";
        }
        out << std::endl;
    }
    out.close();
}
