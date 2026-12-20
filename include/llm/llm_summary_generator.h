#pragma once

#include <core/interview_models.h>
#include <core/interview_ports.h>
#include <llm/llm_client.h>

#include <memory>
#include <string>
#include <vector>

namespace interview {
namespace llm {

/**
 * @brief 面试总结生成器大模型具体实现，可以替换成别的实现
 */
class LLMSummaryGenerator final : public core::SummaryGenerator {
public:
    explicit LLMSummaryGenerator(LLMClient& llm_client);
    ~LLMSummaryGenerator() override;

    LLMSummaryGenerator(const LLMSummaryGenerator&) = delete;
    LLMSummaryGenerator& operator=(const LLMSummaryGenerator&) = delete;

    LLMSummaryGenerator(LLMSummaryGenerator&&) noexcept;
    LLMSummaryGenerator& operator=(LLMSummaryGenerator&&) noexcept;

    std::string GenerateSummary(const std::vector<core::InterviewRecord>& records,
                                const std::string& resume_text) override;

private:
    class PImpl;
    std::unique_ptr<PImpl> pimpl_;
};

}  // namespace llm
}  // namespace interview
