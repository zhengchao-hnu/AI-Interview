#include "core/interview_session.h"

#include <algorithm>
#include <ctime>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "core/interview_models.h"

namespace interview {
namespace core {

class InterviewSession::Impl {
public:
    explicit Impl(std::string candidate) : candidate_name_(std::move(candidate)) {}

    std::string candidate_name_;
    std::string resume_text_;

    std::vector<InterviewQuestion> questions_;
    int current_question_index_ = 0;
    InterviewStage stage_ = InterviewStage::kNotStarted;

    std::vector<InterviewRecord> records_;
    int total_score_ = 0;

    std::optional<std::string> followup_question_;
    std::time_t start_time_ = 0;

    std::string FormatQuestion(int question_index) {
        int real_index = question_index + 1;
        return "第 " + std::to_string(real_index) + " 题：" + questions_[question_index].question;
    }
};

InterviewSession::InterviewSession(std::string candidate_name)
    : pImpl(std::make_unique<Impl>(std::move(candidate_name))) {}
InterviewSession::~InterviewSession() = default;
InterviewSession::InterviewSession(InterviewSession&&) noexcept = default;
InterviewSession& InterviewSession::operator=(InterviewSession&&) noexcept = default;

void InterviewSession::SetQuestions(std::vector<InterviewQuestion> questions) {
    pImpl->questions_ = std::move(questions);
    pImpl->current_question_index_ = 0;
    pImpl->stage_ = InterviewStage::kNotStarted;

    pImpl->records_.clear();
    pImpl->total_score_ = 0;

    pImpl->followup_question_.reset();
    pImpl->start_time_ = std::time(nullptr);
}

void InterviewSession::SetResumeText(std::string& resume_text) {
    pImpl->resume_text_ = resume_text;
}

void InterviewSession::GetIntroPrompt(){};

std::string InterviewSession::GetCurrentQuestion() const {
    return pImpl->FormatQuestion(pImpl->current_question_index_);
}

std::string InterviewSession::GetNextQuestion() const {
    ++pImpl->current_question_index_;
    pImpl->followup_question_.reset();

    if (pImpl->current_question_index_ >= static_cast<int>(pImpl->questions_.size())) {
        pImpl->stage_ = InterviewStage::kCompleted;
        return "";
    }

    return pImpl->FormatQuestion(pImpl->current_question_index_);
}

std::string InterviewSession::GetFirstQuestion() const {
    if (pImpl->questions_.empty()) {
        throw std::runtime_error("No interview questions loaded.");
    }

    pImpl->current_question_index_ = 0;
    pImpl->stage_ = InterviewStage::kQuestioning;

    return pImpl->FormatQuestion(0);
}

void InterviewSession::RecordAnswer(std::string& answer, AnswerEvaluation& answer_evaluation, bool is_followup) {
    if (pImpl->questions_.empty() || pImpl->current_question_index_ >= static_cast<int>(pImpl->questions_.size())) {
        throw std::runtime_error("No current question loaded.");
    }

    InterviewRecord interview_record;
    interview_record.answer = answer;
    interview_record.question = pImpl->questions_[pImpl->current_question_index_];
    interview_record.evaluation = answer_evaluation;
    interview_record.is_followup = is_followup;
    interview_record.timestamp = 0;

    pImpl->records_.push_back(std::move(interview_record));
    pImpl->total_score_ += answer_evaluation.score;

    if (!is_followup && answer_evaluation.need_followup && !answer_evaluation.followup_question.empty()) {
        pImpl->followup_question_ = answer_evaluation.followup_question;
    }
}

bool InterviewSession::ShouldFollowUp() const {
    return pImpl->followup_question_.has_value();
}

std::string InterviewSession::GetFollowUpQuestion() const {
    if (!pImpl->followup_question_.has_value()) {
        return "";
    }

    std::string result = "追问：" + *pImpl->followup_question_;
    pImpl->followup_question_.reset();
    pImpl->stage_ = InterviewStage::kFollowUp;

    return result;
}

bool InterviewSession::IsComplete() const {
    return pImpl->current_question_index_ >= static_cast<int>(pImpl->questions_.size());
}

}  // namespace core
}  // namespace interview