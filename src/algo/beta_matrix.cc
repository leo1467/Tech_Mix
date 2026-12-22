#include "algo/beta_matrix.h"

#include <algorithm>

void BetaMatrix::reset()
{
    std::fill(matrix_.begin(), matrix_.end(), 0.5);
}

void BetaMatrix::print(std::ostream &out) const
{
    out << "beta matrix" << std::endl;
    for (int variableIndex = 0, bitIndex = 0; variableIndex < variableNum_; variableIndex++)
    {
        for (int fakeBitIndex = 0; fakeBitIndex < eachVariableBitsNum_[variableIndex]; fakeBitIndex++, bitIndex++)
        {
            out << matrix_[bitIndex] << ",";
        }
        out << " ,";
    }
    out << std::endl;
}
