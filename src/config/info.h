#ifndef TECH_MIX_CONFIG_INFO_H
#define TECH_MIX_CONFIG_INFO_H

#include <filesystem>
#include <map>
#include <string>
#include <tuple>
#include <vector>

class Info
{
public:
    int mode_ = 11; // 0: train, 1: test, 2: tradition train, 3: tradition test, 4: brute force, 10: utility/tech gen, 11: ARR analysis

    std::string setCompany_ = "AAPL"; // "all", "AAPL,V,WBA", or "AAPL to JPM"
    std::string setWindow_ = "1W1";   // "all", "M2M,10D10,1W1", or "Y2Y to M2M"

    std::vector<int> techIndexs_ = {3, 3}; // 0: SMA, 1: WMA, 2: EMA, 3: RSI
    int mixType_ = 2;                      // 0: single, 1: mix best buy/sell, 2: GN mix, 3: choose highest RoR from 2
    bool mixedTech_ = false;
    int techIndex_ = 0;
    std::vector<int> instantTrade = {};

    std::vector<std::string> allTech_ = {"SMA", "WMA", "EMA", "RSI"};
    std::string techType_;
    int mixedTechNum_ = 0;

    int algoIndex_ = 3;
    std::vector<std::string> allAlgo_ = {"QTS", "GQTS", "GNQTS", "KNQTS"};
    std::string algoType_;

    double delta_ = 0.00016;
    int expNum_ = 50;
    int genNum_ = 10000;
    int particleNum_ = 10;
    double iniFundLV_ = 10000000.0;

    int companyThreadNum_ = 0;
    int windowThreadNum_ = 12;

    bool debug_ = false;

    int testDeltaLoop_ = 0;
    double testDeltaGap_ = 0.00001;

    double multiplyUp_ = 1.01;
    double multiplyDown_ = 0.99;
    int compareMode_ = 0; // 0: Hamming distance, 1: decimal distance

    std::string testStartYear_ = "2013-01";
    std::string testEndYear_ = "2023-01";
    double testLength_ = 0.0;

    std::string priceFolder_ = "price/";
    std::string expFolder_ = "exp_result/";
    std::string rootFolder_ = "result_";
    std::string techFolder_ = "tech/";

    std::vector<std::string> slidingWindows_ = {
        "YYY2YYY", "YYY2YY", "YYY2YH", "YYY2Y", "YYY2H", "YYY2Q", "YYY2M",
        "YY2YY",   "YY2YH",  "YY2Y",   "YY2H",  "YY2Q",  "YY2M",  "YH2YH",
        "YH2Y",    "YH2H",   "YH2Q",   "YH2M",  "Y2Y",   "Y2H",   "Y2Q",
        "Y2M",     "H2H",    "H2Q",    "H2M",   "Q2Q",   "Q2M",   "M2M",
        "H#",      "Q#",     "M#",     "20D20", "20D15", "20D10", "20D5",
        "15D15",   "15D10",  "15D5",   "10D10", "10D5",  "5D4",   "5D3",
        "5D2",     "4D4",    "4D3",    "4D2",   "3D3",   "3D2",   "2D2",
        "4W4",     "4W3",    "4W2",    "4W1",   "3W3",   "3W2",   "3W1",
        "2W2",     "2W1",    "1W1"
    };

    std::map<std::string, std::tuple<std::string, char, int, int>> slidingWindowPairs_;
    int windowNumber_ = 0;

    Info();
    explicit Info(bool autoFinalize);

    bool load_from_ini(const std::filesystem::path &iniPath);
    void finalize(bool setupFolders = true);

    void set_techIndex_and_techType();
    void slidingWindowToEx();
    void set_folder();
};

#endif // TECH_MIX_CONFIG_INFO_H
