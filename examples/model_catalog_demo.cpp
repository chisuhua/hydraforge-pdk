// examples/model_catalog_demo.cpp
// 功能描述：展示已发布的模型目录契约（`agenticdsl/contract/model_catalog.h`）：
//          1) 内置虚拟模型（id → 候选物理模型）；2) thinking level → 请求字段的四态映射。
//           属 hydraforge-pdk，sync 不会覆盖；非交互、退出码 0。
// 最后修改日期：2026-12-05

#include "agenticdsl/contract/model_catalog.h"

#include <iostream>
#include <string>

namespace {

const char* state_name(agenticdsl::ThinkingFields::State s) {
  using S = agenticdsl::ThinkingFields::State;
  switch (s) {
    case S::kNotRequested:    return "not-requested";
    case S::kSupported:       return "supported";
    case S::kUnsupported:     return "unsupported";
    case S::kUnknownProvider: return "unknown-provider";
  }
  return "?";
}

}  // namespace

int main() {
  using namespace agenticdsl;

  std::cout << "== virtual models ==\n";
  for (const auto& m : builtin_virtual_models().entries) {
    std::cout << "  " << m.id << " -> ";
    for (std::size_t i = 0; i < m.candidates.size(); ++i) {
      if (i) std::cout << ", ";
      std::cout << m.candidates[i];
    }
    std::cout << "\n";
  }

  const auto issues = validate_virtual_models(builtin_virtual_models());
  std::cout << "== catalog issues: " << issues.size() << " ==\n";
  for (const auto& i : issues) std::cout << "  " << i.id << ": " << i.message << "\n";

  std::cout << "== thinking level -> request fields ==\n";
  const ThinkingLevel levels[] = {ThinkingLevel::off, ThinkingLevel::low,
                                  ThinkingLevel::medium, ThinkingLevel::high};
  for (const char* provider : {"openai", "deepseek", "no-such-provider"}) {
    for (auto lv : levels) {
      const auto f = thinking_request_fields(provider, lv);
      std::cout << "  " << provider << " / " << thinking_level_name(lv) << ": "
                << state_name(f.state) << "\n";
    }
  }
  return 0;
}
