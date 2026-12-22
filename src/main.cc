// https://github.com/leo1467/Tech_Mix
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "analysis/arr_analyzer.h"
#include "config/info.h"
#include "runner/run_mode.h"
#include "utils/functions.h"

namespace fs = std::filesystem;

namespace
{

std::vector<fs::path> set_company_price_paths(const Info &info)
{
    std::vector<fs::path> companiesPricePath = get_path(info.priceFolder_);
    if (info.setCompany_ != "all")
    {
        auto find_Index = [&](const std::string &target)
        {
            return std::distance(companiesPricePath.begin(),
                                 std::find_if(companiesPricePath.begin(), companiesPricePath.end(),
                                              [&](const fs::path &pricePath) { return pricePath.stem() == target; }));
        };
        if (info.setCompany_.find(',') != std::string::npos)
        {
            std::vector<std::string> setCompany = cut_string(info.setCompany_, ',');
            std::vector<fs::path> tmp;
            for (const auto &companyName : setCompany)
            {
                tmp.emplace_back(companiesPricePath[find_Index(companyName)]);
            }
            companiesPricePath = tmp;
        }
        else
        {
            std::vector<std::string> setCompany = cut_string(info.setCompany_);
            std::size_t startIndex = find_Index(setCompany.front());
            std::size_t endIndex = find_Index(setCompany.back()) + 1;
            companiesPricePath = std::vector<fs::path>(companiesPricePath.begin() + startIndex,
                                                       companiesPricePath.begin() + endIndex);
        }
    }
    return companiesPricePath;
}

void print_usage(const char *progName)
{
    std::cout << "Usage: " << progName << " [options]\n"
              << "Options:\n"
              << "  --config <path>           Load configuration from INI file\n"
              << "  --mode <int>              Execution mode (0:train, 1:test, 2:trad_train, 3:trad_test, 10:tech_gen, 11:ARR)\n"
              << "  --company <str>           Target companies (e.g. all, AAPL, AAPL,V, \"AAPL to JPM\")\n"
              << "  --window <str>            Target sliding windows (e.g. all, 1W1, \"Y2Y to M2M\")\n"
              << "  --tech <idx[,idx]>        Technical indicator indices (0:SMA, 1:WMA, 2:EMA, 3:RSI)\n"
              << "  --mix-type <int>          Mix type (0, 1, 2, 3)\n"
              << "  --algo <int>              Algorithm index (0:QTS, 1:GQTS, 2:GNQTS, 3:KNQTS)\n"
              << "  --exp <int>               Number of experiments\n"
              << "  --gen <int>               Number of generations\n"
              << "  --particles <int>         Number of particles\n"
              << "  --delta <double>          Rotation angle delta\n"
              << "  --company-threads <int>   Company thread count\n"
              << "  --window-threads <int>    Window thread count\n"
              << "  --start <YYYY-MM>         Test start year-month\n"
              << "  --end <YYYY-MM>           Test end year-month\n"
              << "  -y, --yes                 Skip interactive confirmation in train mode\n"
              << "  -h, --help                Show this help message\n";
}

} // namespace

int main(int argc, const char *argv[])
{
    auto begin = std::chrono::steady_clock::now();

    Info _info(false);
    bool skipPrompt = false;

    for (int i = 1; i < argc; i++)
    {
        std::string arg = argv[i];
        auto next_val = [&](const std::string &flag) -> std::string
        {
            if (i + 1 >= argc)
            {
                std::cerr << "Missing value for " << flag << std::endl;
                std::exit(1);
            }
            return argv[++i];
        };

        if (arg == "-h" || arg == "--help")
        {
            print_usage(argv[0]);
            return 0;
        }
        else if (arg == "-y" || arg == "--yes")
        {
            skipPrompt = true;
        }
        else if (arg == "--config")
        {
            std::string path = next_val(arg);
            if (!_info.load_from_ini(path))
            {
                std::cerr << "Failed to load INI config: " << path << std::endl;
                return 1;
            }
        }
        else if (arg == "--mode")
        {
            _info.mode_ = std::stoi(next_val(arg));
        }
        else if (arg == "--company")
        {
            _info.setCompany_ = next_val(arg);
        }
        else if (arg == "--window")
        {
            _info.setWindow_ = next_val(arg);
        }
        else if (arg == "--tech")
        {
            std::vector<std::string> parts = cut_string(next_val(arg), ',');
            _info.techIndexs_ = change_vec_string_to_int(parts);
        }
        else if (arg == "--mix-type")
        {
            _info.mixType_ = std::stoi(next_val(arg));
        }
        else if (arg == "--algo")
        {
            _info.algoIndex_ = std::stoi(next_val(arg));
        }
        else if (arg == "--exp")
        {
            _info.expNum_ = std::stoi(next_val(arg));
        }
        else if (arg == "--gen")
        {
            _info.genNum_ = std::stoi(next_val(arg));
        }
        else if (arg == "--particles")
        {
            _info.particleNum_ = std::stoi(next_val(arg));
        }
        else if (arg == "--delta")
        {
            _info.delta_ = std::stod(next_val(arg));
        }
        else if (arg == "--company-threads")
        {
            _info.companyThreadNum_ = std::stoi(next_val(arg));
        }
        else if (arg == "--window-threads")
        {
            _info.windowThreadNum_ = std::stoi(next_val(arg));
        }
        else if (arg == "--start")
        {
            _info.testStartYear_ = next_val(arg);
        }
        else if (arg == "--end")
        {
            _info.testEndYear_ = next_val(arg);
        }
        else
        {
            std::cerr << "Unknown option: " << arg << std::endl;
            print_usage(argv[0]);
            return 1;
        }
    }

    _info.finalize(true);

    std::vector<fs::path> companyPricePaths = set_company_price_paths(_info);
    try
    {
        if (_info.mode_ <= 10)
        {
            if (_info.mode_ == 0 && !skipPrompt)
            {
                std::cout << "this is train, will probably contaminate the existing train files" << std::endl;
                std::cout << "enter y to continue, enter any other key to abort" << std::endl;
                char check = '\0';
                std::cin >> check;
                if (check != 'y')
                    std::exit(0);
            }
            RunMode runMode(_info, companyPricePaths);
        }
        else
        {
            CalARR calARR(companyPricePaths, "train", _info);
            CalARR calARR1(companyPricePaths, "test", _info);
        }
    }
    catch (std::exception &e)
    {
        std::cout << "exception: " << e.what() << std::endl;
    }
    auto end = std::chrono::steady_clock::now();
    std::cout << "time: " << std::chrono::duration_cast<std::chrono::milliseconds>(end - begin).count() / 1000.0
              << " s" << std::endl;
    return 0;
}
