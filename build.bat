@echo off
REM Builds all Assignment 2 C++ executables on Windows (requires MinGW-w64 g++ on PATH)
if not exist build mkdir build

set COMMON_SRCS=src\dataset_generator.cpp src\comparison_sorts.cpp src\linear_sorts.cpp
set FLAGS=-O2 -Wall -Wextra -std=c++17 -Iinclude

g++ %FLAGS% -o build\test_step1.exe src\test_step1.cpp src\dataset_generator.cpp || exit /b 1
g++ %FLAGS% -o build\test_correctness.exe src\test_correctness.cpp %COMMON_SRCS% || exit /b 1
g++ %FLAGS% -o build\demo_samples.exe src\demo_samples.cpp %COMMON_SRCS% || exit /b 1
g++ %FLAGS% -o build\benchmark.exe src\benchmark.cpp %COMMON_SRCS% || exit /b 1

echo Build OK: build\test_step1.exe, build\test_correctness.exe, build\demo_samples.exe, build\benchmark.exe
