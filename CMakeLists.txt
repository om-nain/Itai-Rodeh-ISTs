cmake_minimum_required(VERSION 3.15)
project(itai_rodeh_eist CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(ir_core
    src/graph.cpp
    src/st_numbering.cpp
    src/eist.cpp
)
target_include_directories(ir_core PUBLIC include)

add_executable(ir_build app/ir_build.cpp)
target_link_libraries(ir_build PRIVATE ir_core)

add_executable(test_graph tests/test_graph.cpp)
target_link_libraries(test_graph PRIVATE ir_core)

add_executable(test_st_numbering tests/test_st_numbering.cpp)
target_link_libraries(test_st_numbering PRIVATE ir_core)


add_executable(test_eist tests/test_eist.cpp)
target_link_libraries(test_eist PRIVATE ir_core)

add_executable(test_eist_2ec tests/test_eist_2ec.cpp)
target_link_libraries(test_eist_2ec PRIVATE ir_core)

add_executable(ir_verify app/ir_verify.cpp)
target_link_libraries(ir_verify PRIVATE ir_core)
