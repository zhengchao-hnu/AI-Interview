cmake_minimum_required(VERSION 3.20)

project(AIInterview VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(AI_INTERVIEW_BUILD_TESTS "Build AI interview unit tests" ON)

add_subdirectory(src)

if(AI_INTERVIEW_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
