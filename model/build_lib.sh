#!/bin/bash
# build_lib.sh [OUT=lib]: the FP library the models and checks link (2026-11-29): Berkeley softfloat (the function-model build
# of AI-Huma-rtl, scripts/fm_lib.sh) and the RTL testbench's FP glue tb/fp_dpi/fp_dpi.cpp. env RTL: AI-Huma-rtl checkout.
set -e; O=${1:-$(dirname "$0")/lib}; mkdir -p "$O"; : "${RTL:?set RTL to the AI-Huma-rtl checkout}"
FM=$(cd "$RTL" && bash scripts/fm_lib.sh); SF=$FM/lib/softfloat
cp "$SF/softfloat.a" "$O/"; clang++ -std=c++17 -O2 -w -I"$SF/include" -c "$RTL/tb/fp_dpi/fp_dpi.cpp" -o "$O/fp_soft.o"; ls "$O"
