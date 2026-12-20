#pragma once

#include <core/interview_models.h>
#include <core/interview_ports.h>
#include <llm/llm_client.h>

#include <memory>

namespace interview {
namespace llm {
/**
 * @brief 题目生成器大模型具体实现，可以替换成别的实现
 *
 */
class LLMQuestionGenerator final : public core::QuestionGenerator {
public:
    explicit LLMQuestionGenerator(LLMClient& llm_client);
    ~LLMQuestionGenerator() override;

    LLMQuestionGenerator(const LLMQuestionGenerator&) = delete;
    LLMQuestionGenerator& operator=(const LLMQuestionGenerator&) = delete;

    LLMQuestionGenerator(LLMQuestionGenerator&&) noexcept;
    LLMQuestionGenerator& operator=(LLMQuestionGenerator&&) noexcept;

    std::vector<core::InterviewQuestion> GenerateFromResume(const std::string& resume_text, int min_questions) override;

    std::vector<core::InterviewQuestion> GenerateDefault(int min_questions) override;

private:
    class PImpl;
    std::unique_ptr<PImpl> pimpl_;
};
}  // namespace llm
}  // namespace interview