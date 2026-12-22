#ifndef TECH_MIX_DATA_SLIDING_WINDOW_H
#define TECH_MIX_DATA_SLIDING_WINDOW_H

#include <string>
#include <tuple>
#include <vector>

#include "data/company.h"

class TestWindow
{
protected:
    CompanyInfo &company_;

public:
    std::string windowName_;
    std::tuple<std::string, char, int, int> windowComponent_;
    int tableStartRow_ = -1;
    int trainLength_ = -1;
    int testLength_ = -1;
    char windowType_ = '\0';
    std::vector<int> interval_;
    int intervalSize_ = 0;

    void find_test_interval();
    void find_M_test();
    void push_week(int bigWeekDay, int smallWeekDay, int bigDateRow, int smallDateRow, int dateRow, int &weekCnt,
                   std::vector<int> &weekVec);
    bool check_week(int smallWeekDay, int bigWeekDay, int smallDateRow, int bigDateRow);
    void find_W_test();
    void find_D_test();
    void print_test();

    TestWindow(CompanyInfo &company, const std::string &window);
};

class TrainWindow : public TestWindow
{
public:
    std::vector<int> interval_;
    int trainDays_ = 0;

    void find_train_interval();
    void find_M_train();
    void find_regular_M_train(std::vector<int> &endRow, std::vector<int> &startRow);
    void find_star_train(std::vector<int> &endRow, std::vector<int> &startRow);
    void find_W_train();
    void find_D_train();
    void print_train();

    TrainWindow(CompanyInfo &company, const std::string &window);
};

#endif // TECH_MIX_DATA_SLIDING_WINDOW_H
