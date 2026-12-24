#pragma once

#include <memory>
#include <string>

#include "config/app_config.h"

namespace interview {
namespace app {

/**
 * @brief CLI 应用入口类
 * @note 负责组装真实业务适配器（PDF 解析、OpenAI 兼容大模型客户端、报告落盘）并驱动命令行交互循环，
 *       不承载 core 层面试状态机业务规则。
 */
class CliApp {
public:
    /**
     * @brief 使用已加载的应用配置构造 CLI 应用
     * @param config 应用启动配置（按值传入并内部接管）
     */
    explicit CliApp(config::AppConfig config);

    /**
     * @brief 析构函数
     */
    ~CliApp();

    CliApp(const CliApp&) = delete;
    CliApp& operator=(const CliApp&) = delete;

    CliApp(CliApp&&) noexcept;
    CliApp& operator=(CliApp&&) noexcept;

    /**
     * @brief 运行完整的 CLI 模拟面试流程并输出 JSON 面试报告
     * @param resume_path PDF 简历文件路径；为空时采用默认通用题库模式
     * @param candidate_name 候选人姓名；为空时默认使用 "Candidate"
     * @param min_questions 期望生成的最少主问题数量，必须为正整数
     * @return 进程退出码，正常完成返回 0
     * @throws std::runtime_error 当参数非法、PDF 解析失败、大模型调用失败、标准输入中断或报告写入失败时抛出
     * @throws std::logic_error 当对象被移动后再次调用时抛出
     */
    int Run(const std::string& resume_path,
            const std::string& candidate_name,
            int min_questions);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

}  // namespace app
}  // namespace interview
