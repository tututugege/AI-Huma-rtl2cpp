#!/bin/bash
# build the unit check of one model: build_check.sh NAME -> bin/check_NAME (errors in bin/NAME.err)
cd "$(dirname "$0")"; mkdir -p bin
clang++ -std=c++20 -O2 -I. -DMODEL=$1 -include $1.h unitcheck.cpp -o bin/check_$1 lib/fp_soft.o lib/softfloat.a 2> bin/$1.err || { echo "BUILD FAILED $1"; exit 1; }
