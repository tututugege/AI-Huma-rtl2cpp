# Agent guide (skeleton v3): model one AI-Huma unit in C++ (whole chip, 64 model types)

You own one **unit type** of the AI-Huma out-of-order RISC-V core (hand-written SystemVerilog). Write its C++ model so that it matches the RTL
**on every output, every cycle**. Other agents write the other units; all models are then composed into one simulator
of the tile, which must match the RTL exactly. The models must also be fast: the composed simulator is the product.

Working directory: the workspace root (all paths below are relative to it). The shell is zsh: put multi-word values in
bash scripts or quote them. Write scratch files under `scratch/`, never /tmp.

## Inputs

- `<Name>.h` — your model's skeleton (generated; edit only between `// >>>` and `// <<<` markers).
- `gen/<Name>_ports.h` — the port structs (generated, do not edit). `gen/<Name>_deps.txt` — for every output, its phase
  and the inputs it depends on in the same cycle (or "(state only)").
- RTL: `rtl/`. `rtl_files.json` lists your unit's files (packages first). Hand-written SystemVerilog with packages
  (`ttg_cfg_pkg.sv`: the core configuration; the other `*_pkg.sv`: types and functions) and packed structs.
  `SYNTHESIS` is defined: read the `ifdef SYNTHESIS` branches. Registers start at 0, SRAM contents too; after
  reset the RTL clears its SRAMs itself (a reset sweep of a few thousand cycles before `init_done`), so model that sweep
  like any other behavior. `units_info.json` has your unit's instance path(s) in the chip and, for a parameterized
  instance, its elaborated `params` (e.g. the issue queues `isu_iq_q0`..`isu_iq_q5` are one SV module `isu_iq` with
  different SIZE / NP / QID / ...; the FP pipes `fp_pipe_unit_i2f/_fma/_fmisc` differ in LAT / MODE): model YOUR
  parameter values, not the module defaults.
- Ports: a port of the SV module is a field of the same name. An unpacked port `x [N]` (or `x [A][B]`) of element type T
  is ONE field of N*$bits(T) bits with element 0 in the MOST significant bits (row-major: x[0][0] highest, x[A-1][B-1]
  in the lowest $bits(T) bits). In a packed struct the FIRST declared field is the most significant.
- A **subtree** unit (`<Type>`) is the RTL module `<Type>` with everything below it.
  Its outputs that are plain wires from one input are not yours either (the composer wires them; they are not in Out).
- A **glue** unit (`<Type>_glue`) is the RTL module `<Type>` with some child instances cut out (the task names them; each
  is a unit of its own). A cut child's output is a glue input and a cut child's input is a glue output, both named
  `<child path>__<port>` (dots of the instance path -> `__`, `[`/`]` -> `_`, e.g. `g_fpu__g_unit_0___g_pipe__u_fp__ready`).
  Every other child instance is part of your unit: model it too. Outputs of the glue that are plain wires from one input
  are not yours (the composer wires them) and are not in your Out struct.
- Floating point: the FP units may call the softfloat functions of `fp_soft.h` (already included): `fp_dpi_res`,
  `fp_dpi_flags`, `fp_dpi_bad`, with the arguments `fp_core.sv` gives its DPI calls (op5 = imm[16:12], f3 = func3,
  f7rs2 = imm[11:0], a/b/c = fsrc1..3, xi = integer source, frm, xlen = 64). The RTL in SYNTHESIS uses its own FPU cores;
  the unit check decides whether softfloat matches them bit for bit (results AND flags) - if not, model what the RTL does.

## The frame: the unit's phase contract

In the composed tile every unit runs its phases once per cycle, interleaved with the other units in a fixed global
order. Your unit's contract is in its skeleton:

```cpp
struct <Name> {
  struct Q { /* REGISTERS */ };  using D = Q;
  struct Tmp { /* PER-CYCLE VALUES */ };                     // reset to {} every cycle before ph_state
  static void ph_state(const Q& q, Tmp& t, Out_S& out);       // outputs that depend on registers only
  static void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out);   // outputs of phase 0
  static void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out);   // ... (your unit's phases)
  static void ph_next(const In& in, const Q& q, const Tmp& t, D& d);  // next state, all inputs
};
```

- Each cycle: `t = {}`, `ph_state`, `ph_0`, `ph_1`, ... in that order, then `ph_next` (with `d == q` on entry), then
  `q = d`.
- `In_k` holds only the inputs that are ready by phase k. `In_0 ⊂ In_1 ⊂ ... ⊂ In`, so reading an input before it is
  ready does not compile. `Out_k` holds exactly the outputs of phase k: write every one of them, every cycle. An output
  left unwritten holds garbage, and the check fails.
- `Tmp` carries values from a phase to later phases and to `ph_next`. Example: a select computed in ph_0 that ph_1 and
  ph_next reuse. Compute each value once, in the earliest phase that has its inputs.
- **Registers:** small ones as plain fields. **Every array** (queue entries, tables, register files, SRAMs) as
  `llmcpp::DArr<Elem, N>`: read `q.a[i]`, write `d.a.at(i) = v` (or `d.a.at(i).field = v`). Only the entries written are
  copied each cycle. A plain array in Q is copied whole every cycle, and a whole copy of the state does not compile.
- `ph_next`: write only what changes; read the current state from `q`, not `d`.
- Reset is an ordinary input (`in.reset`), handled where the RTL handles it.
- Port types: up to 64 bits an unsigned integer, up to 128 bits `llmcpp::u128`, wider `llmcpp::BV<W>`
  (`llmcpp3_rt.h`). **Width rule:** an output never holds bits above its port width (checked every cycle).
- Helpers: static functions in the HELPERS region (take `const In_k&` for the phase they serve), or lambdas inside a
  phase. Constant tables: `static constexpr`.

## Exactness

Every output is compared on every cycle, including payloads whose valid is low. Model what the RTL does even with
stale or don't-care values: other units read them. Leave the care region empty.

## How to write it

- Write behavior, not a translation. No generators or scripts that convert RTL to C++; no line-by-line transcription.
  Understand what the module does and write that: per-entry flags as bitmasks, loops over entries, skip idle work.
  Drop state that reaches no output. Exactness is judged only at the ports.
- Keep it fast: no heap allocation, no std::vector/map, no whole-array work every cycle when a bitmask or an index does.
- Forbidden: casts, static/global/mutable variables (state lives in Q only; instances of one type must not share
  state), includes, I/O. `scripts/lint3.py` checks this.

### Two writing rules for queues and tables (measured on this tile)
Two models of the same RTL (an 8-slot issue queue) differed 4x in speed. The fast one did both of these:
- **A. Valid as a bitmask, iterate set bits.** Keep per-entry valid (and other per-entry flags you test often) as one
  bitmask register in Q, not as a bool inside each entry. Loop only over the entries that need work:
  `for (unsigned p = q.valid & need; p; p &= p - 1) { const int i = __builtin_ctz(p); ... }` — no per-entry work for
  empty entries. Selecting the oldest/first entry is a bit operation on the mask, not a scan.
- **B. No whole-entry temporaries in per-entry code.** Read entries by const reference (`const auto& e = q.a[i];`),
  never copy an entry or build a full entry struct per entry per cycle (a struct with `{}` member initializers is
  zeroed every time it is declared). Write only the fields that change: `d.a.at(i).field = v;` (moving an entry to
  another slot is the one place a whole-entry copy is needed).

## Tools and checks

- `python3 scripts/fill_region3.py <Name> registers|tmp|helpers|state|ph0|ph1|...|next <file>` — replace one region
  with a file's contents. Write long regions in a few pieces.
- `bash check.sh <Name> [TESTS] [MAX_CYCLES]` — the unit check. It replays your unit's recorded inputs and compares your
  outputs, cycle by cycle, against the RTL on 6 programs (crc32, fd-matmul, dhrystone, itt-dispatch, timer-mmio,
  coremark; at most 60k cycles each), for every instance of your type. It prints the first mismatches (cycle, port, RTL
  value, your value). For fast iterations use `bash check_fast.sh <Name> crc32` or a cycle limit. The final check is the
  full run.
  The recorded inputs of a cycle are the final values. Your phases see them as the composed tile will, phase by phase.
- `python3 scripts/rtl_skel3.py units_io.json deps.json . --check <Name>` — the frame is unchanged.
- `python3 scripts/lint3.py <Name>` — the rules above.
- `python3 scripts/viewcheck3.py <Name>` — the model compiles as the tile builds it: there, inputs are not copied;
  each `In_k` is a view whose members are references to the producers' outputs. Read inputs only as `in.<field>`
  (no pointers to members, no copying `in` as a value, no sizeof/address of it).
