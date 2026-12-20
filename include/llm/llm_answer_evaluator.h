#pragma once

#include <core/interview_models.h>
#include <core/interview_ports.h>
#include <llm/llm_client.h>

#include <memory>
#include <string>

namespace interview {
namespace llm {

/**
 * @brief 答案评分器大模型具体实现，可以替换成别的实现
 */
class LLMAnswerEvaluator final : public core::AnswerEvaluator {
public:
    explicit LLMAnswerEvaluator(LLMClient& llm_client);
    ~LLMAnswerEvaluator() override;

    LLMAnswerEvaluator(const LLMAnswerEvaluator&) = delete;
    LLMAnswerEvaluator& operator=(const LLMAnswerEvaluator&) = delete;

    LLMAnswerEvaluator(LLMAnswerEvaluator&&) noexcept;
    LLMAnswerEvaluator& operator=(LLMAnswerEvaluator&&) noexcept;

    core::AnswerEvaluation Evaluate(const core::InterviewQuestion& question,
                                    const std::string& answer,
                                    bool is_followup) override;

private:
    class PImpl;
    std::unique_ptr<PImpl> pimpl_;
};

}  // namespace llm
}  // namespace interview
