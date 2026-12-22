#ifndef TECH_MIX_ALGO_TRAIN_PERIOD_H
#define TECH_MIX_ALGO_TRAIN_PERIOD_H

#include <fstream>
#include <string>
#include <vector>

#include "algo/beta_matrix.h"
#include "data/company.h"
#include "data/tech_table.h"
#include "strategy/particle.h"

class TrainAPeriod
{
public:
    CompanyInfo &company_;
    std::vector<TechTable> &tables_;

    std::vector<Particle> particles_;
    std::vector<Particle> globalP_; // 0: best, 1: globalBest, 2: globalWorst, 3: localBest, 4: localWorst
    BetaMatrix betaMatrix_;

    int startRow_ = -1;
    int endRow_ = -1;

    double actualDelta_ = -1.0;
    int compareNew_ = -1;
    int compareOld_ = -1;

    std::ofstream debugOut_;
    bool debug_ = false;
    bool record_ = false;

    std::string trainData_;

    void create_particles();
    void create_betaMatrix();
    std::ofstream set_debug_file(int expCnt);
    void start_exp(int expCnt);
    void initialize_KNQTS();
    void output_debug_exp(int expCnt);
    void evolve_particles(int i);
    void start_gen(int expCnt, int genCnt);
    void output_debug_gen(int genCnt);
    void output_debug_particle(int i);
    void store_exp_gen(int expCnt, int genCnt);
    void update_local();
    void update_global();
    void choose_algo();
    void QTS();
    void GQTS();
    void GNQTS();
    void KNQTScompare();
    void KNQTSmultiply();
    void output_debug_beta();
    void update_best(int renewBest);

    TrainAPeriod(CompanyInfo &company, std::vector<TechTable> &tables, int startRow, int endRow,
                 const std::string &windowName = "", bool record = false);
};

#endif // TECH_MIX_ALGO_TRAIN_PERIOD_H
