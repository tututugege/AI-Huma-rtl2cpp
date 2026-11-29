#!/bin/bash
# build_model_tb.sh OUT: core_tb with the composed GPT model chip instead of the Verilated soc_top (-DR2M_MODEL), same
# platform (SimDDR + DRAMsim3, PhysMemory, peripherals, softfloat) and flags as build_v2syn. -> OUT/core_tb
cd "$(dirname "$0")/.."; H=$PWD; O=$1; mkdir -p $O; export PATH="${VERILATOR_DIR:+$VERILATOR_DIR:}$PATH"
VL=$(verilator --getenv VERILATOR_ROOT)/include
MK=${MK:-build_syn/obj/Vsoc_top.mk}
CF=$(awk '/^VM_USER_CFLAGS/{f=1;next} f&&/^$/{exit} f' $MK | tr -d '\\' | tr '\n' ' ')
LD=$(awk '/^VM_USER_LDLIBS/{f=1;next} f&&/^$/{exit} f' $MK | tr -d '\\' | tr '\n' ' ')
CF=${CF/-O2/-O3 -march=native}
cd $O && clang++ $CF ${XF:-} -std=c++20 -DR2M_MODEL -I${TOP_DIR:-$H/chip/modeltop_v} -I${TILE_DIR:-$H/chip/view} -I${WSI:-$H/wsc} -I$VL -I$VL/vltstd \
  ${RTL:-$H/rtl}/tb/core/core_tb.cpp ${RTL:-$H/rtl}/tb/fp_dpi/fp_dpi.cpp $VL/verilated.cpp $VL/verilated_threads.cpp $LD ${XLF:-} -o core_tb 2> build.log
echo "build=$?"; grep -m12 'error:' build.log | cut -c1-200
