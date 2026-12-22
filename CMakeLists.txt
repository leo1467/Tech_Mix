cmake_minimum_required(VERSION 3.16)
project(TechMix LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_library(tech_mix_lib STATIC
    src/utils/functions.cc
    src/config/ini_parser.cc
    src/config/info.cc
    src/data/company.cc
    src/data/tech_table.cc
    src/data/sliding_window.cc
    src/algo/beta_matrix.cc
    src/algo/train_period.cc
    src/strategy/particle.cc
    src/runner/train.cc
    src/runner/test.cc
    src/runner/run_mode.cc
    src/analysis/arr_analyzer.cc
)

target_include_directories(tech_mix_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(tech_mix_lib PRIVATE -Wall -Wextra -Werror)
target_link_libraries(tech_mix_lib PUBLIC Threads::Threads)

add_executable(tech_mix src/main.cc)
target_compile_options(tech_mix PRIVATE -Wall -Wextra -Werror)
target_link_libraries(tech_mix PRIVATE tech_mix_lib)

enable_testing()
add_executable(tech_mix_tests tests/test_main.cc)
target_compile_options(tech_mix_tests PRIVATE -Wall -Wextra -Werror)
target_link_libraries(tech_mix_tests PRIVATE tech_mix_lib)
add_test(NAME TechMixUnitTests COMMAND tech_mix_tests)
