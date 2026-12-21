#pragma once

#include <memory>
#include <string>

#include "core/interview_models.h"
#include "core/interview_ports.h"

namespace interview {
namespace report {

/**
 * @brief JSON 报告写入器
 * @note 实现 core::ReportWriter 接口，负责将结构化 InterviewReport 序列化并写入 JSON 文件，
 *       避免核心业务层直接耦合文件流或 JSON 序列化库。
 */
class JsonReportWriter final : public core::ReportWriter {
public:
    /**
     * @brief 构造 JSON 报告写入器
     */
    JsonReportWriter();

    /**
     * @brief 析构函数
     */
    ~JsonReportWriter() override;

    JsonReportWriter(const JsonReportWriter&) = delete;
    JsonReportWriter& operator=(const JsonReportWriter&) = delete;

    JsonReportWriter(JsonReportWriter&&) noexcept;
    JsonReportWriter& operator=(JsonReportWriter&&) noexcept;

    /**
     * @brief 将结构化报告写入 JSON 文件
     *
     * @param report 核心逻辑生成的结构化报告数据
     * @param output_path 输出文件路径；为空时自动生成默认文件名
     * @return 实际写入的 JSON 文件路径
     * @throws std::runtime_error 当文件无法打开或写入失败时抛出异常
     */
    std::string WriteReport(const core::InterviewReport& report, const std::string& output_path) override;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

}  // namespace report
}  // namespace interview
