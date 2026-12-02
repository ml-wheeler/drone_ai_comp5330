#!/bin/sh
set -e

echo "Configuring project"
cmake -S . -B build
echo "Building project"
cmake --build build
echo "Running project"
cmake --build build --target run