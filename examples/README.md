# examples/ — 本仓自有的示例程序

- 只属于 **hydraforge-pdk**（不在 HydraForge monorepo 里），**同步不会覆盖**。
- `*.cpp` 会被根 `CMakeLists.txt` 自动发现并**构建**（各自带 `main`，不参与 CTest）。
- ⚠️ 它们还会被 `scripts/sync-pdk.sh` 的验证步骤**执行**（每个带 60s 超时）⇒
  必须**非交互、退出码 0**（打印点东西没问题，输出会进 sync 日志）。
- 依赖：只能 include `include/hydraforge/pdk/**` + `include/agenticdsl/contract/**`
  + `external/nlohmann_json/**`。

```bash
cmake -S . -B build && cmake --build build -j
./build/pdk_tool_demo      # 或你新加的示例
```
