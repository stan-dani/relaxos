#!/bin/sh
# Builds and runs the unit tests on this computer.
set -e
cd "$(dirname "$0")"
mkdir -p build
${CXX:-c++} -std=c++17 -DRELAX_HOST -Wall -Wextra -o build/test_refresh_manager \
    test/test_refresh_manager.cpp src/os/refresh_manager.cpp
./build/test_refresh_manager
