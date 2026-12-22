#ifndef TECH_MIX_ALGO_BETA_MATRIX_H
#define TECH_MIX_ALGO_BETA_MATRIX_H

#include <iostream>
#include <vector>

class BetaMatrix
{
public:
    int variableNum_ = 0;
    std::vector<int> eachVariableBitsNum_;
    int bitsNum_ = 0;
    std::vector<double> matrix_;

    void reset();
    void print(std::ostream &out = std::cout) const;
};

#endif // TECH_MIX_ALGO_BETA_MATRIX_H
