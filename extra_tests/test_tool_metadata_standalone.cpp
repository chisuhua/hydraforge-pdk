// extra_tests/test_tool_metadata_standalone.cpp
// 功能描述：本仓自有测试 —— DECLARE_TOOL 的**元数据**形态（category / approval / domain）
//          与 SafeExec 的链式配置。属于 hydraforge-pdk，sync 不会覆盖。
// 最后修改日期：2026-12-05

#include "catch_amalgamated.hpp"

#include "hydraforge/pdk/pdk.h"  // 版本宏定义在这里；tool_macros/safe_exec 由它一并引入

#include <chrono>
#include <stdexcept>
#include <string>

using namespace hydraforge::pdk;

DECLARE_TOOL(meta_write_tool, "写入示例", WriteFile, "always",
  return __pdk_args;
)

DECLARE_TOOL(meta_yolo_tool, "无需审批示例", Execute, "yolo",
  throw std::runtime_error("boom");
)

TEST_CASE("DECLARE_TOOL carries security metadata (standalone)",
          "[pdk][standalone][metadata]") {
  REQUIRE(tool_spec_meta_write_tool.name == "meta_write_tool");
  // 宏把 name/description 一起写进 ToolMetadata（domain 固定 "plugin"）。
  REQUIRE(tool_spec_meta_write_tool.metadata.name == "meta_write_tool");
  REQUIRE(tool_spec_meta_write_tool.metadata.description == "写入示例");
  REQUIRE(tool_spec_meta_write_tool.metadata.domain == "plugin");
  REQUIRE(tool_spec_meta_write_tool.metadata.category ==
          ::agenticdsl::ToolCategory::WriteFile);

  // approval 策略字符串是**有语义**的（make_approval 映射到真实结构）：
  //   always ⇒ plan/agent/yolo 全审且 force_approval_always；yolo ⇒ 仅 yolo 审、不 force。
  REQUIRE(tool_spec_meta_write_tool.metadata.approval.requires_approval_in_plan);
  REQUIRE(tool_spec_meta_write_tool.metadata.approval.requires_approval_in_agent);
  REQUIRE(tool_spec_meta_write_tool.metadata.approval.force_approval_always);
  REQUIRE_FALSE(tool_spec_meta_yolo_tool.metadata.approval.requires_approval_in_plan);
  REQUIRE_FALSE(tool_spec_meta_yolo_tool.metadata.approval.requires_approval_in_agent);
  REQUIRE(tool_spec_meta_yolo_tool.metadata.approval.requires_approval_in_yolo);
  REQUIRE_FALSE(tool_spec_meta_yolo_tool.metadata.approval.force_approval_always);
}

TEST_CASE("DECLARE_TOOL handler errors become JSON, not exceptions (standalone)",
          "[pdk][standalone][metadata]") {
  const auto out = tool_handler_meta_yolo_tool(nlohmann::json::object());
  REQUIRE(out.contains("error"));
  REQUIRE(out["error"] == "boom");
  // 成功路径把入参原样返回（handler body 是 `return __pdk_args;`）。
  const auto ok = tool_handler_meta_write_tool(nlohmann::json{{"path", "/tmp/x"}});
  REQUIRE(ok["path"] == "/tmp/x");
  REQUIRE_FALSE(ok.contains("error"));
}

TEST_CASE("SafeExec chains configuration without allocating per call (standalone)",
          "[pdk][standalone][safe_exec]") {
  SafeExec exec;
  REQUIRE(&exec.with_layer_profile(1) == &exec);
  REQUIRE(exec.with_timeout(std::chrono::milliseconds(250)).timeout() ==
          std::chrono::milliseconds(250));
  REQUIRE(exec.grace_period() == std::chrono::milliseconds(50));  // 默认 grace

  const int value = exec.run([] { return 7; });
  REQUIRE(value == 7);
}
