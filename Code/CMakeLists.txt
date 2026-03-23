cmake_minimum_required(VERSION 3.20)
project(DA_Max_Flow)

set(CMAKE_CXX_STANDARD 17)

include_directories(include)

add_executable(DA_Max_Flow src/main.cpp src/Parser.cpp src/AssignmentSolver.cpp)