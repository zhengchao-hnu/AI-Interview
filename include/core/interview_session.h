#pragma once

#include <memory>
#include <string>
#include <vector>

#include "core/interview_models.h"

namespace interview {
namespace core {
class InterviewSession {
public:
    explicit InterviewSession(std::string candidate_name = "Candidate");
    ~InterviewSession();

    InterviewSession(const InterviewSession&) = delete;
    InterviewSession& operator=(const InterviewSession&) = delete;
    InterviewSession(InterviewSession&&) noexcept;
    InterviewSession& operator=(InterviewSession&&) noexcept;

    /**
     * @brief 保存题目
     *
     * @param questions
     */
    void SetQuestions(std::vector<InterviewQuestion> questions);

    /**
     * @brief 保存简历纯文本
     *
     * @param resume_text
     */
    void SetResumeText(std::string& resume_text);

    /**
     * @brief 获取开场白文本
     *
     */
    void GetIntroPrompt();

    std::string GetFirstQuestion() const;

    std::string GetCurrentQuestion() const;

    std::string GetNextQuestion() const;

    void RecordAnswer(std::string& answer, AnswerEvaluation& answer_evaluation, bool is_followup);

    bool ShouldFollowUp() const;

    std::string GetFollowUpQuestion() const;

    bool IsComplete() const;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

}  // namespace core
}  // namespace interview