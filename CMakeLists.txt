cmake_minimum_required(VERSION 3.20)
project(DA_Max_Flow)

set(CMAKE_CXX_STANDARD 17)

include_directories(code/include)

add_executable(DA_Max_Flow code/src/main.cpp code/src/Parser.cpp code/src/AssignmentSolver.cpp)