#include "algo/train_period.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

#include "utils/functions.h"

TrainAPeriod::TrainAPeriod(CompanyInfo &company, std::vector<TechTable> &tables, int startRow, int endRow,
                           const std::string & /*windowName*/, bool record)
    : company_(company),
      tables_(tables),
      startRow_(startRow),
      endRow_(endRow),
      actualDelta_(company.info_->delta_),
      debug_(company.info_->debug_),
      record_(record)
{
    create_particles();
    create_betaMatrix();
    globalP_[0].reset();
    for (int expCnt = 0; expCnt < company_.info_->expNum_; expCnt++)
    {
        debugOut_ = set_debug_file(expCnt);
        start_exp(expCnt);
        debugOut_.close();
    }
    globalP_[0].record_train_test_data(startRow_, endRow_);
    trainData_ = globalP_[0].trainOrTestData_;
}

void TrainAPeriod::create_particles()
{
    Particle p(&company_, debug_);
    p.tables_ = &tables_;
    p.actualDelta_ = actualDelta_;
    for (int i = 0; i < company_.info_->particleNum_; i++)
    {
        particles_.emplace_back(p);
    }
    for (int i = 0; i < 5; i++)
    {
        globalP_.emplace_back(p);
    }
}

void TrainAPeriod::create_betaMatrix()
{
    betaMatrix_.variableNum_ = particles_[0].variableNum_;
    betaMatrix_.eachVariableBitsNum_ = particles_[0].eachVariableBitsNum_;
    betaMatrix_.matrix_.resize(particles_[0].bitsNum_);
    betaMatrix_.bitsNum_ = particles_[0].bitsNum_;
}

std::ofstream TrainAPeriod::set_debug_file(int expCnt)
{
    std::ofstream out;
    if (debug_)
    {
        std::string delta = remove_zeros_at_end(actualDelta_);
        std::string title;
        title += "debug_";
        title += company_.companyName_ + "_";
        title += company_.info_->techType_ + "_";
        title += company_.info_->algoType_ + "_";
        title += delta + "_";
        title += get_date(tables_[0].date_, startRow_, endRow_) + "_";
        title += "exp_" + std::to_string(expCnt) + ".csv";
        out.open(title);
    }
    return out;
}

void TrainAPeriod::start_exp(int expCnt)
{
    output_debug_exp(expCnt);
    globalP_[1].reset();
    betaMatrix_.reset();
    initialize_KNQTS();
    for (int genCnt = 0; genCnt < company_.info_->genNum_; genCnt++)
    {
        start_gen(expCnt, genCnt);
    }
    update_best(0);
}

void TrainAPeriod::initialize_KNQTS()
{
    actualDelta_ = company_.info_->delta_;
    compareNew_ = 0;
    compareOld_ = 0;
}

void TrainAPeriod::output_debug_exp(int expCnt)
{
    if (debug_)
    {
        debugOut_ << "exp:" << expCnt << ",==========,==========" << std::endl;
    }
}

void TrainAPeriod::start_gen(int expCnt, int genCnt)
{
    output_debug_gen(genCnt);
    globalP_[3].reset();
    globalP_[4].reset(company_.info_->iniFundLV_);
    for (int i = 0; i < company_.info_->particleNum_; i++)
    {
        evolve_particles(i);
    }
    store_exp_gen(expCnt, genCnt);
    update_local();
    update_global();
    choose_algo();
    output_debug_beta();
}

void TrainAPeriod::output_debug_gen(int genCnt)
{
    if (debug_)
    {
        debugOut_ << "gen:" << genCnt << ",=====" << std::endl;
    }
}

void TrainAPeriod::evolve_particles(int i)
{
    particles_[i].reset();
    particles_[i].measure(betaMatrix_);
    particles_[i].convert_bi_dec();
    particles_[i].trade(startRow_, endRow_);
    output_debug_particle(i);
}

void TrainAPeriod::output_debug_particle(int i)
{
    if (debug_)
    {
        particles_[i].print(debugOut_);
    }
}

void TrainAPeriod::store_exp_gen(int expCnt, int genCnt)
{
    std::for_each(particles_.begin(), particles_.end(), [genCnt, expCnt](auto &p)
                  {
                      p.exp_ = expCnt;
                      p.gen_ = genCnt;
                  });
}

void TrainAPeriod::update_local()
{
    for (auto &p : particles_)
    {
        if (p.RoR_ > globalP_[3].RoR_)
        {
            globalP_[3] = p;
        }
        if (p.RoR_ < globalP_[4].RoR_)
        {
            globalP_[4] = p;
        }
    }
}

void TrainAPeriod::update_global()
{
    if (globalP_[3].RoR_ > globalP_[1].RoR_)
    {
        globalP_[1] = globalP_[3];
    }
}

void TrainAPeriod::choose_algo()
{
    switch (company_.info_->algoIndex_)
    {
        case 0:
            if (globalP_[3].RoR_ > 0)
            {
                QTS();
            }
            break;
        case 1:
            if (globalP_[1].RoR_ > 0)
            {
                GQTS();
            }
            break;
        case 2:
            if (globalP_[1].RoR_ > 0)
            {
                GNQTS();
            }
            break;
        case 3:
            if (globalP_[1].RoR_ > 0)
            {
                GNQTS();
            }
            KNQTScompare();
            KNQTSmultiply();
            break;
        default:
            std::cout << "wrong algo" << std::endl;
            std::exit(1);
    }
}

void TrainAPeriod::QTS()
{
    for (int i = 0; i < betaMatrix_.bitsNum_; i++)
    {
        if (globalP_[3].binary_[i] == 1)
        {
            betaMatrix_.matrix_[i] += actualDelta_;
        }
        if (globalP_[4].binary_[i] == 1)
        {
            betaMatrix_.matrix_[i] -= actualDelta_;
        }
    }
}

void TrainAPeriod::GQTS()
{
    for (int i = 0; i < betaMatrix_.bitsNum_; i++)
    {
        if (globalP_[1].binary_[i] == 1)
        {
            betaMatrix_.matrix_[i] += actualDelta_;
        }
        if (globalP_[4].binary_[i] == 1)
        {
            betaMatrix_.matrix_[i] -= actualDelta_;
        }
    }
}

void TrainAPeriod::GNQTS()
{
    for (int i = 0; i < betaMatrix_.bitsNum_; i++)
    {
        if (globalP_[1].binary_[i] == 1 && globalP_[4].binary_[i] == 0 && betaMatrix_.matrix_[i] < 0.5)
        {
            betaMatrix_.matrix_[i] = 1.0 - betaMatrix_.matrix_[i];
        }
        if (globalP_[1].binary_[i] == 0 && globalP_[4].binary_[i] == 1 && betaMatrix_.matrix_[i] > 0.5)
        {
            betaMatrix_.matrix_[i] = 1.0 - betaMatrix_.matrix_[i];
        }
    }
    GQTS();
}

void TrainAPeriod::KNQTScompare()
{
    switch (company_.info_->compareMode_)
    {
        case 0:
        {
            auto localBestBinaryIter = globalP_[3].binary_.begin();
            auto localWorstBinaryIter = globalP_[4].binary_.begin();
            for (; localBestBinaryIter != globalP_[3].binary_.end();)
            {
                if (*localBestBinaryIter != *localWorstBinaryIter)
                {
                    compareNew_++;
                }
                localBestBinaryIter++;
                localWorstBinaryIter++;
            }
            break;
        }
        case 1:
        {
            auto localBestDecimalIter = globalP_[3].decimal_.begin();
            auto localWorstDecimalIter = globalP_[4].decimal_.begin();
            for (; localBestDecimalIter != globalP_[3].decimal_.end() &&
                   localWorstDecimalIter != globalP_[4].decimal_.end();)
            {
                compareNew_ += std::abs(*localBestDecimalIter - *localWorstDecimalIter);
                localBestDecimalIter++;
                localWorstDecimalIter++;
            }
            break;
        }
    }
}

void TrainAPeriod::KNQTSmultiply()
{
    if (compareNew_ > compareOld_)
    {
        actualDelta_ *= company_.info_->multiplyUp_;
    }
    else
    {
        actualDelta_ *= company_.info_->multiplyDown_;
    }
    compareOld_ = compareNew_;
    compareNew_ = 0;
}

void TrainAPeriod::output_debug_beta()
{
    if (debug_)
    {
        switch (company_.info_->algoIndex_)
        {
            case 0:
                debugOut_ << "local best" << std::endl;
                globalP_[3].print(debugOut_);
                debugOut_ << "local worst" << std::endl;
                globalP_[4].print(debugOut_);
                break;
            case 1:
            case 2:
                debugOut_ << "global best" << std::endl;
                globalP_[1].print(debugOut_);
                debugOut_ << "local worst" << std::endl;
                globalP_[4].print(debugOut_);
                break;
            case 3:
                debugOut_ << "global best" << std::endl;
                globalP_[1].print(debugOut_);
                debugOut_ << "local best" << std::endl;
                globalP_[3].print(debugOut_);
                debugOut_ << "local worst" << std::endl;
                globalP_[4].print(debugOut_);
                debugOut_ << actualDelta_ << std::endl;
                break;
        }
        betaMatrix_.print(debugOut_);
    }
}

void TrainAPeriod::update_best(int renewBest)
{
    if (globalP_[0].RoR_ < globalP_[1].RoR_)
    {
        globalP_[0] = globalP_[1];
    }
    switch (renewBest)
    {
        case 0:
            if (globalP_[1].binary_ == globalP_[0].binary_)
            {
                globalP_[0].bestCnt_++;
            }
            break;
        case 1:
            if (globalP_[1].RoR_ == globalP_[0].RoR_)
            {
                globalP_[0].bestCnt_++;
            }
            break;
        default:
            std::cout << "" << std::endl;
            std::exit(1);
    }
}
