#include "runner/run_mode.h"

#include <chrono>
#include <iostream>
#include <thread>

#include "runner/test.h"
#include "runner/train.h"

RunMode::RunMode(Info &info, std::vector<std::filesystem::path> &companyPricePaths)
    : info_(info), companyPricePaths_(companyPricePaths), sem_(info.companyThreadNum_)
{
    std::vector<std::thread> companyThread;
    std::vector<CompanyInfo> companiesInfo;
    companiesInfo.reserve(companyPricePaths.size());
    for (const auto &companyPricePath : companyPricePaths)
    {
        companiesInfo.emplace_back(CompanyInfo(companyPricePath, info_));
    }
    for (auto &company : companiesInfo)
    {
        companyThread.emplace_back(std::thread(&RunMode::run_mode, this, std::ref(company)));
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    for (auto &t : companyThread)
    {
        t.join();
    }
}

void RunMode::run_mode(CompanyInfo &company)
{
    sem_.wait();
    std::cout << company.companyName_;
    switch (company.info_->mode_)
    {
        case 0:
        {
            std::cout << " train" << std::endl;
            Train train(company);
            break;
        }
        case 1:
        {
            std::cout << " test" << std::endl;
            Test test(&company, "algo");
            break;
        }
        case 2:
        {
            std::cout << " train tradition" << std::endl;
            Tradition trainTradition(&company);
            break;
        }
        case 3:
        {
            std::cout << " test tradition" << std::endl;
            Test testTradition(&company, "tradition");
            break;
        }
        case 4:
            break;
        case 10:
        {
            std::cout << " mode 10" << std::endl;
            company.output_tech_file(company.info_->techIndex_);
            break;
        }
    }
    sem_.notify();
}
