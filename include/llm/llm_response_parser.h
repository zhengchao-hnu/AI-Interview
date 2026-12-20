#pragma once

#include <core/interview_models.h>

#include <string>
#include <vector>

namespace interview {
namespace llm {
/**
 * @brief 大模型回复解析器
 *
 */
std::vector<core::InterviewQuestion> ParseQuestions(const std::string& response);

core::AnswerEvaluation ParseEvaluation(const std::string& response);

std::string ParseSummaryText(const std::string& response);
}  // namespace llm
}  // namespace interview