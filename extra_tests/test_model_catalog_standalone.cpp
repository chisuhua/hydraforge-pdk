// extra_tests/test_model_catalog_standalone.cpp
// 功能描述：本仓自有测试 —— 守卫**已发布**的 contract 头 `agenticdsl/contract/model_catalog.h`：
//          内置虚拟模型表合法（无 id 冲突 / 无空候选）、thinking level 映射的四态可区分。
//          属 hydraforge-pdk，sync 不会覆盖。
// 最后修改日期：2026-12-05

#include "catch_amalgamated.hpp"

#include "agenticdsl/contract/model_catalog.h"

using namespace agenticdsl;

TEST_CASE("builtin virtual models are valid (no id clash, no empty candidates)",
          "[pdk][standalone][model_catalog]") {
  const auto& catalog = builtin_virtual_models();
  REQUIRE_FALSE(catalog.entries.empty());

  // 查重守卫必须对内置表**自身**跑一遍（虚拟 id 不得撞物理 id，也不得互相撞）。
  const auto issues = validate_virtual_models(catalog);
  std::string joined;
  for (const auto& i : issues) joined += i.id + ": " + i.message + "; ";
  INFO(joined);
  REQUIRE(issues.empty());

  for (const auto& m : catalog.entries) {
    REQUIRE_FALSE(m.id.empty());
    REQUIRE_FALSE(m.candidates.empty());
    // 虚拟 id 不得与物理目录里的 id 同名，也不得撞另一个虚拟条目的候选。
    REQUIRE_FALSE(is_builtin_physical_id(m.id));
    REQUIRE(catalog.find(m.id) != nullptr);
  }
}

TEST_CASE("thinking level mapping keeps the four states distinguishable",
          "[pdk][standalone][model_catalog]") {
  const auto supported = thinking_request_fields("openai", ThinkingLevel::high);
  REQUIRE(supported.state == ThinkingFields::State::kSupported);
  REQUIRE(supported.key == "reasoning_effort");
  REQUIRE(supported.value == "high");

  // off ⇒ 不下发（kNotRequested），既不告警也不失败
  const auto not_requested = thinking_request_fields("openai", ThinkingLevel::off);
  REQUIRE(not_requested.state == ThinkingFields::State::kNotRequested);

  // 已知 provider 但本仓无映射 ⇒ kUnsupported（≠ unknown）
  const auto unsupported = thinking_request_fields("anthropic", ThinkingLevel::high);
  REQUIRE(unsupported.state == ThinkingFields::State::kUnsupported);

  // provider 名不在映射表内 ⇒ kUnknownProvider（告警要点名 provider）
  const auto unknown = thinking_request_fields("no-such-provider", ThinkingLevel::high);
  REQUIRE(unknown.state == ThinkingFields::State::kUnknownProvider);
}
