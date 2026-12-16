# hydraforge-pdk

**Plugin Development Kit (PDK) for HydraForge** — independent, header-only library for building domain plugins.

> **Status**: 🟡 Partial (v0.1.0, 2026-06-19, Sprint 4 MVP)
> This standalone repo is **auto-synced** from [HydraForge monorepo](https://github.com/chisuhua/HydraForge) via `scripts/sync-pdk.sh` (ADR-0021 §7 Dual-Repo Policy).
> Design: [ADR-0021 PDK Design](https://github.com/chisuhua/HydraForge/blob/main/docs/adr/adr-0021-pdk-design.md)

## Dual-Repo Policy

PDK is developed in the HydraForge monorepo (`include/agenticdsl/pdk/` + `pdk/`) and
periodically synced to this standalone repo for external consumers.

- **Vendored in monorepo** for zero-friction internal dev + tests
- **Published standalone** for downstream consumers via `find_package(hydraforge_pdk)`

See ADR-0021 §7 in HydraForge monorepo for full rationale.

### 本仓自有内容（同步不覆盖）

| 目录 | 内容 | 由谁维护 |
|------|------|----------|
| `tests/` | `test_pdk_macros_standalone.cpp` | **monorepo**（`tests/pdk/`，每次同步覆盖） |
| `extra_tests/` | 本仓额外的 catch 测试（`test_*.cpp` 自动发现 + 注册 CTest） | **本仓**（同步不覆盖） |
| `examples/` | 本仓示例程序（自带 `main`，编译后**会被执行**，须非交互、退出码 0） | **本仓**（同步不覆盖） |

`scripts/sync-pdk.sh` 的验证步骤会：构建全部目标 → 跑 `ctest`（含 `extra_tests/`）→ 逐个执行 `examples/`。
所以「本仓自有内容」也是**每次同步都被验证**的，不会 bit-rot。

## Overview

PDK provides a **standardized development toolkit** for HydraForge domain plugin authors, reducing boilerplate from ~20 lines to ~5 lines per tool:

| Component | Purpose | Status |
|-----------|---------|--------|
| `DECLARE_TOOL` macro | Tool registration scaffold (Schema + permissions + error handling) | ✅ MVP |
| `DEFINE_AGENT` macro | Agent loop template (React MVP; PlanExecute/ForkJoin TODO(ADR-0021)) | ✅ MVP (React) |
| `SafeExec` wrapper | Sandbox execution (timeout + exception; no fork/seccomp) | ✅ MVP |
| `ToolSpec` / `ToolParam` / `ToolPermissions` | Tool metadata structures | ✅ MVP |
| `FakeStateStore` / `StubLLM` / `MockSandbox` | Test doubles | 🔜 Phase 2 |
| `PluginLifecycle` | Plugin init/load/unload/health_check | 🔜 Phase 3 |
| Full SafeExec with fork/cgroups/seccomp | Process-level isolation | 🔜 Phase 3 |
| CMake project generator | `cmake_init()` / `project_template()` | 🔜 Phase 4 |

## Quick Start

```cpp
// my_plugin.cpp
#include <hydraforge/pdk/pdk.h>
#include <nlohmann/json.hpp>

using namespace hydraforge::pdk;

// DECLARE_TOOL: 5 lines of domain logic
DECLARE_TOOL(echo_tool, "Echo back input",
  return __pdk_args;
)

// DEFINE_AGENT: React loop MVP (auto-generated agent class)
DEFINE_AGENT(my_agent, AgentLoopType::React);
// Expands to: class my_agentAgent { ... };

// SafeExec: timeout + exception isolation
SafeExec().with_timeout(std::chrono::milliseconds(100))
          .run([] { /* your code */ });
```

## Build

```bash
mkdir build && cd build
cmake .. -DCMAKE_CXX_COMPILER=g++-13
cmake --build .
ctest --output-on-failure
```

**Requirements**: C++20, nlohmann_json (bundled), HydraForge Runtime (for full integration in Phase 2+).

## Design Principles (ADR-0021 P1-P6)

1. **P1**: PDK is **not** part of Runtime — independent repo (this one)
2. **P2**: PDK is **optional** — advanced developers can hand-write
3. **P3**: PDK **statically links** to plugins — Runtime has zero awareness, zero overhead
4. **P4**: PDK wraps only **general development patterns** — no domain logic
5. **P5**: PDK version is **decoupled** from Runtime — independent upgrade path
6. **P6**: PDK provides **test doubles** — plugins can be tested in isolation

## Repository Structure

```
hydraforge-pdk/
├── CMakeLists.txt                 # INTERFACE library (header-only)
├── README.md                      # This file
├── include/
│   ├── hydraforge/pdk/            # standalone 入口头（**改写版**，见下「入口头差异」）
│   │   ├── pdk.h                  # Unified entry
│   │   ├── tool_macros.h          # DECLARE_TOOL
│   │   ├── agent_macros.h         # DEFINE_AGENT（standalone 改写版：stub 化）
│   │   └── safe_exec.h            # SafeExec
│   ├── agenticdsl/
│   │   ├── contract/              # 17 个 contract 头 + bus_event / icommand_registry
│   │   ├── pdk/command_macros.h   # CommandSpec
│   │   └── types/                 # execution_trace / reward_signal
│   ├── common/llm/                # llm_tool / llm_types / llm_config（contract 面的 src/ 依赖）
│   ├── common/policy/             # execution_policy.h
│   ├── core/types/                # tool_result.h（已 header-only 内联）
│   └── tools/                     # schema_generation.h
├── external/
│   └── nlohmann_json/             # Bundled header
└── tests/
    ├── catch_amalgamated.{hpp,cpp}  # Bundled Catch2
    └── test_pdk_macros_standalone.cpp
```

### 入口头差异（**显式化**，2026-12-15）

⚠️ **standalone 的入口头是 monorepo 入口头的子集** —— 两者**不是同一份文件**：

| 头 | monorepo | standalone | 说明 |
|---|---|---|---|
| `pdk.h` | 引用 **4** 个子头（含 `model_router.h`） | 引用 **3** 个子头 | `model_router.h` **不在 contract 面** ⇒ 不发布 ⇒ standalone 入口不含它 |
| `agent_macros.h` | monorepo 原版（含 `agent_loops/*`） | **standalone 改写版**（前向声明 + minimal stubs，由 `sync-pdk.sh` 生成） | monorepo 版依赖 `core/engine.h` 等内部头 ⇒ 不可直接发布 |
| `tool_macros.h` / `safe_exec.h` | 原版 | 原版（逐字复制） | 一致 |

⇒ **消费方按「contract 面（`agenticdsl/contract/**`）」编程**，不要假设 `pdk.h` 拉进来的东西
在两个仓里等价；需要 `model_router.h` 等 monorepo 专属面 ⇒ 用 monorepo 的 vendored PDK。
（2026-12-16：`model_router` 插件走 **SDK 发布路径** —— `cmake --install` 装到 `<prefix>/lib/pdk/model_router/`，随 `find_package(hydraforge)` 消费；独立仓不发布它）

### 已发布面的自洽性（守卫）

- `agenticdsl/contract/**` 的 **17 个头**在「只给安装树 include」的条件下**逐个可编译**
  （`scripts/verify_pdk_contract_face.sh`，ctest `housekeeping_pdk_contract_face`）。
- 发布面与独立仓实际内容**双向一致**（ctest `housekeeping_pdk_closure`：
  `tools/check_pdk_closure.py` ⇒ J1 发布面纯净化 + J2 双向闭包）。

## Migration from Monorepo

The monorepo `HydraForge` (https://github.com/chisuhua/HydraForge) also vendors PDK at `include/agenticdsl/pdk/` and `pdk/`. The two paths are **API-compatible for the contract face** — switching to standalone is a CMake change only
(⚠️ 入口头的差异见上「入口头差异」):

**Monorepo** (vendored PDK):
```cmake
add_subdirectory(pdk)
target_link_libraries(my_plugin PRIVATE hydraforge_pdk)
```

**Standalone** (this repo):
```cmake
find_package(hydraforge_pdk 0.1 REQUIRED)
target_link_libraries(my_plugin PRIVATE hydraforge::pdk)
```

## Test Status

- **4/4** standalone test cases pass (31 assertions)
- Covers: DECLARE_TOOL expansion, SafeExec timeout, SafeExec exception, Runtime decoupling
- CI integration: pending (Phase 2)

## Related ADRs (in HydraForge monorepo)

- [ADR-0021 PDK Design](https://github.com/chisuhua/HydraForge/blob/main/docs/adr/adr-0021-pdk-design.md)
- [ADR-0022 Plugin Loading](https://github.com/chisuhua/HydraForge/blob/main/docs/adr/adr-0022-plugin-loading.md)
- [ADR-0019 IInteractionBus](https://github.com/chisuhua/HydraForge/blob/main/docs/adr/adr-0019-iinteraction-bus-mvp.md)
- [ADR-0020 Thread Model Isolation](https://github.com/chisuhua/HydraForge/blob/main/docs/adr/adr-0020-thread-model-isolation.md)

## License

TBD (per HydraForge project license)
