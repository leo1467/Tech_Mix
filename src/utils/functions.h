#ifndef TECH_MIX_UTILS_FUNCTIONS_H
#define TECH_MIX_UTILS_FUNCTIONS_H

#include <filesystem>
#include <string>
#include <vector>

std::vector<std::vector<std::string>> read_data(const std::filesystem::path &filePath);
std::vector<std::filesystem::path> get_path(const std::filesystem::path &targetPath);
bool is_double(const std::string &s);
std::string set_precision(double inputDouble, int n = 10);
std::vector<int> find_train_and_test_len(const std::string &window, char &delimiter);
std::vector<std::string> cut_string(const std::string &input, char delimiter = ' ');
void check_startRowSize_endRowSize(int startRowSize, int endRowSize);
std::vector<int> save_startRow_EndRow(const std::vector<int> &startRow, const std::vector<int> &endRow);
int cal_weekday(const std::string &date);
bool is_over_7_days(const std::string &date1, const std::string &date2);
int find_index_of_string_in_vec(const std::vector<std::string> &stringVector, const std::string &targetString);
std::vector<std::string> set_certain_range_of_vec(const std::string &inputString, std::vector<std::string> &targetVector);
std::string remove_zeros_at_end(double n);
std::string get_date(const std::vector<std::string> &date, int startRow, int endRow);
std::vector<int> change_vec_string_to_int(const std::vector<std::string> &aStrategyStrings);

#endif // TECH_MIX_UTILS_FUNCTIONS_H
