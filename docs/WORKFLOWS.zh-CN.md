# 工作流手册

本文档是当前工作区的标准操作手册。

下文使用的路径：

- `BASEKIT=/workspace/basekit`
- `APP=/workspace/app_project`
- `CONAN=/root/.local/bin/conan`

前提条件：

- 已安装 Conan 2.x
- 当前环境编译器为 GCC 13
- C++ 标准固定为 `17`

统一分工：

- `conan install` 负责准备依赖和生成 toolchain
- `cmake` 负责本地 configure / build
- `conan create` 只用于包构建与包验证

透传分层：

- 面向编写者的透传入口头位于 `include/basekit/ext/`
- 本地和普通安装树优先使用导出的 `INTERFACE proxy`
- Conan package 态通过 `basekitExtras.cmake` 为纯透传 target 提供兜底桥接

本地可选目标开关：

- `BASEKIT_BUILD_EXAMPLES=ON` 启用 `examples/`
- `BASEKIT_BUILD_TESTS=ON` 启用基于 Catch2 的 `tests/`
- `BASEKIT_BUILD_BENCHMARKS=ON` 启用 `benchmark/` 下的 Google Benchmark 目标

app 侧快速命令与消费侧说明见：

- [/workspace/app_project/README.zh-CN.md](/workspace/app_project/README.zh-CN.md)

## 1. 发布态

目的：

- 验证 `basekit` 包构建
- 验证 `app_project` 从 Conan cache 消费 `basekit`
- 验证 package 形态下的可重复构建

### 1.1 构建并打包 basekit

```bash
cd /workspace/basekit
/root/.local/bin/conan create . --build=missing -s compiler.cppstd=17
```

期望结果：

- `basekit/0.1.0` 被导出到 Conan cache
- `basekit` 共享库成功打包
- `test_package` 通过
- package 形态下的 `basekit::cli11`、`basekit::fmt`、`basekit::tracy` 由 `basekitExtras.cmake` 桥接提供
- package consumer 也可以直接包含 `basekit/ext/bk_cli11.h`、`basekit/ext/bk_fmt.h`、`basekit/ext/bk_tracy.h`

### 1.2 让 app_project 消费 package 形式的 basekit

如果之前注册过 editable，先移除：

```bash
/root/.local/bin/conan editable remove /workspace/basekit
```

然后安装并构建：

```bash
cd /workspace/app_project
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release
cmake --build build/conan/Release
ctest --test-dir build/conan/Release --output-on-failure
```

如果 `basekit` 重新打包后 package 内容发生变化，不要直接复用旧的 app 构建树。至少需要重新执行：

```bash
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release
```

这是为了刷新 Conan 生成的 CMake 元数据，尤其是 `basekitExtras.cmake` 桥接出来的 package 态透传 target。

期望结果：

- 依赖图中 `basekit/0.1.0` 来自 cache，而不是 editable
- `app_project_demo` 构建成功
- 测试通过

### 1.3 适用场景

- CI 包构建验证
- 二进制可重复性检查
- 发布前验证
- 纯 Conan cache 消费验证

## 2. Editable 态

目的：

- 让 `app_project` 直接消费 `basekit` 源码
- 保持 IDE 到 `basekit` 的跳转能力
- 避免联合开发时反复 `conan create`

### 2.1 注册 basekit 为 editable

```bash
cd /workspace/basekit
/root/.local/bin/conan editable add . --name=basekit --version=0.1.0 -of build
```

### 2.2 准备本地 basekit 构建产物

editable 模式同时需要：

- 源码头文件
- 本地编译出的共享库

执行：

```bash
cd /workspace/basekit
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release
cmake --build build/conan/Release
```

### 2.3 让 app_project 消费 editable basekit

```bash
cd /workspace/app_project
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release
cmake --build build/conan/Release
ctest --test-dir build/conan/Release --output-on-failure
```

期望结果：

- Conan 依赖图显示 `basekit/0.1.0 - Editable`
- 生成的 Conan CMake 元数据指向 `/workspace/basekit/include`
- 生成的 Conan CMake 元数据指向 `/workspace/basekit/build/conan/Release/lib`
- 生成的 Conan CMake 元数据指向 `/workspace/basekit/build/conan/Release/src/.../generated`
- 透传 target 继续来自 editable 源码树中的本地 alias
- 透传头继续来自 `include/basekit/ext/`

### 2.4 联合开发循环

修改 `basekit` 代码后，推荐标准流程：

```bash
cd /workspace/basekit
cmake --build build/conan/Release

cd /workspace/app_project
cmake --build build/conan/Release
ctest --test-dir build/conan/Release --output-on-failure
```

如果只是改 header，某些情况下 `app_project` 自己重编也够，但标准流程仍然建议按上面的两步执行。

### 2.5 退出 editable 模式

```bash
/root/.local/bin/conan editable remove /workspace/basekit
```

切回发布态 / package 验证时使用。

### 2.6 适用场景

- `basekit` 与 `app_project` 联合开发
- 在 consumer 工程内调试 SDK 行为
- IDE 直接跳转 SDK 实现

## 3. Deploy 态

目的：

- 生成可运行的应用交付包
- 包含可执行文件、配置文件与 `basekit` 共享库

### 3.1 生成部署包

```bash
cd /workspace/app_project
./deploy.sh
```

脚本内部会执行：

- `conan install`
- `cmake configure`
- `cmake build`
- `cmake --install`

### 3.2 输出结构

```text
/workspace/app_project/deploy
├── bin/
│   └── app_project_demo
├── lib/
│   ├── libbasekit_core.so*
│   ├── libbasekit_log.so*
│   ├── libbasekit_xlog.so*
│   └── libbasekit_config.so*
└── share/app_project/
    ├── appsettings.json
    └── appsettings.toml
```

### 3.3 运行部署包

```bash
/workspace/app_project/deploy/bin/app_project_demo
```

期望行为：

- 程序从 deploy 目录正常启动
- 配置从 `../share/app_project` 加载
- 运行时从 `../lib` 解析 `basekit` 动态库

### 3.4 适用场景

- 交付 QA
- 脱离构建目录的冒烟测试
- 发布前运行包验证

## 4. 标准命令汇总

### 4.1 basekit 发布打包

```bash
cd /workspace/basekit
/root/.local/bin/conan create . --build=missing -s compiler.cppstd=17
```

### 4.2 basekit editable 注册

```bash
cd /workspace/basekit
/root/.local/bin/conan editable add . --name=basekit --version=0.1.0 -of build
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release
cmake --build build/conan/Release
```

### 4.3 app_project package 消费

```bash
cd /workspace/app_project
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release
cmake --build build/conan/Release
ctest --test-dir build/conan/Release --output-on-failure
```

### 4.4 app_project deploy

```bash
cd /workspace/app_project
./deploy.sh
```

### 4.5 basekit 本地 examples、tests 与 benchmark

```bash
cd /workspace/basekit
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release -DBASEKIT_BUILD_EXAMPLES=ON -DBASEKIT_BUILD_TESTS=ON -DBASEKIT_BUILD_BENCHMARKS=ON
cmake --build build/conan/Release
ctest --test-dir build/conan/Release --output-on-failure
```

### 4.6 basekit package 更新后的 consumer 元数据刷新

如果 package 态 consumer 在 `basekit` 更新后出现异常，标准刷新方式是：

```bash
cd /workspace/app_project
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release
```

常见症状：

- consumer 仍然拿到旧的 `basekit` package revision
- `basekit::cli11` 这类 package 态透传 target 没有按预期刷新
- 新增的 `basekit/ext/` 透传头没有出现在 consumer 构建环境中

当前 example 目标包括：

- `basekit_example_core`
- `basekit_example_log`
- `basekit_example_config`
- `basekit_example_xlog`
- `basekit_example_fmt`
- `basekit_example_cli11`
- `basekit_example_tracy`
- `basekit_example_all`

当前 test 目标包括：

- `basekit_test_core`
- `basekit_test_log`
- `basekit_test_config`
- `basekit_test_xlog`
- `basekit_test_fmt`
- `basekit_test_cli11`
- `basekit_test_tracy`
- `basekit_test_all`

当前 benchmark 目标包括：

- `basekit_benchmark_log`
- `basekit_benchmark_xlog`

### 4.6 basekit 本地开发构建脚本

```bash
cd /workspace/basekit
./scripts/dev_build.sh
./scripts/dev_build.sh debug
./scripts/dev_build.sh both
```

默认行为：

- 默认模式是 `release`
- `BUILD_EXAMPLES`、`BUILD_TESTS`、`BUILD_BENCHMARKS` 默认均为 `ON`

示例：

```bash
BUILD_TESTS=OFF BUILD_BENCHMARKS=OFF ./scripts/dev_build.sh debug
```

## 5. 常见问题

### 5.1 editable 开发时 `basekit` 仍然来自 cache

检查：

```bash
/root/.local/bin/conan editable list
```

应看到：

```text
basekit/0.1.0
```

如果没有，重新注册：

```bash
cd /workspace/basekit
/root/.local/bin/conan editable add . --name=basekit --version=0.1.0 -of build
```

### 5.2 editable 模式找不到 `basekit` 动态库

通常意味着 editable 输出目录还没真正构建。

修复：

```bash
cd /workspace/basekit
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release
cmake --build build/conan/Release
```

### 5.3 Conan profile 的 C++ 标准不对

显式指定：

```bash
-s compiler.cppstd=17
```

不要依赖不兼容的默认 profile。

### 5.4 app 无法找到配置文件

程序会依次检查：

- 可执行文件所在目录
- `../share/app_project`

如果 deploy 启动仍失败，检查：

```bash
find /workspace/app_project/deploy -maxdepth 3 -type f | sort
```

### 5.5 从 editable 切回 package 模式

```bash
/root/.local/bin/conan editable remove /workspace/basekit
cd /workspace/basekit
/root/.local/bin/conan create . --build=missing -s compiler.cppstd=17
cd /workspace/app_project
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
```

### 5.6 Tracy example 或 Tracy test 配置失败

先确认本地 install 阶段已经通过 Conan 安装 Tracy。

重新执行：

```bash
cd /workspace/basekit
/root/.local/bin/conan install . -of build -s compiler.cppstd=17 --build=missing
cmake -S . -B build/conan/Release -DCMAKE_TOOLCHAIN_FILE=build/conan/Release/generators/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_BUILD_TYPE=Release -DBASEKIT_BUILD_EXAMPLES=ON -DBASEKIT_BUILD_TESTS=ON
```

必要时只单独构建 Tracy 相关目标：

```bash
cmake --build build/conan/Release --target basekit_example_tracy basekit_test_tracy
ctest --test-dir build/conan/Release --output-on-failure -R tracy
```

## 6. 运行建议

建议采用如下策略：

- 本地 SDK 联调：editable 态下 `conan install` + `cmake`
- CI 与发布验证：发布态
- 交付与运行包检查：deploy 态

## 7. CI 脚本

当前可用的 CI 脚本：

- `scripts/ci/basekit_create.sh`
- `scripts/ci/app_packaged.sh`
- `scripts/ci/app_editable.sh`
- `scripts/ci/app_deploy.sh`
- `scripts/ci/all.sh`

支持的环境变量：

- `BASEKIT_DIR`
- `APP_PROJECT_DIR`
- `CONAN_BIN`
- `CPPSTD`

示例：

```bash
cd /workspace/basekit
BASEKIT_DIR=/workspace/basekit \
APP_PROJECT_DIR=/workspace/app_project \
CONAN_BIN=/root/.local/bin/conan \
CPPSTD=17 \
./scripts/ci/all.sh
```

GitHub Actions 示例：

- `.github/workflows/ci.yml`

如果 CI 工作区中没有同级的 `app_project`，workflow 会自动跳过 app 相关 job。

## 8. 清理工作区

如果本地生成文件状态混乱，可执行：

```bash
cd /workspace/basekit
./scripts/clean.sh
```

这个脚本只清理工作区生成物，例如：

- `build/`
- `deploy/`
- 生成的 `CMakeUserPresets.json`
- `test_package/build`

不会删除 `~/.conan2` 下的 Conan cache。
