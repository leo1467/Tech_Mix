#include "data/sliding_window.h"

#include <cstdlib>
#include <iostream>

#include "utils/functions.h"

TestWindow::TestWindow(CompanyInfo &company, const std::string &window)
    : company_(company),
      windowName_(window),
      windowComponent_(company.info_->slidingWindowPairs_.at(window)),
      tableStartRow_(company.tableStartRow_)
{
    if (windowName_ != "A2A")
    {
        find_test_interval();
    }
    else
    {
        interval_.emplace_back(company_.testStartRow_);
        interval_.emplace_back(company_.testEndRow_);
    }
    for (auto &i : interval_)
    {
        i -= tableStartRow_;
    }
    intervalSize_ = static_cast<int>(interval_.size());
}

void TestWindow::find_test_interval()
{
    trainLength_ = std::get<2>(windowComponent_);
    testLength_ = std::get<3>(windowComponent_);
    switch (std::get<1>(windowComponent_))
    {
        case 'M':
        case 'S':
        {
            find_M_test();
            break;
        }
        case 'W':
        {
            find_W_test();
            break;
        }
        case 'D':
        {
            find_D_test();
            break;
        }
        default:
        {
            std::cout << "test delimiter wrong" << std::endl;
            std::exit(1);
        }
    }
}

void TestWindow::find_M_test()
{
    std::vector<int> startRow, endRow;
    for (int dateRow = company_.testStartRow_, monthCnt = testLength_ - 1; dateRow <= company_.testEndRow_; dateRow++)
    {
        if (company_.date_[dateRow - 1].substr(5, 2) != company_.date_[dateRow].substr(5, 2))
        {
            monthCnt++;
            if (monthCnt == testLength_)
            {
                startRow.emplace_back(dateRow);
                monthCnt = 0;
            }
        }
    }
    for (int dateRow = company_.testStartRow_, monthCnt = 0; dateRow <= company_.testEndRow_; dateRow++)
    {
        if (company_.date_[dateRow].substr(5, 2) != company_.date_[dateRow + 1].substr(5, 2))
        {
            monthCnt++;
            if (monthCnt == testLength_ || dateRow == company_.testEndRow_)
            {
                endRow.emplace_back(dateRow);
                monthCnt = 0;
            }
        }
    }
    check_startRowSize_endRowSize(static_cast<int>(startRow.size()), static_cast<int>(endRow.size()));
    interval_ = save_startRow_EndRow(startRow, endRow);
}

void TestWindow::find_W_test()
{
    std::vector<int> startRow, endRow;
    int smallWeekDay = -1, bigWeekDay = -1;
    startRow.emplace_back(company_.testStartRow_);
    for (int dateRow = company_.testStartRow_ + 1, startRowWeekCnt = 0, endRowWeekCnt = 0;
         dateRow <= company_.testEndRow_; dateRow++)
    {
        smallWeekDay = cal_weekday(company_.date_[dateRow - 1]);
        bigWeekDay = cal_weekday(company_.date_[dateRow]);
        push_week(smallWeekDay, bigWeekDay, dateRow - 1, dateRow, dateRow, startRowWeekCnt, startRow);

        smallWeekDay = cal_weekday(company_.date_[dateRow]);
        bigWeekDay = cal_weekday(company_.date_[dateRow + 1]);
        push_week(smallWeekDay, bigWeekDay, dateRow, dateRow + 1, dateRow, endRowWeekCnt, endRow);
    }
    if (endRow.back() != company_.testEndRow_)
    {
        endRow.emplace_back(company_.testEndRow_);
    }
    check_startRowSize_endRowSize(static_cast<int>(startRow.size()), static_cast<int>(endRow.size()));
    interval_ = save_startRow_EndRow(startRow, endRow);
}

void TestWindow::push_week(int smallWeekDay, int bigWeekDay, int smallDateRow, int bigDateRow, int dateRow,
                           int &weekCnt, std::vector<int> &weekVec)
{
    if (check_week(smallWeekDay, bigWeekDay, smallDateRow, bigDateRow))
    {
        weekCnt++;
        if (weekCnt == testLength_)
        {
            weekVec.emplace_back(dateRow);
            weekCnt = 0;
        }
    }
}

bool TestWindow::check_week(int smallWeekDay, int bigWeekDay, int smallDateRow, int bigDateRow)
{
    return smallWeekDay > bigWeekDay || is_over_7_days(company_.date_[smallDateRow], company_.date_[bigDateRow]);
}

void TestWindow::find_D_test()
{
    std::vector<int> startRow, endRow;
    for (int dateRow = company_.testStartRow_; dateRow <= company_.testEndRow_; dateRow += testLength_)
    {
        startRow.emplace_back(dateRow);
    }
    for (int dateRow = company_.testStartRow_ + testLength_ - 1; dateRow <= company_.testEndRow_; dateRow += testLength_)
    {
        endRow.emplace_back(dateRow);
    }
    if (endRow.back() != company_.testEndRow_)
    {
        endRow.emplace_back(company_.testEndRow_);
    }
    check_startRowSize_endRowSize(static_cast<int>(startRow.size()), static_cast<int>(endRow.size()));
    interval_ = save_startRow_EndRow(startRow, endRow);
}

void TestWindow::print_test()
{
    std::cout << "test window: " << windowName_ << "=" << std::get<0>(windowComponent_) << std::endl;
    for (auto it = interval_.begin(); it != interval_.end(); it++)
    {
        std::cout << company_.date_[*it + tableStartRow_] << "~" << company_.date_[*(++it) + tableStartRow_]
                  << std::endl;
    }
    std::cout << "==========" << std::endl;
}

TrainWindow::TrainWindow(CompanyInfo &company, const std::string &window) : TestWindow(company, window)
{
    if (TestWindow::windowName_ != "A2A")
    {
        find_train_interval();
        for (auto &i : interval_)
        {
            i -= tableStartRow_;
        }
    }
    else
    {
        interval_ = TestWindow::interval_;
    }
    for (auto intervalIter = interval_.begin(); intervalIter != interval_.end(); intervalIter += 2)
    {
        trainDays_ += *(intervalIter + 1) - *intervalIter + 1;
    }
}

void TrainWindow::find_train_interval()
{
    switch (std::get<1>(windowComponent_))
    {
        case 'M':
        case 'S':
        {
            find_M_train();
            break;
        }
        case 'W':
        {
            find_W_train();
            break;
        }
        case 'D':
        {
            find_D_train();
            break;
        }
        default:
        {
            std::cout << "trainWindow exception" << std::endl;
            std::exit(1);
        }
    }
}

void TrainWindow::find_M_train()
{
    std::vector<int> startRow, endRow;
    switch (std::get<1>(windowComponent_))
    {
        case 'M':
        {
            find_regular_M_train(endRow, startRow);
            break;
        }
        case 'S':
        {
            find_star_train(endRow, startRow);
            break;
        }
    }
    check_startRowSize_endRowSize(static_cast<int>(startRow.size()), static_cast<int>(endRow.size()));
    interval_ = save_startRow_EndRow(startRow, endRow);
}

void TrainWindow::find_regular_M_train(std::vector<int> &endRow, std::vector<int> &startRow)
{
    for (int intervalIndex = 0; intervalIndex < intervalSize_; intervalIndex += 2)
    {
        for (int dateRow = TestWindow::interval_[intervalIndex] - 1 + tableStartRow_, monthCnt = 0; dateRow > 0;
             dateRow--)
        {
            if (company_.date_[dateRow].substr(5, 2) != company_.date_[dateRow - 1].substr(5, 2))
            {
                monthCnt++;
                if (monthCnt == trainLength_)
                {
                    startRow.emplace_back(dateRow);
                    break;
                }
            }
        }
        endRow.emplace_back(TestWindow::interval_[intervalIndex] - 1 + tableStartRow_);
    }
}

void TrainWindow::find_star_train(std::vector<int> &endRow, std::vector<int> &startRow)
{
    for (int intervalIndex = 0; intervalIndex < intervalSize_; intervalIndex++)
    {
        for (int dateRow = TestWindow::interval_[intervalIndex] - 1 + tableStartRow_, monthCnt = 0; dateRow > 0;
             dateRow--)
        {
            if (company_.date_[dateRow].substr(5, 2) != company_.date_[dateRow - 1].substr(5, 2))
            {
                monthCnt++;
                if (monthCnt == 12 && intervalIndex % 2 == 0)
                {
                    startRow.emplace_back(dateRow);
                    break;
                }
                else if (monthCnt == 12 && intervalIndex % 2 == 1)
                {
                    endRow.emplace_back(dateRow - 1);
                    break;
                }
            }
        }
    }
}

void TrainWindow::find_W_train()
{
    std::vector<int> startRow, endRow;
    int smallWeekDay = -1, bigWeekDay = -1;
    for (int intervalIndex = 0; intervalIndex < intervalSize_; intervalIndex += 2)
    {
        for (int dateRow = TestWindow::interval_[intervalIndex] + tableStartRow_, startRowWeekCnt = -1; dateRow > 0;
             dateRow--)
        {
            smallWeekDay = cal_weekday(company_.date_[dateRow - 1]);
            bigWeekDay = cal_weekday(company_.date_[dateRow]);
            if (check_week(smallWeekDay, bigWeekDay, dateRow - 1, dateRow))
            {
                startRowWeekCnt++;
                if (startRowWeekCnt == trainLength_)
                {
                    startRow.emplace_back(dateRow);
                    break;
                }
            }
        }
        for (int dateRow = TestWindow::interval_[intervalIndex] + tableStartRow_; dateRow > 0; dateRow--)
        {
            smallWeekDay = cal_weekday(company_.date_[dateRow]);
            bigWeekDay = cal_weekday(company_.date_[dateRow + 1]);
            if (check_week(smallWeekDay, bigWeekDay, dateRow, dateRow + 1))
            {
                endRow.emplace_back(dateRow);
                break;
            }
        }
    }
    check_startRowSize_endRowSize(static_cast<int>(startRow.size()), static_cast<int>(endRow.size()));
    interval_ = save_startRow_EndRow(startRow, endRow);
}

void TrainWindow::find_D_train()
{
    std::vector<int> startRow, endRow;
    for (int intervalIndex = 0; intervalIndex < intervalSize_; intervalIndex += 2)
    {
        startRow.emplace_back(TestWindow::interval_[intervalIndex] - trainLength_ + tableStartRow_);
        endRow.emplace_back(TestWindow::interval_[intervalIndex] - 1 + tableStartRow_);
    }
    check_startRowSize_endRowSize(static_cast<int>(startRow.size()), static_cast<int>(endRow.size()));
    interval_ = save_startRow_EndRow(startRow, endRow);
}

void TrainWindow::print_train()
{
    std::cout << "train window: " << windowName_ << "=" << std::get<0>(windowComponent_) << std::endl;
    for (auto it = interval_.begin(); it != interval_.end(); it++)
    {
        std::cout << company_.date_[*it + tableStartRow_] << "~" << company_.date_[*(++it) + tableStartRow_]
                  << std::endl;
    }
    std::cout << "==========" << std::endl;
}
