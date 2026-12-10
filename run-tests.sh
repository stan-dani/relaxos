#!/bin/sh
# Builds and runs the unit tests on this computer.
set -e
cd "$(dirname "$0")"
mkdir -p build
CXXFLAGS="-std=c++17 -DRELAX_HOST -Wall -Wextra"
${CXX:-c++} $CXXFLAGS -o build/test_refresh_manager test/test_refresh_manager.cpp src/os/refresh_manager.cpp
${CXX:-c++} $CXXFLAGS -o build/test_input test/test_input.cpp src/os/input.cpp
${CXX:-c++} $CXXFLAGS -o build/test_ics test/test_ics.cpp src/core/ics.cpp
./build/test_refresh_manager
./build/test_input
./build/test_ics
