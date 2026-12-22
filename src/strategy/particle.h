#ifndef TECH_MIX_STRATEGY_PARTICLE_H
#define TECH_MIX_STRATEGY_PARTICLE_H

#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "algo/beta_matrix.h"
#include "data/company.h"
#include "data/tech_table.h"
#include "strategy/indicators.h"
#include "strategy/strategy.h"

class Particle
{
private:
    CompanyInfo *company_ = nullptr;

public:
    int techIndex_ = 0;
    std::string techType_;

    std::vector<int> eachVariableBitsNum_;
    int bitsNum_ = 0;
    std::vector<int> binary_;
    int variableNum_ = 0;
    std::vector<int> decimal_;

    Strategy strategy_;
    int buyVariNum_ = -1;
    int sellVariNum_ = -1;

    std::vector<TechTable> *tables_ = nullptr;

    double remain_ = 0.0;
    double RoR_ = 0.0;
    int buyNum_ = 0;
    int sellNum_ = 0;
    std::string tradeRecord_;
    int gen_ = 0;
    int exp_ = 0;
    int bestCnt_ = 0;
    bool isRecordOn_ = false;

    int BHHold_ = 0;
    double BHremain_ = 0.0;

    double actualDelta_ = -1.0;

    std::string trainOrTestData_;

    int hold1OrHold2_ = 1;

    using buyOrSell = std::vector<bool (*)(std::vector<TechTable> *, int, std::vector<int> &, int)>;
    buyOrSell buy{MA::buy_condition0, MA::buy_condition0, MA::buy_condition0, RSI::buy_condition0};
    buyOrSell sell{MA::sell_condition0, MA::sell_condition0, MA::sell_condition0, RSI::sell_condition0};

    std::vector<int> techParaNum{MA::paraNum, MA::paraNum, MA::paraNum, RSI::paranNum};
    std::vector<std::vector<int>> allTechEachVariableBitsNum_{MA::eachVariableBitsNum_, MA::eachVariableBitsNum_,
                                                              MA::eachVariableBitsNum_, RSI::eachVariableBitsNum_};

    void init(CompanyInfo *company, bool isRecordOn = false, std::vector<int> variables = {});
    void instant_trade(const std::string &startDate, const std::string &endDate, bool hold = false);
    void push_holdData_column_Name(bool hold, std::string &holdData, std::string *&holdDataPtr,
                                   const std::string &windowName);
    std::string set_title_variables();
    void set_instant_trade_file(std::ofstream &out, const std::string &startDate, const std::string &endDate);
    void output_trade_record(std::ofstream &out);
    void set_instant_trade_holdData(bool hold, const std::string &holdData, const std::string &startDate,
                                    const std::string &endDate);
    void ini_buyNum_sellNum();
    void trade(int startRow, int endRow, bool lastRecord = false, std::string *holdDataPtr = nullptr);
    bool set_buy_sell_condition(bool &condition, int stockHold, int i, int endRow, bool isBuy);
    void push_holdData_date_price(std::string *holdDataPtr, int i);
    void push_tradeData_column_name();
    void push_tradeData_buy(int stockHold, int i);
    void push_holdData_buy(std::string *holdDataPtr, int i, double fundLV);
    void push_extra_techData(int i, std::string *holdDataPtr);
    void push_tradeData_sell(int stockHold, int i);
    void push_holdData_sell(int endRow, std::string *holdDataPtr, int i, double fundLV);
    void push_holdData_holding(std::string *holdDataPtr, int i, double fundLV);
    void push_holdData_not_holding(std::string *holdDataPtr, int i, double fundLV);
    void push_tradeData_last(bool lastRecord);
    void check_buyNum_sellNum();
    void reset(double RoR = 0.0);
    void measure(BetaMatrix &betaMatrix);
    void convert_bi_dec();
    void determine_techIndex_and_set_strategy();
    void set_strategy(int buyTechIndex, std::vector<int> buyDecimal, int sellTechIndex, std::vector<int> sellDecimal);
    void print(std::ostream &out = std::cout);
    void record_train_test_data(int startRow, int endRow, std::string *holdDataPtr = nullptr,
                                std::vector<std::vector<std::string>> *trainFile = nullptr);

    Particle(CompanyInfo *company, bool isRecordOn = false, std::vector<int> variables = {});
    Particle() = default;
};

#endif // TECH_MIX_STRATEGY_PARTICLE_H
