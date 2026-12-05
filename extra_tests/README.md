# extra_tests/ — 本仓自有的测试

- 只属于 **hydraforge-pdk**（不在 HydraForge monorepo 里），**同步不会覆盖**。
- `test_*.cpp` 会被根 `CMakeLists.txt` 自动发现：各自链接 `tests/catch_amalgamated.cpp`
  （它已提供 `main`）、注册进 CTest，并在 `scripts/sync-pdk.sh` 的验证步骤里被执行。
- 依赖：只能 include `include/hydraforge/pdk/**` + `include/agenticdsl/contract/**`
  + `external/nlohmann_json/**`（不得引用 monorepo 的 `core/`、`src/`）。

```bash
cmake -S . -B build && cmake --build build -j
ctest --test-dir build --output-on-failure
```
