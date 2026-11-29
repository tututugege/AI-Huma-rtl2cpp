// The FP arithmetic the RTL's simulation build uses (tb/fp_dpi/fp_dpi.cpp, Berkeley softfloat), callable from models.
// Arguments as fp_core.sv passes them: op5 = imm[16:12], f3 = func3 (rm), f7rs2 = imm[11:0], a/b/c = fsrc1..3 (NaN-boxed
// 64-bit), xi = integer source, frm = the CSR rounding mode, xlen = 64. res = result, flags = fflags (5 bits), bad = illegal.
#pragma once
#include <cstdint>
extern "C" {
uint64_t fp_dpi_res(uint32_t op5, uint32_t f3, uint32_t f7rs2, uint64_t a, uint64_t b, uint64_t c, uint64_t xi, uint32_t frm, uint32_t xlen);
uint32_t fp_dpi_flags(uint32_t op5, uint32_t f3, uint32_t f7rs2, uint64_t a, uint64_t b, uint64_t c, uint64_t xi, uint32_t frm, uint32_t xlen);
uint32_t fp_dpi_bad(uint32_t op5, uint32_t f3, uint32_t f7rs2, uint64_t a, uint64_t b, uint64_t c, uint64_t xi, uint32_t frm, uint32_t xlen);
}
