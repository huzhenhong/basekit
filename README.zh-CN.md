# basekit / app_project 最终说明

## 1. 总览

当前工作区实现了一套基于 Conan 2.x 的三层 C++ 工程架构：

```text
app_project
  -> basekit
    -> 由 Conan 管理的第三方依赖
```

工程组成：

- `basekit`：可复用、可发布的 SDK 型基础库，按组件拆分，通过 Conan 打包。
- `/workspace/app_project`：业务侧消费工程，作为版本真源，只通过 Conan 消费 `basekit`。

技术选型：

- CMake >= 3.23
- Conan 2.x
- C++17
- 默认构建共享库

## 2. 架构规则

当前工程满足以下规则：

- `app_project` 业务代码不直接包含或链接第三方库。
- `app_project` 只使用 `find_package(basekit REQUIRED CONFIG)`。
- `basekit` 负责第三方库接入与抽象封装。
- `basekit` 对第三方依赖使用版本范围。
- `app_project` 使用 Conan override 锁定精确版本。
- `basekit` 同时支持 package 消费模式和 editable 开发模式。

## 3. basekit 结构

当前目录：

```text
/workspace/basekit
├── CMakeLists.txt
├── conanfile.py
├── cmake/
│   └── basekitConfig.cmake.in
├── include/basekit/
│   ├── core/version.h
│   ├── log/logger.h
│   ├── xlog/xlog.h
│   └── config/config_store.h
├── examples/
├── tests/
├── src/
│   ├── core/
│   ├── log/
│   ├── xlog/
│   └── config/
└── test_package/
```

组件划分：

- `basekit::core`
  - 基础能力与稳定公共定义
  - 当前导出 `version_string()`
- `basekit::log`
  - Quill 日志封装层
  - public header 不暴露 Quill / fmt
- `basekit::xlog`
  - 超低延迟异步日志（吸收自自研 xlog 项目，fmtlog 的重构设计）
  - 调用线程只做参数二进制编码并写入每线程无锁队列，后台线程解码并延迟格式化
  - 宏 API（`BK_XLOG_INFO` 等），支持编译期级别裁剪、调用点唯一（ONCE）与限频（LIMIT）变体
  - public header 通过 `basekit/ext/bk_fmt.h` 使用 fmt 格式串（fmt 是官方透传依赖）
  - 仅支持 x86/x64（时间戳依赖 `rdtsc`）
- `basekit::config`
  - `toml++` / `nlohmann_json` 配置封装层
  - public header 只暴露 `ConfigStore`
- `basekit::fmt`
  - `fmt` 的透传接口 target
- `basekit::cli11`
  - `CLI11` 的透传接口 target
- `basekit::tracy`
  - Tracy 埋点能力的透传接口 target

透传分层结构：

- 官方入口头位于 `include/basekit/ext/`
  - `basekit/ext/bk_cli11.h`
  - `basekit/ext/bk_fmt.h`
  - `basekit/ext/bk_tracy.h`
- 源码树和普通安装树优先依赖导出的 CMake `INTERFACE proxy`
  - `basekit::cli11`
  - `basekit::fmt`
  - `basekit::tracy`
- Conan package 消费态继续保留 `basekitExtras.cmake` 作为这些纯透传 target 的兜底桥接层

package 形态下的透传 target：

- `basekit::fmt`
- `basekit::cli11`
- `basekit::tracy`

这三个 target 不再按普通 Conan library component 导出，而是通过安装到 SDK 内的 `basekitExtras.cmake` 做桥接。这样做的目的，是让 package 消费态下的纯 INTERFACE 第三方别名 target 也能稳定工作。

推荐使用规则：

- consumer 代码优先包含 `#include <basekit/ext/bk_*.h>`，不要直接包含第三方透传头
- 本地构建和普通安装树优先使用导出的 `INTERFACE proxy`
- `basekitExtras.cmake` 只作为 package 态兼容兜底层，不作为主要编写接口

本地开发目录：

- `examples/`
  - 用法示例目录，包含 `core.cpp`、`log.cpp`、`config.cpp`、`xlog.cpp`、`fmt.cpp`、`cli11.cpp`、`tracy.cpp`
- `tests/`
  - 基于 Catch2 的本地测试目录，包含 `test_core.cpp`、`test_log.cpp`、`test_config.cpp`、`test_xlog.cpp`、`test_fmt.cpp`、`test_cli11.cpp`、`test_tracy.cpp`
- `benchmark/`
  - 基于 Google Benchmark 的基准目录，当前包含 `log_benchmark.cpp` 与 `xlog_benchmark.cpp`

打包特性：

- 导出 CMake package config
- 为真实 SDK 库导出 Conan components：`core`、`log`、`xlog`、`config`
- 为本地和普通安装树导出并安装透传用 `INTERFACE proxy`
- 额外安装 `basekitExtras.cmake`，用于 package 态下桥接纯透传 target
- 默认构建共享库
- 面向 Linux / Windows 的共享库设计

## 4. 消费工程

业务侧消费工程位于：

- [/workspace/app_project/README.zh-CN.md](/workspace/app_project/README.zh-CN.md)

其本地文档负责说明：

- app 侧目录结构与职责
- package 消费方式
- editable 联调方式
- deploy 使用方式

## 5. 依赖策略

`basekit` 使用版本范围：

- `fmt/[>=10 <12]`
- `quill/[>=8 <10]`
- `tomlplusplus/[>=3 <4]`
- `nlohmann_json/[>=3.11 <4]`
- `cli11/[>=2.4 <3]`
- `tracy/[>=0.13 <0.14]`

`app_project` 仍然是最终版本真源，精确版本锁定放在消费侧。详见：

- [/workspace/app_project/README.zh-CN.md](/workspace/app_project/README.zh-CN.md)

## 6. 已验证状态

当前工作区已完成真实链路验证：

- `basekit` 可通过 `conan create` 构建和打包
- `basekit/test_package` 通过
- 本地 `examples/` 与 `tests/` 已可在主工作区内 configure / build
- 本地 `benchmark/` 已可在主工作区内 configure / build
- Tracy example 与 Tracy test 已完成构建和验证
- `app_project` 侧工作流已单独完成验证

## 7. 构建策略

统一按这个分工理解：

- `conan install`：解析依赖并生成 CMake toolchain
- `cmake`：负责本地 configure / build
- `conan create`：负责 SDK 打包、测试与发布验证

日常开发不再把 `conan build` 作为主入口，优先使用 `conan install` 之后显式调用 `cmake`。

额外注意：

- 如果 `basekit` 的 package 内容发生变化，consumer 侧需要重新执行 `conan install`，然后重新执行一次 `cmake configure`
- 对 `basekit::cli11`、`basekit::fmt`、`basekit::tracy` 这类 package 态桥接 target，这一步尤其重要

## 8. 标准操作手册

详细操作手册见：

- 中文版：[docs/WORKFLOWS.zh-CN.md](/workspace/basekit/docs/WORKFLOWS.zh-CN.md)
- 英文版：[docs/WORKFLOWS.md](/workspace/basekit/docs/WORKFLOWS.md)
- app 侧快速说明：[app_project README 中文版](/workspace/app_project/README.zh-CN.md)

内容覆盖：

- 发布态
- editable 态
- deploy 态
- 常见诊断与排障

## 9. 日常建议

以下场景建议直接使用本地 examples/tests：

- 验证模块级最小用法
- 对 `fmt`、`CLI11`、Tracy 这类透传依赖做快速冒烟验证
- 在 `basekit` 工作区内直接调试 SDK 行为

以下场景建议使用本地开发构建脚本：

- 需要快速切换 `Release` / `Debug`
- 需要统一本地 `examples`、`tests`、`benchmark` 的 Conan/CMake 输出

入口脚本：

- [scripts/dev_build.sh](/workspace/basekit/scripts/dev_build.sh)

## 10. CI

当前已提供 CI 入口脚本：

- [scripts/ci/basekit_create.sh](/workspace/basekit/scripts/ci/basekit_create.sh)
- [scripts/ci/app_packaged.sh](/workspace/basekit/scripts/ci/app_packaged.sh)
- [scripts/ci/app_editable.sh](/workspace/basekit/scripts/ci/app_editable.sh)
- [scripts/ci/app_deploy.sh](/workspace/basekit/scripts/ci/app_deploy.sh)
- [scripts/ci/all.sh](/workspace/basekit/scripts/ci/all.sh)

同时提供 GitHub Actions 示例：

- [.github/workflows/ci.yml](/workspace/basekit/.github/workflows/ci.yml)

本地清理脚本：

- [scripts/clean.sh](/workspace/basekit/scripts/clean.sh)

注意：

- `basekit` 位于当前仓库
- `app_project` 位于同级目录 `/workspace/app_project`
- 如果 CI 工作区中没有这个 sibling 工程，workflow 会自动跳过 app 相关 job
