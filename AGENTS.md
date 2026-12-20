# 项目概览
AI-Interview 是一个基于 **C++17 / CMake (>= 3.21) / CTest / vcpkg (`curl`, `nlohmann-json`) / clangd / Doxygen** 构建的 AI 模拟面试训练系统。
核心采用**端口与适配器（Ports & Adapters / DI）**和**单步事件驱动状态机（Flow IoC）**设计：
- `core` 层保持零第三方库依赖，负责领域模型、纯虚业务端口（`interview_ports.h`）、会话状态容器（`InterviewSession`）与流程编排器（`InterviewOrchestrator`）。
- `llm` 层实现基于 `libcurl` + `nlohmann/json` 的 OpenAI 兼容客户端（`OpenAICompatibleLLMClient`）、容错回复解析器（`llm_response_parser`）以及 `QuestionGenerator` / `AnswerEvaluator` / `SummaryGenerator` 三个大模型适配器。
- `app` 层当前通过 Mock 端口驱动 CLI 演示闭环（待接入真实 PDF 解析、报告落盘与统一运行时装配）。

# 目录结构（关键路径）
- `include/core/`: 核心领域模型、抽象接口、会话与编排器头文件（`interview_models.h`、`interview_ports.h`、`interview_session.h`、`interview_orchestrator.h`）
- `include/llm/`: 大模型配置、客户端接口、解析器与业务适配器头文件（`llm_config.h`、`llm_client.h`、`llm_response_parser.h`、`llm_question_generator.h`、`llm_answer_evaluator.h`、`llm_summary_generator.h`）
- `src/core/`: 核心业务静态库 `ai_interview_core`（`interview_session.cpp`、`interview_orchestrator.cpp`、`CMakeLists.txt`）
- `src/llm/`: 大模型适配器静态库 `ai_interview_llm`（`llm_client.cpp`、`llm_response_parser.cpp`、`llm_question_generator.cpp`、`llm_answer_evaluator.cpp`、`llm_summary_generator.cpp`、`CMakeLists.txt`）
- `src/app/`: 可执行入口 `ai_interview_cli`（`main.cpp`、`CMakeLists.txt`）
- `tests/`: 离线单元测试（`test_interview_session.cpp`、`test_llm_module.cpp`、`CMakeLists.txt`）
- `docs/`: 架构设计与工程笔记（`core-architecture-ioc-di.md`）
- `CMakeLists.txt`, `CMakePresets.json`, `vcpkg.json`, `.clang-format`, `.clangd`: 顶层构建配置、vcpkg preset 与依赖清单、代码风格与 clangd 头文件路径配置
- `build/`, `vcpkg_installed/`, `reports/`, `.cache/`: 构建产物、依赖安装目录、运行报告与缓存（**不要扫描或读取**）

# 常用命令
- 配置（推荐 preset，自动绑定 `$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake`）：`cmake --preset default`
- 构建：`cmake --build --preset default --parallel`
- 测试：`ctest --preset default --output-on-failure`
- 演示 CLI：`./build/src/app/ai_interview_cli --name 张三 --questions 2 --demo`
- 备注：本机 `vcpkg` 安装在 `VCPKG_ROOT=/home/ubuntu/tools/vcpkg`（已安装 `curl` 与 `nlohmann-json`）；新增/修改代码后需用 `cmake --build` 与 `ctest` 验证。

# 编码与修改约束
- 头文件与接口修改需保留并完善 Doxygen 注释风格（`@brief`、`@param`、`@return`）。
- 严格遵守 `.clang-format` 规范：4 空格缩进、每行最多 120 字符、`if/else` 单行也必须加 `{}`、`BinPackParameters: false`、`SortIncludes: CaseSensitive`。
- 架构与 C++ 约束：
  - `src/core/` 严禁引入第三方库依赖（仅通过 `interview_ports.h` 解耦）。
  - 对外接口类采用 PImpl 编译防火墙（嵌套 `PImpl` / `Impl` 类、禁用拷贝、开启 `noexcept` 移动并在 `.cpp` 中 `= default`）。
  - 服务类非拥有依赖注入使用非常量引用（如 `LLMClient&`、`InterviewSession&`），避免 `const` 引用无法调用非 `const` 服务方法；纯只读入参用 `const T&`，Sink 参数按值传递并 `std::move`。
  - 修改或新增 `.cpp` 文件时需同步维护所属模块的 `CMakeLists.txt`，并在 `tests/` 补充无外网依赖的单元测试（如注入 `MockLLMClient`）。
- 除非任务明确要求，不要全量扫描仓库，优先根据上述目录定位文件。
