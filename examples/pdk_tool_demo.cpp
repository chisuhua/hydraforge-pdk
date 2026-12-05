// examples/pdk_tool_demo.cpp
// 功能描述：最小可运行的 PDK 使用示例（**只要 PDK 头 + nlohmann/json**，不需要 Runtime）：
//          1) DECLARE_TOOL 声明一个工具；2) 直接调用其 handler；
//          3) 用 SafeExec 跑一段带超时的逻辑。
//           属于 hydraforge-pdk，sync 不会覆盖。
// 最后修改日期：2026-12-05

#include "hydraforge/pdk/pdk.h"  // 版本宏 + tool_macros/safe_exec 都在这里统一入口

#include <chrono>
#include <iostream>
#include <string>

using namespace hydraforge::pdk;

DECLARE_TOOL(demo_echo, "回显示例", ReadOnly, "yolo",
  return __pdk_args;
)

int main() {
  std::cout << "hydraforge-pdk " << HYDRAFORGE_PDK_VERSION << "\n";

  // 1) 工具元数据（注册时由宿主读取）
  std::cout << "tool: " << tool_spec_demo_echo.name
            << " | category=" << static_cast<int>(tool_spec_demo_echo.metadata.category)
            << " | desc=" << tool_spec_demo_echo.metadata.description << "\n";

  // 2) 直接调用 handler（宿主在 workflow 里做的就是这一步）
  const auto echoed = tool_handler_demo_echo(nlohmann::json{{"msg", "hello"}});
  std::cout << "handler -> " << echoed.dump() << "\n";

  // 3) SafeExec：超时保护（默认 30s，这里收到 1s）
  SafeExec exec;
  const auto n = exec.with_timeout(std::chrono::milliseconds(1000)).run([] {
    return 42;
  });
  std::cout << "safe_exec -> " << n << "\n";
  return 0;
}
