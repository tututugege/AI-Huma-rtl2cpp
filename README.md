# AI-Huma-rtl2cpp：由 RTL 生成的周期精确 C++ 模型

AI-Huma（rv64gc 乱序核 + SoC，`AI-Huma-rtl` 分支 `rtl/fe-2ahead`，387d7e1）的 C++ 芯片模型。

- **从 RTL 生成。** 先把 RTL 静态切成 74 个单元（64 种类型）并导出它们之间的时序契约；再由 LLM agent 依据各单元的 RTL 逐个写出 C++ 模型，人工没有改过模型代码。
- **周期精确。** 每个单元的每个输出、每个周期都与 RTL 一致；拼成整芯片后，在 75 个门禁程序上的周期数与 RTL 完全相同。
- **快。** coremark 每秒约 28 万周期，比 Verilator 快约 38 倍；Linux 一次启动到登录提示。
- **可读。** 端口按 SV 的结构体字段名访问，常量和枚举沿用 SV 的名字，每个阶段都注明对应的 RTL 文件。

## 结果

| 项目 | 数值 |
|---|---|
| 切分 | 74 个单元，64 种模型类型（55 个整子树单元，19 个胶合单元） |
| 生成 | 62 个任务，8 路并行，21 分钟；单元检查第一次就通过 60/62 |
| 门禁 | 75/75 个程序，周期数与 RTL 完全一致（`results/gate_75_pgolto.txt`） |
| coremark（28.6 万周期） | C++ 1.04 s，约 28 万周期/秒；Verilator 39.6 s，约 7.3 千周期/秒 |
| Linux（OpenSBI + Linux + busybox） | 第一次就到 `login:`；1.6 亿周期用时 531 s，约 30 万周期/秒（`results/linux_boot.txt`） |
| 模型代码 | 手写部分 14,930 行，另有注释 1,673 行；对应的 RTL 约 4.2 万行 |

关于 60/62：另外两个单元（`alu`、`exu_ctrl`）报的不匹配全部出在 dump 的最后一个周期。原因是录制中途被打断，最后一行被截断了；修正 dump 之后两者都通过，模型本身没有改。

编译选项的影响（coremark，三轮交替计时取最小值）：

| 编译选项 | 耗时 |
|---|---|
| -O3 | 1.42 s |
| + LTO | 1.27 s |
| + PGO | 1.11 s |
| + PGO + LTO | 1.04 s |

PGO 用 coremark 以外的 74 个门禁程序训练，所以 coremark 的结果不是在训练集上测出来的。

## 方法

```
RTL (SV) ──► 网表 ──► 切分 ──► 契约 ──► 每单元的骨架和接口 ──► LLM agent（每单元一个） ──► 独立检查 ──► 零拷贝拼接 ──► 原 testbench
              │                          ▲                                   ▲                                          │
              └──► 完整 RTL 仿真 ──► 单元边界 dump ─────────────────────────┘                                    门禁：周期 = RTL
```

1. **网表与时钟。** 用 yosys-slang 生成层次化网表（`SYNTHESIS`）。
   - 检查"单时钟、同步复位"。
   - `soc_top` 的 `clk_cpu` 在包装层绑到 `clk`。两者在这个配置下分频比是 1。
2. **静态切分。** 按 RTL 源码行数切：
   - 不超过 2,500 行的子树整体作为一个单元，其余的拆成"胶合单元 + 被切出的子实例"。
   - 同一个 SV 模块，如果不同实例的参数不同，就拆成不同的模型类型，例如 6 个发射队列 `isu_iq_q0..q5`、3 种 FP 流水线。每个实例的参数从 Verilator 展开后的结果中读出。
   - 切分是确定的：同一份 RTL 每次得到同样的单元，所以 LLM 每次生成面对的问题完全相同。
3. **时序契约。** 对网表做组合依赖分析：
   - 每个单元的组合逻辑分成若干阶段；
   - 确定单元间的求值顺序；
   - 每个输出属于哪个阶段、依赖哪些输入，都写进 `units_io.json` 和 `deps.json`。
4. **单元边界 dump。** 在完整 RTL 上一次仿真，用 VPI 录下全部 73 个单元实例的 4,660 个端口，转换成单元检查的格式。
   - 这和"把拆开的单元拼起来回放"得到的 dump 逐字节相同（crc32 上做过比对）。
   - 拆开的单元拼装体仍保留着，作为契约的自检：6 个程序回放，0 不匹配。
5. **骨架与接口。** 每种类型生成：
   - 固定框架：`Model::ph_state / ph_k / ph_next / seq`，输入输出结构体；
   - 按 SV 类型生成的端口接口 `gen/<T>_views.h`：结构体字段、数组元素的命名访问函数，以及 SV 的常量和枚举。
   
   agent 只能在 `// >>> … <<<` 区域里写代码。
6. **LLM agent。** 每种类型一个 agent，运行在沙箱里：只能读自己的工作区、该单元的 RTL 文件和 dump。
   - 规则写在 `docs/AGENT_GUIDE.md`：精确第一，速度规则 A/B，可读性规则 R1–R4。
   - agent 结束后由外部独立检查：单元逐周期比对、框架检查、lint、接口检查。
   - 不通过的给一轮修正机会。
7. **拼接。** 按契约的顺序把 64 种模型拼成整芯片 `tile_view.h`。
   - 零拷贝：单元直接读其他单元的输出，没有端口拷贝。
   - 外面套一层 `Vsoc_top` 外壳，替换 AI-Huma-rtl 原 testbench 里的 Verilator 模型。DDR（DRAMsim3）、外设、半主机都还是原来的。
8. **门禁。** 用 RTL 自己的周期数作参考，75 个程序必须逐周期一致。最后用 PGO + LTO 编译。

## 目录

| 路径 | 内容 |
|---|---|
| `model/` | 64 个单元模型（`<T>.h`）、生成的框架与端口接口（`gen/`）、运行时头文件、契约（`units_io.json`、`deps.json`），以及单元检查脚本（`check_fast.sh`、`check.sh`、`speed.sh`、`scripts/`） |
| `chip/` | 拼好的整芯片 `tile_view.h`、`Vsoc_top.h` 外壳、PGO profile、`build.sh` |
| `flow/` | 从 RTL 重新生成的全部工具，驱动脚本是 `flow.sh`；`flow/agent/` 是 agent 调度和沙箱 |
| `patches/` | 对 AI-Huma-rtl testbench 的补丁：模型构建开关 `R2M_MODEL`、芯片 I/O 录制、单元 VPI 录制 |
| `docs/AGENT_GUIDE.md` | 给 agent 的规则 |
| `results/` | 门禁结果、门禁程序与参考周期、Linux 启动日志、agent 运行记录 |

## 使用

### 编译并运行 C++ 芯片

需要：

- AI-Huma-rtl 检出到 `rtl/fe-2ahead`（387d7e1），并打好补丁：
  ```bash
  git -C <AI-Huma-rtl> apply <本仓库>/patches/ai-huma-rtl-tb.patch
  ```
- AI-Huma 主仓库，提供 trace-model 里的 DRAMsim3；
- Verilator 5.x、clang。

编译：

```bash
RTL=<AI-Huma-rtl> AI_HUMA_ROOT=<AI-Huma> bash chip/build.sh out
```

第一次会先用 `SYNTHESIS` 编一次 RTL 参考 testbench，以取得同样的编译选项和库。默认用 PGO + LTO；设 `PGO=0` 改为普通 -O3。

运行：

```bash
out/chip/core_tb <program.bin> <max_cycles>
```

```bash
SOC_TB_SEMIHOST=1 out/chip/core_tb linux64gc.bin 160000000
```

第二条是启动 Linux。

### 检查单个模型

```bash
bash model/check_fast.sh <Type>
```

检查之前先执行一次 `RTL=<AI-Huma-rtl> bash model/build_lib.sh`，构建模型和检查要链接的 softfloat 库。dump 放在 `dump_chip/` 或由 `DUMP=` 指定，可用 `flow.sh dumps` 生成。

### 从 RTL 重新生成

```bash
RTL=... SLANG_SO=... TTG_PROGS=... bash flow/flow.sh <step>
```

按顺序执行：

```text
setup → netlist → partition → contract → units → reftb → dumps → (selfcheck) → ws → agents → chip
```

各步的说明见 `flow/flow.sh` 开头。

agent 需要：

- 一个 OpenAI 兼容的接口：`LLM_API_BASE`、`API_KEY`、`LLM_MODEL`；
- `flow/agent/venv`，里面装好 mini-swe-agent；
- macOS 的 `sandbox-exec`。

## 已知限制

- **SV 不全的接口：** 3 个顶层胶合单元（`chip`、`soc_top`、`core_top`）没有生成端口接口：工具只给了部分 SV 文件，Verilator 展开失败。
- **dump 较短：** 5 个程序的单元 dump 只有约 2.7 万到 2.9 万周期（crc32 是完整的）。
- **VPI 录制慢：** 约 10 ms/周期，是重新生成时最慢的一步。
- **PGO profile 跟代码绑定：** 模型代码一改，就要重新训练，`flow.sh chip` 会重新训练。
