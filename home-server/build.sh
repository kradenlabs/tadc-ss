#!/bin/sh
set -eu
cd "$(dirname "$0")"
g++ -std=c++17 -O3 -Wall -s ../world.cpp -o tadc-world
