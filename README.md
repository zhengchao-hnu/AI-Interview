# AI-Interview：C++17 AI 模拟面试训练系统

基于 **现代 C++17** 从零构建的 AI 模拟面试系统。项目采用**端口与适配器（Ports & Adapters）**与**事件驱动单步状态机**架构，将核心面试流程与外部 I/O（PDF 解析、大模型调用、终端/网络/GUI 交互）彻底解耦。

当前仓库已完成 **`core` 核心业务层** 与 **基于 Mock 端口的 CLI 交互闭环**，无需任何第三方依赖或 API 密钥即可编译运行，完整验证“开场 $\rightarrow$ 自我介绍 $\rightarrow$ 技术提问 $\rightarrow$ 回答评分 $\rightarrow$ 条件追问 $\rightarrow$ 总结报告”全链路。

---

## 核心架构与工程亮点

* **依赖倒置（DIP）与依赖注入（DI）**：`core` 层仅定义纯虚业务端口（`ResumeParser`、`QuestionGenerator`、`AnswerEvaluator`、`SummaryGenerator`、`ReportWriter`），零第三方库依赖，支持离线 Mock 与真实大模型无缝切换。
* **执行流控制反转（Flow IoC）**：`InterviewOrchestrator` 不内置阻塞循环，而是设计为 `Start()` + `ProcessCandidateAnswer()` 单步推进状态机并返回 `InterviewAction` 动作指令，使同一套核心逻辑可复用于 CLI、HTTP 无状态服务与 GUI 事件循环。
* **职责分离与状态不变量保护**：`InterviewSession` 专注维护会话状态（题号推进、分数累加、单次追问缓存消费、跨平台线程安全时间戳），不掺杂任何外部调用。
* **现代 C++17 实践**：全面采用 **PImpl 编译防火墙**（隐藏实现细节、禁用拷贝、开启 `noexcept` 移动语义，配套编译期 `static_assert` 校验）与 Sink 参数移动语义优化。

> 详细架构推演与面试复盘笔记见：[docs/core-architecture-ioc-di.md](docs/core-architecture-ioc-di.md)

---

## 目录结构

```text
ai-interview/
├── include/
│   └── core/
│       ├── interview_models.h        # 领域数据模型（题目、评分、记录、阶段、报告）
│       ├── interview_ports.h         # 外部能力抽象接口（解析、出题、评分、总结、报告写入）
│       ├── interview_session.h       # 面试会话状态容器（PImpl）
│       └── interview_orchestrator.h  # 面试流程单步编排器（PImpl）
├── src/
│   ├── core/                         # 核心业务库 ai_interview_core
│   └── app/
│       └── main.cpp                  # Mock 端口实现与 CLI 交互主循环入口
├── tests/
│   └── test_interview_session.cpp    # InterviewSession 编译期与运行期单元测试
├── docs/
│   └── core-architecture-ioc-di.md   # 核心架构设计笔记（DI / IoC / C++ 面试话术）
├── .clang-format                     # 代码风格配置（Google 派生，4 空格，120 列）
├── .clangd                           # clangd 语言服务编译标志
└── CMakeLists.txt                    # 顶层 CMake 构建配置
```

---

## 快速开始

### 1. 环境要求

* 支持 **C++17** 的编译器（GCC / Clang / MSVC）
* **CMake 3.20** 及以上

### 2. 编译与运行单元测试

```bash
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

### 3. 运行 CLI 模拟面试

#### 一键自动演示全流程（`--demo`）
自动注入预设回答，直观观察“自我介绍 $\rightarrow$ 简短回答触发追问 $\rightarrow$ 回答追问 $\rightarrow$ 详细回答直接进入下一题 $\rightarrow$ 产出总结”的状态流转：

```bash
./build/src/app/ai_interview_cli --name 张三 --questions 2 --demo
```

#### 键盘交互式答题（默认通用题库模式）
*(提示：对主问题输入较短回答会自动触发一次追问；输入较详细或命中关键词的回答会直接进入下一题)*

```bash
./build/src/app/ai_interview_cli --name Candidate --questions 3
```

#### 简历驱动模式（Mock 简历定制题目）

```bash
./build/src/app/ai_interview_cli --resume my_resume.pdf --name Candidate --questions 3
```

查看命令行参数说明：

```bash
./build/src/app/ai_interview_cli --help
```

---

## 演进路线图

- ✅ 领域模型与外部能力抽象端口（`interview_models` / `interview_ports`）
- ✅ 会话状态容器与 PImpl 封装（`InterviewSession` + 单元测试）
- ✅ 单步事件驱动流程编排器（`InterviewOrchestrator`）
- ✅ 基于 Mock 端口的 CLI 主循环验证
- [ ] 结构化报告构建与 JSON 报告落盘（`ReportBuilder` / `JsonReportWriter`）
- [ ] 配置加载与统一依赖装配运行时（`AppConfig` / `InterviewRuntime`）
- [ ] 真实 PDF 简历提取与大模型 API 接入（PoDoFo / libcurl）
- [ ] HTTP 服务端与可选语音 / GUI 扩展
