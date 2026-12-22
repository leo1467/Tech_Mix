#include "strategy/particle.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <numeric>

#include "utils/functions.h"

Particle::Particle(CompanyInfo *company, bool isRecordOn, std::vector<int> variables)
{
    init(company, isRecordOn, std::move(variables));
}

void Particle::init(CompanyInfo *company, bool isRecordOn, std::vector<int> variables)
{
    company_ = company;
    techIndex_ = company_->info_->techIndex_;
    techType_ = company_->info_->techType_;
    remain_ = company->info_->iniFundLV_;
    isRecordOn_ = isRecordOn;

    buyVariNum_ = techParaNum[company_->info_->techIndexs_.front()];
    sellVariNum_ = techParaNum[company_->info_->techIndexs_.back()];
    strategy_.buy_.techIndex_ = company_->info_->techIndexs_.front();
    strategy_.sell_.techIndex_ = company_->info_->techIndexs_.back();

    eachVariableBitsNum_.clear();
    if (!company_->info_->mixedTech_)
    {
        eachVariableBitsNum_ = allTechEachVariableBitsNum_[techIndex_];
    }
    else if (company_->info_->mixedTech_ && company_->info_->mixType_ == 2)
    {
        eachVariableBitsNum_.insert(eachVariableBitsNum_.end(),
                                    allTechEachVariableBitsNum_[strategy_.buy_.techIndex_].begin(),
                                    allTechEachVariableBitsNum_[strategy_.buy_.techIndex_].begin() + buyVariNum_);
        eachVariableBitsNum_.insert(eachVariableBitsNum_.end(),
                                    allTechEachVariableBitsNum_[strategy_.sell_.techIndex_].begin(),
                                    allTechEachVariableBitsNum_[strategy_.sell_.techIndex_].begin() + sellVariNum_);
    }
    if (!variables.empty())
    {
        strategy_.buy_.decimal_ =
            std::vector<int>(variables.begin(), variables.begin() + techParaNum[company_->info_->techIndexs_.front()]);
        strategy_.sell_.decimal_ =
            std::vector<int>(variables.begin() + techParaNum[company_->info_->techIndexs_.front()], variables.end());
    }
    bitsNum_ = std::accumulate(eachVariableBitsNum_.begin(), eachVariableBitsNum_.end(), 0);
    binary_.resize(bitsNum_);
    variableNum_ = static_cast<int>(eachVariableBitsNum_.size());
    decimal_.resize(variableNum_);
    for (std::size_t i = 0; i < variables.size(); i++)
    {
        decimal_[i] = variables[i];
    }
}

void Particle::instant_trade(const std::string &startDate, const std::string &endDate, bool hold)
{
    std::vector<TechTable> tmp(company_->info_->allTech_.size());
    for (auto techIndex : company_->info_->techIndexs_)
    {
        tmp[techIndex] = TechTable(company_, techIndex);
    }
    if (tmp[company_->info_->techIndex_].company_ == nullptr)
    {
        tmp[company_->info_->techIndex_].date_ = tmp[strategy_.buy_.techIndex_].date_;
        tmp[company_->info_->techIndex_].price_ = tmp[strategy_.buy_.techIndex_].price_;
    }
    tables_ = &tmp;
    int startRow = find_index_of_string_in_vec((*tables_)[company_->info_->techIndexs_.front()].date_, startDate);
    int endRow = find_index_of_string_in_vec((*tables_)[company_->info_->techIndexs_.back()].date_, endDate);
    std::string holdData;
    std::string *holdDataPtr = nullptr;
    push_holdData_column_Name(hold, holdData, holdDataPtr, "");
    trade(startRow, endRow, true, holdDataPtr);
    std::ofstream out;
    set_instant_trade_file(out, startDate, endDate);
    output_trade_record(out);
    out.close();
    set_instant_trade_holdData(hold, holdData, startDate, endDate);
}

void Particle::push_holdData_column_Name(bool hold, std::string &holdData, std::string *&holdDataPtr,
                                         const std::string &windowName)
{
    if (hold)
    {
        holdData.clear();
        holdData += "Date,Price,hold 1,hold 2,buy,sell,sell date,B&H fund level," + windowName + " fund level,";
        for (int i = 0; i < 20; i++)
        {
            holdData += ",";
        }
        holdData += "\n";
        holdDataPtr = &holdData;
    }
}

void Particle::set_instant_trade_file(std::ofstream &out, const std::string &startDate, const std::string &endDate)
{
    std::string titleVariables = set_title_variables();
    std::string showVariablesInFile;
    for (auto i : strategy_.buy_.decimal_)
    {
        showVariablesInFile += ",";
        showVariablesInFile += std::to_string(i);
    }
    showVariablesInFile += ",";
    for (auto i : strategy_.sell_.decimal_)
    {
        showVariablesInFile += ",";
        showVariablesInFile += std::to_string(i);
    }
    out.open(company_->companyName_ + "_" + techType_ + titleVariables + "instantTrade_" + startDate + "_" + endDate +
             ".csv");
    out << "company,startDate,endDate," << std::endl;
    out << company_->companyName_ << "," << startDate << "," << endDate << showVariablesInFile << "\n\n";
}

std::string Particle::set_title_variables()
{
    std::string titleVariables;
    for (auto i : strategy_.buy_.decimal_)
    {
        titleVariables += "_";
        titleVariables += std::to_string(i);
    }
    titleVariables += "-";
    for (auto i : strategy_.sell_.decimal_)
    {
        titleVariables += std::to_string(i);
        titleVariables += "_";
    }
    return titleVariables;
}

void Particle::output_trade_record(std::ofstream &out)
{
    out << tradeRecord_;
}

void Particle::set_instant_trade_holdData(bool hold, const std::string &holdData, const std::string &startDate,
                                          const std::string &endDate)
{
    if (hold)
    {
        std::string titleVariables = set_title_variables();
        std::ofstream holdFile(company_->companyName_ + "_" + company_->info_->techType_ + titleVariables + "_hold_" +
                               startDate + "_" + endDate + ".csv");
        holdFile << holdData;
        holdFile.close();
    }
}

void Particle::ini_buyNum_sellNum()
{
    buyNum_ = 0;
    sellNum_ = 0;
}

void Particle::trade(int startRow, int endRow, bool lastRecord, std::string *holdDataPtr)
{
    int stockHold = 0;
    push_tradeData_column_name();
    ini_buyNum_sellNum();
    bool buyCondition = false;
    bool sellCondition = false;
    bool techNotAll0 =
        !std::all_of(strategy_.buy_.decimal_.begin(), strategy_.buy_.decimal_.end(), [](int i) { return i == 0; });
    techNotAll0 = techNotAll0 &&
                  !std::all_of(strategy_.sell_.decimal_.begin(), strategy_.sell_.decimal_.end(),
                               [](int i) { return i == 0; });
    if (holdDataPtr != nullptr && BHremain_ == company_->info_->iniFundLV_)
    {
        BHHold_ = static_cast<int>(std::floor(BHremain_ / (*tables_)[strategy_.buy_.techIndex_].price_[startRow]));
        BHremain_ = BHremain_ - BHHold_ * (*tables_)[strategy_.buy_.techIndex_].price_[startRow];
    }
    for (int i = startRow; i <= endRow; i++)
    {
        push_holdData_date_price(holdDataPtr, i);
        if (techNotAll0 && set_buy_sell_condition(buyCondition, stockHold, i, endRow, true))
        {
            stockHold = static_cast<int>(std::floor(remain_ / (*tables_)[strategy_.buy_.techIndex_].price_[i]));
            remain_ = remain_ - stockHold * (*tables_)[strategy_.buy_.techIndex_].price_[i];
            buyNum_++;
            push_tradeData_buy(stockHold, i);
            push_holdData_buy(holdDataPtr, i, stockHold * (*tables_)[strategy_.buy_.techIndex_].price_[i] + remain_);
        }
        else if (techNotAll0 && set_buy_sell_condition(sellCondition, stockHold, i, endRow, false))
        {
            remain_ = remain_ + static_cast<double>(stockHold) * (*tables_)[strategy_.sell_.techIndex_].price_[i];
            stockHold = 0;
            sellNum_++;
            push_tradeData_sell(stockHold, i);
            push_holdData_sell(endRow, holdDataPtr, i, remain_);
            hold1OrHold2_ = (hold1OrHold2_ == 1) ? 2 : 1;
        }
        else if (holdDataPtr != nullptr && stockHold != 0)
        {
            push_holdData_holding(holdDataPtr, i, stockHold * (*tables_)[strategy_.buy_.techIndex_].price_[i] + remain_);
        }
        else if (holdDataPtr != nullptr && stockHold == 0)
        {
            push_holdData_not_holding(holdDataPtr, i, remain_);
        }
    }
    check_buyNum_sellNum();
    RoR_ = (remain_ - company_->info_->iniFundLV_) / company_->info_->iniFundLV_ * 100.0;
    push_tradeData_last(lastRecord);
}

bool Particle::set_buy_sell_condition(bool &condition, int stockHold, int i, int endRow, bool isBuy)
{
    if (isBuy)
    {
        condition = !stockHold &&
                    (*buy[strategy_.buy_.techIndex_])(tables_, strategy_.buy_.techIndex_, strategy_.buy_.decimal_, i) &&
                    i != endRow;
        return condition;
    }
    condition = stockHold &&
                ((*sell[strategy_.sell_.techIndex_])(tables_, strategy_.sell_.techIndex_, strategy_.sell_.decimal_, i) ||
                 i == endRow);
    return condition;
}

void Particle::push_holdData_date_price(std::string *holdDataPtr, int i)
{
    if (holdDataPtr != nullptr)
    {
        *holdDataPtr += (*tables_)[strategy_.buy_.techIndex_].date_[i];
        *holdDataPtr += ",";
        *holdDataPtr += set_precision((*tables_)[strategy_.buy_.techIndex_].price_[i]);
        *holdDataPtr += ",";
    }
}

void Particle::push_tradeData_column_name()
{
    if (isRecordOn_)
    {
        auto add_header = [&tradeRecord_ = this->tradeRecord_](int techIndex)
        {
            switch (techIndex)
            {
                case 0:
                case 1:
                case 2:
                    tradeRecord_ += ",date,price,preday 1,preday 2,today 1,today 2,stockHold,remain,fund LV\n";
                    break;
                case 3:
                    tradeRecord_ += ",date,price,RSI,stockHold,remain,fund LV\n";
                    break;
            }
        };
        tradeRecord_.clear();
        if (!company_->info_->mixedTech_)
        {
            add_header(techIndex_);
        }
        else
        {
            for (auto techIndex : company_->info_->techIndexs_)
            {
                add_header(techIndex);
            }
        }
    }
}

void Particle::push_tradeData_buy(int stockHold, int i)
{
    if (isRecordOn_)
    {
        tradeRecord_ += "buy,";
        tradeRecord_ += (*tables_)[strategy_.buy_.techIndex_].date_[i] + ",";
        tradeRecord_ += set_precision((*tables_)[strategy_.buy_.techIndex_].price_[i]) + ",";
        switch (strategy_.buy_.techIndex_)
        {
            case 0:
            case 1:
            case 2:
                tradeRecord_ += set_precision((*tables_)[strategy_.buy_.techIndex_].techTable_[i - 1][strategy_.buy_.decimal_[0]]) + ",";
                tradeRecord_ += set_precision((*tables_)[strategy_.buy_.techIndex_].techTable_[i - 1][strategy_.buy_.decimal_[1]]) + ",";
                tradeRecord_ += set_precision((*tables_)[strategy_.buy_.techIndex_].techTable_[i][strategy_.buy_.decimal_[0]]) + ",";
                tradeRecord_ += set_precision((*tables_)[strategy_.buy_.techIndex_].techTable_[i][strategy_.buy_.decimal_[1]]) + ",";
                break;
            case 3:
                tradeRecord_ += set_precision((*tables_)[strategy_.buy_.techIndex_].techTable_[i][strategy_.buy_.decimal_[0]]) + ",";
                break;
        }
        tradeRecord_ += std::to_string(stockHold) + ",";
        tradeRecord_ += set_precision(remain_) + ",";
        tradeRecord_ += set_precision(remain_ + stockHold * (*tables_)[strategy_.buy_.techIndex_].price_[i]) + "\n";
    }
}

void Particle::push_extra_techData(int i, std::string *holdDataPtr)
{
    if (holdDataPtr != nullptr)
    {
        auto add_data = [i, holdDataPtr, tables_ = this->tables_](int techIndex, const std::vector<int> &decimal)
        {
            switch (techIndex)
            {
                case 0:
                case 1:
                case 2:
                    for (auto variable : decimal)
                    {
                        *holdDataPtr += set_precision((*tables_)[techIndex].techTable_[i][variable]) + ",";
                    }
                    break;
                case 3:
                    *holdDataPtr += set_precision((*tables_)[techIndex].techTable_[i][decimal[0]]) + ",";
                    break;
            }
        };
        for (auto variable : strategy_.buy_.decimal_)
        {
            *holdDataPtr += std::to_string(variable) + ",";
        }
        *holdDataPtr += ",";
        add_data(strategy_.buy_.techIndex_, strategy_.buy_.decimal_);
        *holdDataPtr += ",";
        for (auto variable : strategy_.sell_.decimal_)
        {
            *holdDataPtr += std::to_string(variable) + ",";
        }
        *holdDataPtr += ",";
        add_data(strategy_.sell_.techIndex_, strategy_.sell_.decimal_);
    }
}

void Particle::push_holdData_buy(std::string *holdDataPtr, int i, double windowFundLv)
{
    if (holdDataPtr != nullptr)
    {
        if (hold1OrHold2_ == 2)
        {
            *holdDataPtr += ",";
        }
        *holdDataPtr += set_precision((*tables_)[strategy_.buy_.techIndex_].price_[i]);
        if (hold1OrHold2_ == 1)
        {
            *holdDataPtr += ",";
        }
        *holdDataPtr += ",";
        *holdDataPtr += set_precision((*tables_)[strategy_.buy_.techIndex_].price_[i]);
        *holdDataPtr += ",,,";
        *holdDataPtr += set_precision(BHHold_ * (*tables_)[strategy_.buy_.techIndex_].price_[i] + BHremain_) + ",";
        *holdDataPtr += set_precision(windowFundLv) + ",";
        push_extra_techData(i, holdDataPtr);
        *holdDataPtr += "\n";
    }
}

void Particle::push_tradeData_sell(int stockHold, int i)
{
    if (isRecordOn_)
    {
        tradeRecord_ += "sell,";
        tradeRecord_ += (*tables_)[strategy_.sell_.techIndex_].date_[i] + ",";
        tradeRecord_ += set_precision((*tables_)[strategy_.sell_.techIndex_].price_[i]) + ",";
        switch (strategy_.sell_.techIndex_)
        {
            case 0:
            case 1:
            case 2:
                tradeRecord_ += set_precision((*tables_)[strategy_.sell_.techIndex_].techTable_[i - 1][strategy_.sell_.decimal_[0]]) + ",";
                tradeRecord_ += set_precision((*tables_)[strategy_.sell_.techIndex_].techTable_[i - 1][strategy_.sell_.decimal_[1]]) + ",";
                tradeRecord_ += set_precision((*tables_)[strategy_.sell_.techIndex_].techTable_[i][strategy_.sell_.decimal_[0]]) + ",";
                tradeRecord_ += set_precision((*tables_)[strategy_.sell_.techIndex_].techTable_[i][strategy_.sell_.decimal_[1]]) + ",";
                break;
            case 3:
                tradeRecord_ += set_precision((*tables_)[strategy_.sell_.techIndex_].techTable_[i][strategy_.sell_.decimal_[0]]) + ",";
                break;
        }
        tradeRecord_ += std::to_string(stockHold) + ",";
        tradeRecord_ += set_precision(remain_) + ",";
        tradeRecord_ += set_precision(remain_ + stockHold * (*tables_)[strategy_.sell_.techIndex_].price_[i]) + "\n\n";
    }
}

void Particle::push_holdData_sell(int endRow, std::string *holdDataPtr, int i, double windowFundLv)
{
    if (holdDataPtr != nullptr)
    {
        if (hold1OrHold2_ == 2)
        {
            *holdDataPtr += ",";
        }
        *holdDataPtr += set_precision((*tables_)[strategy_.sell_.techIndex_].price_[i]);
        if (hold1OrHold2_ == 1)
        {
            *holdDataPtr += ",";
        }
        if (i == endRow)
        {
            *holdDataPtr += ",,,";
            *holdDataPtr += set_precision((*tables_)[strategy_.sell_.techIndex_].price_[i]);
            *holdDataPtr += ",";
        }
        else
        {
            *holdDataPtr += ",,";
            *holdDataPtr += set_precision((*tables_)[strategy_.sell_.techIndex_].price_[i]);
            *holdDataPtr += ",,";
        }
        *holdDataPtr += set_precision(BHHold_ * (*tables_)[strategy_.sell_.techIndex_].price_[i] + BHremain_) + ",";
        *holdDataPtr += set_precision(windowFundLv) + ",";
        push_extra_techData(i, holdDataPtr);
        *holdDataPtr += "\n";
    }
}

void Particle::push_holdData_holding(std::string *holdDataPtr, int i, double windowFundLv)
{
    if (hold1OrHold2_ == 2)
    {
        *holdDataPtr += ",";
    }
    *holdDataPtr += set_precision((*tables_)[strategy_.sell_.techIndex_].price_[i]);
    if (hold1OrHold2_ == 1)
    {
        *holdDataPtr += ",";
    }
    *holdDataPtr += ",,,,";
    *holdDataPtr += set_precision(BHHold_ * (*tables_)[strategy_.buy_.techIndex_].price_[i] + BHremain_) + ",";
    *holdDataPtr += set_precision(windowFundLv) + ",";
    push_extra_techData(i, holdDataPtr);
    *holdDataPtr += "\n";
}

void Particle::push_holdData_not_holding(std::string *holdDataPtr, int i, double windowFundLv)
{
    *holdDataPtr += ",,,,,";
    *holdDataPtr += set_precision(BHHold_ * (*tables_)[strategy_.buy_.techIndex_].price_[i] + BHremain_) + ",";
    *holdDataPtr += set_precision(windowFundLv) + ",";
    push_extra_techData(i, holdDataPtr);
    *holdDataPtr += "\n";
}

void Particle::check_buyNum_sellNum()
{
    if (buyNum_ != sellNum_)
    {
        std::cout << "particle.buyNum_ = " << buyNum_ << ", particle.sellNum_ = " << sellNum_ << std::endl;
        std::cout << tradeRecord_ << std::endl;
        std::exit(1);
    }
}

void Particle::push_tradeData_last(bool lastRecord)
{
    if (isRecordOn_ && lastRecord)
    {
        tradeRecord_ += "buyNum," + std::to_string(buyNum_);
        tradeRecord_ += ",sellNum," + std::to_string(sellNum_) + "\n";
        tradeRecord_ += "remain," + set_precision(remain_) + "\n";
        tradeRecord_ += "return rate," + set_precision(RoR_) + "%\n";
    }
}

void Particle::reset(double RoR)
{
    std::fill(binary_.begin(), binary_.end(), 0);
    std::fill(decimal_.begin(), decimal_.end(), 0);
    buyNum_ = 0;
    sellNum_ = 0;
    remain_ = company_->info_->iniFundLV_;
    RoR_ = RoR;
    tradeRecord_.clear();
    trainOrTestData_.clear();
    gen_ = 0;
    exp_ = 0;
    isRecordOn_ = false;
    bestCnt_ = 0;
}

void Particle::measure(BetaMatrix &betaMatrix)
{
    double r;
    for (int i = 0; i < betaMatrix.bitsNum_; i++)
    {
        r = static_cast<double>(std::rand()) / static_cast<double>(RAND_MAX);
        binary_[i] = (r < betaMatrix.matrix_[i]) ? 1 : 0;
    }
}

void Particle::convert_bi_dec()
{
    for (int variableIndex = 0, bitIndex = 0; variableIndex < variableNum_; variableIndex++)
    {
        for (int fakeIndex = 0, variableBitPosition = bitIndex, power = eachVariableBitsNum_[variableIndex] - 1;
             fakeIndex < eachVariableBitsNum_[variableIndex]; fakeIndex++, variableBitPosition++, power--)
        {
            decimal_[variableIndex] += static_cast<int>(std::pow(2, power)) * binary_[variableBitPosition];
        }
        decimal_[variableIndex]++;
        bitIndex += eachVariableBitsNum_[variableIndex];
    }
    determine_techIndex_and_set_strategy();
}

void Particle::determine_techIndex_and_set_strategy()
{
    if (!company_->info_->mixedTech_)
    {
        switch (company_->info_->techIndex_)
        {
            case 0:
                set_strategy(techIndex_, std::vector<int>{decimal_[0], decimal_[1]}, techIndex_,
                             std::vector<int>{decimal_[2], decimal_[3]});
                break;
            case 3:
                set_strategy(techIndex_, decimal_, techIndex_, decimal_);
                strategy_.buy_.decimal_[1]--;
                strategy_.buy_.decimal_[2]--;
                strategy_.sell_.decimal_[1]--;
                strategy_.sell_.decimal_[2]--;
                break;
        }
    }
    else
    {
        int buyIndex = company_->info_->techIndexs_.front();
        int sellIndex = company_->info_->techIndexs_.back();
        std::vector<int> buyVari(decimal_.begin(), decimal_.begin() + buyVariNum_);
        std::vector<int> sellVari(decimal_.begin() + buyVariNum_, decimal_.end());
        set_strategy(buyIndex, buyVari, sellIndex, sellVari);

        if (strategy_.buy_.techIndex_ == 3)
        {
            strategy_.buy_.decimal_[1]--;
            strategy_.buy_.decimal_[2]--;
        }
        if (strategy_.sell_.techIndex_ == 3)
        {
            strategy_.sell_.decimal_[1]--;
            strategy_.sell_.decimal_[2]--;
        }
    }
}

void Particle::set_strategy(int buyTechIndex, std::vector<int> buyDecimal, int sellTechIndex,
                            std::vector<int> sellDecimal)
{
    strategy_.buy_.techIndex_ = buyTechIndex;
    strategy_.buy_.decimal_ = std::move(buyDecimal);
    strategy_.sell_.techIndex_ = sellTechIndex;
    strategy_.sell_.decimal_ = std::move(sellDecimal);
}

void Particle::print(std::ostream &out)
{
    if (company_->info_->debug_)
    {
        for (int variableIndex = 0, bitIndex = 0; variableIndex < variableNum_; variableIndex++)
        {
            for (int fakeBitIndex = 0; fakeBitIndex < eachVariableBitsNum_[variableIndex]; fakeBitIndex++, bitIndex++)
            {
                out << binary_[bitIndex] << ",";
            }
            out << " ,";
        }
        for (int variableIndex = 0; variableIndex < variableNum_; variableIndex++)
        {
            out << decimal_[variableIndex] << ",";
        }
    }
    out << set_precision(RoR_) << "%," << std::endl;
}

void Particle::record_train_test_data(int startRow, int endRow, std::string *holdDataPtr,
                                      std::vector<std::vector<std::string>> *trainFile)
{
    isRecordOn_ = true;
    if (holdDataPtr == nullptr)
    {
        remain_ = company_->info_->iniFundLV_;
    }
    trade(startRow, endRow, false, holdDataPtr);
    trainOrTestData_.clear();
    if (holdDataPtr == nullptr)
    {
        if (trainFile != nullptr)
        {
            for (std::size_t row = 0; row < 6; row++)
            {
                for (std::size_t col = 0; col < (*trainFile)[row].size(); col++)
                {
                    trainOrTestData_ += (*trainFile)[row][col] + ",";
                }
                trainOrTestData_ += "\n";
            }
            trainOrTestData_ += "\n";
        }
        else
        {
            trainOrTestData_ += "tech type," + techType_ + "\n";
            trainOrTestData_ += "algo," + company_->info_->algoType_ + "\n";
            trainOrTestData_ += "theta," + set_precision(company_->info_->delta_) + "\n";
            trainOrTestData_ += "exp," + std::to_string(company_->info_->expNum_) + "\n";
            trainOrTestData_ += "gen," + std::to_string(company_->info_->genNum_) + "\n";
            trainOrTestData_ += "p number," + std::to_string(company_->info_->particleNum_) + "\n\n";
        }
        trainOrTestData_ += "initial fund," + set_precision(company_->info_->iniFundLV_) + "\n";
        trainOrTestData_ += "final fund," + set_precision(remain_) + "\n";
        trainOrTestData_ += "final return," + set_precision(remain_ - company_->info_->iniFundLV_) + "\n";
        trainOrTestData_ += "return rate," + set_precision(RoR_) + "%\n\n";
        trainOrTestData_ += company_->info_->allTech_[strategy_.buy_.techIndex_] + "\n";
        for (auto i : strategy_.buy_.decimal_)
        {
            trainOrTestData_ += std::to_string(i) + ",";
        }
        trainOrTestData_ += "\n";
        trainOrTestData_ += company_->info_->allTech_[strategy_.sell_.techIndex_] + "\n";
        for (auto i : strategy_.sell_.decimal_)
        {
            trainOrTestData_ += std::to_string(i) + ",";
        }
        trainOrTestData_ += "\n\n";
        if (remain_ - company_->info_->iniFundLV_ == 0)
        {
            exp_ = 0;
            gen_ = 0;
            bestCnt_ = 0;
        }
        trainOrTestData_ += "best exp," + std::to_string(exp_) + "\n";
        trainOrTestData_ += "best gen," + std::to_string(gen_) + "\n";
        trainOrTestData_ += "best cnt," + std::to_string(bestCnt_) + "\n\n";
        trainOrTestData_ += "trade," + std::to_string(sellNum_) + "\n";
        trainOrTestData_ += tradeRecord_;
    }
}
