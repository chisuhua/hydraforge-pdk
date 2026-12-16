# hydraforge-pdk — independent repo CMakeLists
# 功能描述: PDK 独立仓库根 CMakeLists (K3 决策, ADR-0021 §2.2)
#          此文件由 scripts/sync-pdk.sh 自动生成, 勿手动编辑
# 设计依据: ADR-0021 + openspec/changes/2026-07-07-pdk-skeleton
# 作者: AgenticDSL Phase 1 Sprint 4 (T4b)

cmake_minimum_required(VERSION 3.20)
project(hydraforge_pdk VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- PDK INTERFACE 库 (header-only) ---
add_library(hydraforge_pdk INTERFACE)
add_library(hydraforge::pdk ALIAS hydraforge_pdk)
# 导出名: 让下游拿到 `hydraforge::pdk`（而不是 hydraforge::hydraforge_pdk）
set_target_properties(hydraforge_pdk PROPERTIES EXPORT_NAME pdk)

target_include_directories(hydraforge_pdk INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_compile_features(hydraforge_pdk INTERFACE cxx_std_23)

# nlohmann_json 依赖 (bundled, 独立仓库版本)
# ⚠️ 必须用 BUILD_INTERFACE 包裹: 裸绝对源码路径在 install(EXPORT) 生成时会被
#    CMake 判为 "prefixed in the source directory" 而 generate 失败。
#    安装面走 install(DIRECTORY ...) 把 nlohmann 放进 <prefix>/include ⇒ INSTALL_INTERFACE:include 已覆盖。
target_include_directories(hydraforge_pdk INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/external/nlohmann_json/single_include>
  $<INSTALL_INTERFACE:include>
)

# --- 测试 (独立仓库验证) ---
option(HYDRAFORGE_PDK_BUILD_TESTS "Build PDK standalone tests" ON)
if(HYDRAFORGE_PDK_BUILD_TESTS)
  enable_testing()

  # Standalone 测试 (不需要 Runtime, 仅测试 PDK 自身契约)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_pdk_macros_standalone.cpp")
    add_executable(test_pdk_macros
      tests/test_pdk_macros_standalone.cpp
      tests/catch_amalgamated.cpp
    )
    target_link_libraries(test_pdk_macros PRIVATE hydraforge_pdk)
    target_include_directories(test_pdk_macros PRIVATE tests)
    target_compile_definitions(test_pdk_macros PRIVATE
      CATCH_CONFIG_ENABLE_ALL_STRINGMAKERS=1
      HYDRAFORGE_PDK_STANDALONE=1
    )
    add_test(NAME test_pdk_macros COMMAND test_pdk_macros)
    message(STATUS "[hydraforge_pdk] test_pdk_macros registered")
  endif()

  # --- 独立仓**自有**的额外测试（extra_tests/，自带 TEST_CASE，只存在于独立仓）---
  # ⚠️ 这两个目录（extra_tests/ examples/）**不在** sync 的清理列表里 ⇒ 同步不会覆盖它们。
  #    改动请直接在独立仓里做（不要放回 monorepo）。
  file(GLOB HYDRAFORGE_PDK_EXTRA_TESTS "${CMAKE_CURRENT_SOURCE_DIR}/extra_tests/test_*.cpp")
  foreach(_pdk_extra ${HYDRAFORGE_PDK_EXTRA_TESTS})
    get_filename_component(_pdk_name ${_pdk_extra} NAME_WE)
    add_executable(${_pdk_name} ${_pdk_extra} tests/catch_amalgamated.cpp)
    target_link_libraries(${_pdk_name} PRIVATE hydraforge_pdk)
    target_include_directories(${_pdk_name} PRIVATE tests extra_tests)
    target_compile_definitions(${_pdk_name} PRIVATE
      CATCH_CONFIG_ENABLE_ALL_STRINGMAKERS=1
      HYDRAFORGE_PDK_STANDALONE=1
    )
    add_test(NAME ${_pdk_name} COMMAND ${_pdk_name})
    message(STATUS "[hydraforge_pdk] extra test registered: ${_pdk_name}")
  endforeach()
endif()

# --- 独立仓**自有**的示例程序（examples/，自带 main，只编译不运行）---
file(GLOB HYDRAFORGE_PDK_EXAMPLES "${CMAKE_CURRENT_SOURCE_DIR}/examples/*.cpp")
foreach(_pdk_example ${HYDRAFORGE_PDK_EXAMPLES})
  get_filename_component(_pdk_name ${_pdk_example} NAME_WE)
  add_executable(${_pdk_name} ${_pdk_example})
  target_link_libraries(${_pdk_name} PRIVATE hydraforge_pdk)
  message(STATUS "[hydraforge_pdk] example registered: ${_pdk_name}")
endforeach()

# --- 安装规则 + find_package 支持 (2026-12-14: 让下游 `find_package(hydraforge_pdk)` 真正可用) ---
include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

set(HYDRAFORGE_PDK_CMAKE_DIR "${CMAKE_INSTALL_LIBDIR}/cmake/hydraforge_pdk")

install(TARGETS hydraforge_pdk EXPORT hydraforge_pdkTargets)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
# bundled nlohmann 随包分发 ⇒ 下游零额外依赖
install(DIRECTORY external/nlohmann_json/single_include/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(EXPORT hydraforge_pdkTargets
        FILE hydraforge_pdkTargets.cmake
        NAMESPACE hydraforge::
        DESTINATION ${HYDRAFORGE_PDK_CMAKE_DIR})

write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/hydraforge_pdkConfigVersion.cmake"
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion)

# Config 本体: PDK 是 header-only + bundled nlohmann ⇒ 无外部依赖, 不需要 find_dependency。
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/hydraforge_pdkConfig.cmake"
"include(CMakeFindDependencyMacro)\n"
"include(\"\${CMAKE_CURRENT_LIST_DIR}/hydraforge_pdkTargets.cmake\")\n"
"set(hydraforge_pdk_VERSION \"${PROJECT_VERSION}\")\n")

install(FILES
  "${CMAKE_CURRENT_BINARY_DIR}/hydraforge_pdkConfig.cmake"
  "${CMAKE_CURRENT_BINARY_DIR}/hydraforge_pdkConfigVersion.cmake"
  DESTINATION ${HYDRAFORGE_PDK_CMAKE_DIR})
