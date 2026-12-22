#ifndef TECH_MIX_STRATEGY_STRATEGY_H
#define TECH_MIX_STRATEGY_STRATEGY_H

#include <vector>

class Strategy
{
public:
    class StrategyBuyorSell
    {
    public:
        int techIndex_ = -1;
        std::vector<int> decimal_;
    };

    StrategyBuyorSell buy_;
    StrategyBuyorSell sell_;

    Strategy(int techIndexBuy, std::vector<int> strategyBuy, int techIndexSell, std::vector<int> strategySell)
    {
        buy_.techIndex_ = techIndexBuy;
        buy_.decimal_ = std::move(strategyBuy);
        sell_.techIndex_ = techIndexSell;
        sell_.decimal_ = std::move(strategySell);
    }
    Strategy() = default;
};

#endif // TECH_MIX_STRATEGY_STRATEGY_H
