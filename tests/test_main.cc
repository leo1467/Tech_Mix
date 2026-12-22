#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "config/info.h"
#include "config/ini_parser.h"
#include "utils/functions.h"

namespace fs = std::filesystem;

static void test_functions()
{
    assert(is_double("123.45"));
    assert(is_double("0"));
    assert(!is_double(""));
    assert(!is_double("12.3.4"));
    assert(!is_double("."));
    assert(!is_double("abc"));

    auto parts = cut_string("AAPL,V,WBA", ',');
    assert(parts.size() == 3);
    assert(parts[0] == "AAPL" && parts[1] == "V" && parts[2] == "WBA");

    char delim = '\0';
    auto tt = find_train_and_test_len("10D5", delim);
    assert(delim == 'D');
    assert(tt.size() == 2 && tt[0] == 10 && tt[1] == 5);

    assert(cal_weekday("2023-01-02") == 1); // Monday
    assert(!is_over_7_days("2020-02-27", "2020-03-02")); // 4 days apart across leap day
    assert(is_over_7_days("2020-02-24", "2020-03-02"));  // 7 days apart

    std::cout << "[PASS] test_functions\n";
}

static void test_ini_parser()
{
    fs::path tmpIni = fs::temp_directory_path() / "tech_mix_test.ini";
    {
        std::ofstream out(tmpIni);
        out << "[TARGET]\n"
            << "targetCompany=AAPL,MSFT\n"
            << "targetWindow=1W1\n"
            << "[TECNICAL]\n"
            << "firstTech=SMA\n"
            << "secTech=RSI\n"
            << "mixType=2\n"
            << "[ALGORITHM]\n"
            << "algoUse=GNQTS\n"
            << "delta=0.00016\n"
            << "expNum=5\n"
            << "genNum=100\n"
            << "pNum=10\n"
            << "mutiplyDown=0.98\n"
            << "[SYSTEM]\n"
            << "debug=true\n";
    }

    Info info(false);
    assert(info.load_from_ini(tmpIni));
    info.finalize(false);

    assert(info.setCompany_ == "AAPL,MSFT");
    assert(info.setWindow_ == "1W1");
    assert(info.techIndexs_.size() == 2 && info.techIndexs_[0] == 0 && info.techIndexs_[1] == 3);
    assert(info.techType_ == "HI-SR");
    assert(info.algoIndex_ == 2 && info.algoType_ == "GNQTS");
    assert(std::abs(info.delta_ - 0.00016) < 1e-12);
    assert(info.expNum_ == 5 && info.genNum_ == 100 && info.particleNum_ == 10);
    assert(std::abs(info.multiplyDown_ - 0.98) < 1e-12);
    assert(info.debug_ == true);
    assert(info.slidingWindows_.size() == 1 && info.slidingWindows_[0] == "1W1");

    fs::remove(tmpIni);
    std::cout << "[PASS] test_ini_parser\n";
}

int main()
{
    test_functions();
    test_ini_parser();
    std::cout << "All unit tests passed!\n";
    return 0;
}
