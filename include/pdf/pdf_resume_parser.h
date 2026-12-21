#pragma once

#include <memory>
#include <string>

#include "core/interview_ports.h"

namespace interview {
namespace pdf {

/**
 * @brief PDF 简历解析器，负责从 PDF 文件中提取可供面试题生成使用的纯文本。
 * @note 该类实现 core::ResumeParser 接口，属于外部适配层；不负责调用 LLM 或管理面试状态。
 */
class PdfResumeParser final : public core::ResumeParser {
public:
    /**
     * @brief 构造 PDF 简历解析器
     */
    PdfResumeParser();

    /**
     * @brief 析构函数
     */
    ~PdfResumeParser() override;

    PdfResumeParser(const PdfResumeParser&) = delete;
    PdfResumeParser& operator=(const PdfResumeParser&) = delete;

    PdfResumeParser(PdfResumeParser&&) noexcept;
    PdfResumeParser& operator=(PdfResumeParser&&) noexcept;

    /**
     * @brief 从 PDF 简历文件提取纯文本内容
     *
     * @param resume_path PDF 简历文件路径
     * @return 标准化后的简历文本，保留基本段落换行
     * @throws std::runtime_error 当路径为空、文件不可读、扩展名不是 PDF、解析失败或无有效文本时抛出
     */
    std::string ExtractText(const std::string& resume_path) override;

    /**
     * @brief 检查文件是否是可读取且可被解析库打开的 PDF
     *
     * @param resume_path PDF 简历文件路径
     * @return true 表示格式与文件均有效可打开，false 表示无效或不可读
     * @note 仅做格式检查和打开校验，不保证 PDF 中一定包含可提取文本
     */
    bool IsValidPdf(const std::string& resume_path) const;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

}  // namespace pdf
}  // namespace interview
