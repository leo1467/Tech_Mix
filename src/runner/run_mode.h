#ifndef TECH_MIX_RUNNER_RUN_MODE_H
#define TECH_MIX_RUNNER_RUN_MODE_H

#include <filesystem>
#include <vector>

#include "config/info.h"
#include "data/company.h"
#include "utils/semaphore.h"

class RunMode
{
private:
    Info &info_;
    std::vector<std::filesystem::path> &companyPricePaths_;

    Semaphore sem_;

    void run_mode(CompanyInfo &company);

public:
    RunMode(Info &info, std::vector<std::filesystem::path> &companyPricePaths);
};

#endif // TECH_MIX_RUNNER_RUN_MODE_H
