#include "core/interview_session.h"

#include <ctime>
#include <iomanip>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "core/interview_models.h"

namespace interview {
namespace core {
namespace {

/**
 * @brief 跨平台线程安全地将 time_t 转换为本地时间 std::tm
 */
std::tm SafeLocalTime(std::time_t time) {
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &time);
#else
    localtime_r(&time, &tm);
#endif
    return tm;
}

}  // namespace

class InterviewSession::Impl {
public:
    explicit Impl(std::string candidate)
        : candidate_name_(std::move(candidate)), start_time_(std::time(nullptr)) {}

    std::string FormatQuestion(int question_index) const {
        if (question_index < 0 || question_index >= static_cast<int>(questions_.size())) {
            throw std::out_of_range("Question index out of range.");
        }
        int real_index = question_index + 1;
        return "第 " + std::to_string(real_index) + " 题：" + questions_[question_index].question;
    }

    static std::string MakeTimestamp() {
        auto now = std::time(nullptr);
        auto tm = SafeLocalTime(now);

        std::ostringstream oss;
        oss << std::put_time(&tm, "%H:%M:%S");
        return oss.str();
    }

    std::string candidate_name_;
    std::string resume_text_;

    std::vector<InterviewQuestion> questions_;
    int current_question_index_ = 0;
    InterviewStage stage_ = InterviewStage::kNotStarted;

    std::vector<InterviewRecord> records_;
    int total_score_ = 0;

    std::optional<std::string> followup_question_;
    std::time_t start_time_ = 0;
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

void InterviewSession::SetResumeText(std::string resume_text) {
    pImpl->resume_text_ = std::move(resume_text);
}

std::string InterviewSession::GetIntroPrompt() const {
    return "现在开始 C++ 技术面试。你好！请先做一个简短的自我介绍。";
}

std::string InterviewSession::GetFirstQuestion() {
    if (pImpl->questions_.empty()) {
        throw std::runtime_error("No interview questions loaded.");
    }

    pImpl->current_question_index_ = 0;
    pImpl->stage_ = InterviewStage::kQuestioning;

    return pImpl->FormatQuestion(pImpl->current_question_index_);
}

std::string InterviewSession::GetNextQuestion() {
    if (pImpl->questions_.empty()) {
        throw std::runtime_error("No interview questions loaded.");
    }

    ++pImpl->current_question_index_;
    pImpl->followup_question_.reset();

    if (pImpl->current_question_index_ >= static_cast<int>(pImpl->questions_.size())) {
        pImpl->stage_ = InterviewStage::kCompleted;
        return "";
    }

    pImpl->stage_ = InterviewStage::kQuestioning;
    return pImpl->FormatQuestion(pImpl->current_question_index_);
}

std::string InterviewSession::GetFollowUpQuestion() {
    if (!pImpl->followup_question_.has_value()) {
        return "";
    }

    std::string result = "追问：" + *pImpl->followup_question_;
    pImpl->followup_question_.reset();
    pImpl->stage_ = InterviewStage::kFollowUp;

    return result;
}

void InterviewSession::RecordAnswer(const std::string& answer,
                                    const AnswerEvaluation& answer_evaluation,
                                    bool is_followup) {
    if (pImpl->questions_.empty() ||
        pImpl->current_question_index_ >= static_cast<int>(pImpl->questions_.size())) {
        throw std::runtime_error("No current question available.");
    }

    InterviewRecord interview_record;
    interview_record.question = pImpl->questions_[pImpl->current_question_index_];
    interview_record.answer = answer;
    interview_record.timestamp = Impl::MakeTimestamp();
    interview_record.evaluation = answer_evaluation;
    interview_record.is_followup = is_followup;

    pImpl->records_.push_back(std::move(interview_record));
    pImpl->total_score_ += answer_evaluation.score;

    // 只有普通主问题允许触发一次追问，追问回答不再套娃追问
    if (!is_followup && answer_evaluation.need_followup &&
        !answer_evaluation.followup_question.empty()) {
        pImpl->followup_question_ = answer_evaluation.followup_question;
    }
}

bool InterviewSession::ShouldFollowUp() const {
    return pImpl->followup_question_.has_value();
}

bool InterviewSession::IsComplete() const {
    return pImpl->stage_ == InterviewStage::kCompleted;
}

bool InterviewSession::HasQuestions() const {
    return !pImpl->questions_.empty();
}

int InterviewSession::GetCurrentQuestionIndex() const {
    return pImpl->current_question_index_;
}

int InterviewSession::GetLastScore() const {
    if (pImpl->records_.empty()) {
        return 0;
    }
    return pImpl->records_.back().evaluation.score;
}

int InterviewSession::GetTotalScore() const {
    return pImpl->total_score_;
}

double InterviewSession::GetDurationMinutes(std::time_t now) const {
    return std::difftime(now, pImpl->start_time_) / 60.0;
}

const std::string& InterviewSession::GetCandidateName() const {
    return pImpl->candidate_name_;
}

const std::string& InterviewSession::GetResumeText() const {
    return pImpl->resume_text_;
}

const InterviewQuestion& InterviewSession::GetCurrentQuestion() const {
    if (pImpl->questions_.empty() ||
        pImpl->current_question_index_ >= static_cast<int>(pImpl->questions_.size())) {
        throw std::runtime_error("No current question available.");
    }
    return pImpl->questions_[pImpl->current_question_index_];
}

const std::vector<InterviewRecord>& InterviewSession::GetRecords() const {
    return pImpl->records_;
}

InterviewStage InterviewSession::GetStage() const {
    return pImpl->stage_;
}

}  // namespace core
}  // namespace interview
