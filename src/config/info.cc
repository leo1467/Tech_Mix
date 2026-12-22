#include "config/info.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>

#include "config/ini_parser.h"
#include "utils/functions.h"

namespace fs = std::filesystem;

Info::Info()
{
    finalize(true);
}

Info::Info(bool autoFinalize)
{
    if (autoFinalize)
    {
        finalize(true);
    }
}

void Info::finalize(bool setupFolders)
{
    set_techIndex_and_techType();
    slidingWindows_ = set_certain_range_of_vec(setWindow_, slidingWindows_);
    windowNumber_ = static_cast<int>(slidingWindows_.size());
    slidingWindowToEx();
    if (setupFolders)
    {
        set_folder();
    }
}

bool Info::load_from_ini(const fs::path &iniPath)
{
    IniConfig ini;
    if (!ini.load(iniPath))
    {
        return false;
    }

    if (auto v = ini.get_string("TARGET", "targetCompany"))
        setCompany_ = *v;
    if (auto v = ini.get_string("TARGET", "targetWindow"))
        setWindow_ = *v;

    const std::string techSec = ini.has_section("TECHNICAL") ? "TECHNICAL" : "TECNICAL";
    auto firstTech = ini.get_string(techSec, "firstTech");
    auto secTech = ini.get_string(techSec, "secTech");
    if (firstTech)
    {
        std::vector<int> newTechs;
        newTechs.push_back(find_index_of_string_in_vec(allTech_, *firstTech));
        if (secTech)
        {
            newTechs.push_back(find_index_of_string_in_vec(allTech_, *secTech));
        }
        techIndexs_ = newTechs;
    }
    if (auto v = ini.get_int(techSec, "mixType"))
        mixType_ = *v;

    if (auto v = ini.get_string("ALGORITHM", "algoUse"))
        algoIndex_ = find_index_of_string_in_vec(allAlgo_, *v);
    if (auto v = ini.get_double("ALGORITHM", "delta"))
        delta_ = *v;
    if (auto v = ini.get_int("ALGORITHM", "expNum"))
        expNum_ = *v;
    if (auto v = ini.get_int("ALGORITHM", "genNum"))
        genNum_ = *v;
    if (auto v = ini.get_int("ALGORITHM", "pNum"))
        particleNum_ = *v;
    if (auto v = ini.get_double("ALGORITHM", "multiplyUp"))
        multiplyUp_ = *v;
    if (auto v = ini.get_double("ALGORITHM", "multiplyDown"))
        multiplyDown_ = *v;
    else if (auto v = ini.get_double("ALGORITHM", "mutiplyDown"))
        multiplyDown_ = *v;
    if (auto v = ini.get_int("ALGORITHM", "compareMode"))
        compareMode_ = *v;

    if (auto v = ini.get_double("FUND", "initFund"))
        iniFundLV_ = *v;

    if (auto v = ini.get_int("SYSTEM", "mode"))
        mode_ = *v;
    if (auto v = ini.get_int("SYSTEM", "companyThreads"))
        companyThreadNum_ = *v;
    if (auto v = ini.get_int("SYSTEM", "windowThreads"))
        windowThreadNum_ = *v;
    if (auto v = ini.get_bool("SYSTEM", "debug"))
        debug_ = *v;

    if (auto v = ini.get_int("TESTDELTA", "testLoop"))
        testDeltaLoop_ = *v;
    if (auto v = ini.get_double("TESTDELTA", "testGap"))
        testDeltaGap_ = *v;

    if (auto v = ini.get_string("TIME", "testStartTime"))
        testStartYear_ = v->substr(0, 7);
    if (auto v = ini.get_string("TIME", "testEndTime"))
        testEndYear_ = v->substr(0, 7);

    return true;
}

void Info::set_techIndex_and_techType()
{
    techType_.clear();
    if (techIndexs_.size() == 1)
    {
        mixedTech_ = false;
    }
    else
    {
        techIndex_ = static_cast<int>(allTech_.size());
        mixedTech_ = true;
    }
    mixedTechNum_ = static_cast<int>(techIndexs_.size());

    if (!(mixedTech_ && mixType_ == 2))
    {
        std::sort(techIndexs_.begin(), techIndexs_.end());
    }

    for (auto &techIndex : techIndexs_)
    {
        techType_ += allTech_[techIndex] + "_";
    }
    techType_.pop_back();

    if (techIndexs_.size() > 1 && mixType_ > 0)
    {
        techType_ += "_" + std::to_string(mixType_);
    }

    algoType_ = allAlgo_[algoIndex_];
    testLength_ = std::stod(testEndYear_) - std::stod(testStartYear_);

    if (techIndexs_.size() == 1)
    {
        techIndex_ = techIndexs_[0];
    }
    else
    {
        techIndex_ = static_cast<int>(allTech_.size());
        if (techType_ == "SMA_RSI_2")
        {
            techType_ = "HI-SR";
        }
        else if (techType_ == "RSI_SMA_2")
        {
            techType_ = "HI-RS";
        }
        else if (techType_ == "SMA_RSI_3")
        {
            techType_ = "HI-all";
        }
        allTech_.emplace_back(techType_);
        if (mixType_ == 3)
        {
            for (int i = 0; i < 2; i++)
            {
                std::string mixeType2 = allTech_[techIndexs_[0]] + "_" + allTech_[techIndexs_[1]] + "_2";
                if (mixeType2 == "SMA_RSI_2")
                {
                    mixeType2 = "HI-SR";
                }
                else if (mixeType2 == "RSI_SMA_2")
                {
                    mixeType2 = "HI-RS";
                }
                allTech_.emplace_back(mixeType2);
                std::reverse(techIndexs_.begin(), techIndexs_.end());
            }
        }
    }
}

void Info::slidingWindowToEx()
{
    std::map<char, int> componentLength{{'Y', 12}, {'H', 6}, {'Q', 3}, {'M', 1}};
    std::tuple<std::string, char, int, int> tmp;
    std::vector<int> trainTest;
    char delimiter = '\0';
    std::string slidingWindowEx;
    for (const auto &windowName : slidingWindows_)
    {
        if (std::isalpha(static_cast<unsigned char>(windowName.front())) && windowName != "A2A")
        {
            std::vector<std::string> trainTestPair = cut_string(windowName, '2');
            if (trainTestPair.size() == 2)
            {
                std::for_each(trainTestPair.begin(), trainTestPair.end(), [&](const std::string &windowComp)
                {
                    int totalComponentLength = 0;
                    std::for_each(windowComp.begin(), windowComp.end(), [&](char component)
                    {
                        totalComponentLength += componentLength.at(component);
                    });
                    trainTest.emplace_back(totalComponentLength);
                    slidingWindowEx += std::to_string(totalComponentLength) + "M";
                });
                slidingWindowEx.pop_back();
                tmp = {slidingWindowEx, 'M', trainTest[0], trainTest[1]};
            }
            else if (trainTestPair.size() == 1)
            {
                slidingWindowEx += std::to_string(componentLength.at(trainTestPair[0][0])) + "M";
                tmp = {slidingWindowEx, 'S', componentLength.at(trainTestPair[0][0]),
                       componentLength.at(trainTestPair[0][0])};
            }
        }
        else
        {
            trainTest = find_train_and_test_len(windowName, delimiter);
            tmp = {windowName, delimiter, trainTest[0], trainTest[1]};
        }
        slidingWindowPairs_.insert({windowName, tmp});
        trainTest.clear();
        slidingWindowEx.clear();
    }
}

void Info::set_folder()
{
    priceFolder_ = fs::current_path().string() + "/" + priceFolder_;
    expFolder_ = fs::current_path().parent_path().string() + "/" + expFolder_;
    techFolder_ = fs::current_path().string() + "/" + techFolder_;
    fs::create_directories(expFolder_);
    fs::current_path(expFolder_);
    rootFolder_ = rootFolder_ + testStartYear_ + "_" + testEndYear_ + "/";
}
