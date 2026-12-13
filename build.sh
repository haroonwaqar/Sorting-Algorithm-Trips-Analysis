#!/bin/sh
# Builds all Assignment 2 C++ executables on macOS / Linux
set -e

mkdir -p build

COMMON_SRCS="src/dataset_generator.cpp src/comparison_sorts.cpp src/linear_sorts.cpp"
FLAGS="-O2 -Wall -Wextra -std=c++17 -Iinclude"

g++ $FLAGS -o build/test_step1 src/test_step1.cpp src/dataset_generator.cpp
g++ $FLAGS -o build/test_correctness src/test_correctness.cpp $COMMON_SRCS
g++ $FLAGS -o build/demo_samples src/demo_samples.cpp $COMMON_SRCS
g++ $FLAGS -o build/benchmark src/benchmark.cpp $COMMON_SRCS

echo "Build OK: ./build/test_step1, ./build/test_correctness, ./build/demo_samples, ./build/benchmark"
