# AI-Interview

基于 **C++17**、**CMake** 与 **vcpkg** 构建的 AI 模拟面试训练系统。采用端口与适配器（Ports & Adapters）和单步状态机架构，实现 PDF 简历解析、OpenAI 兼容大模型出题/评分/总结、结构化 JSON 面试报告导出与 CLI 交互闭环。

## 目录结构

```text
ai-interview/
├── config/
│   └── app.example.env         # 本地配置文件模板（复制为 app.local.env 使用）
├── include/
│   ├── core/                   # 核心领域模型、抽象端口、会话容器、编排器与报告构建器
│   ├── llm/                    # 大模型配置、客户端、回复解析与业务适配器
│   ├── pdf/                    # 基于 PoDoFo 的 PDF 简历解析器
│   ├── report/                 # JSON 面试报告写入器
│   ├── config/                 # 应用配置加载接口
│   └── app/                    # CLI 应用入口类
├── src/
│   ├── core/                   # ai_interview_core
│   ├── llm/                    # ai_interview_llm
│   ├── pdf/                    # ai_interview_pdf
│   ├── report/                 # ai_interview_report
│   ├── config/                 # ai_interview_config
│   └── app/                    # ai_interview_cli
├── tests/                      # 各模块离线单元测试
├── CMakeLists.txt
├── CMakePresets.json
└── vcpkg.json
```

## 构建命令

环境要求：C++17 编译器、CMake >= 3.21、vcpkg（已设置 `VCPKG_ROOT` 环境变量）。

```bash
# 配置（自动按 vcpkg.json 安装依赖）
cmake --preset default

# 编译
cmake --build --preset default --parallel

# 运行单元测试
ctest --preset default --output-on-failure
```
