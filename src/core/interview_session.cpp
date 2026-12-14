#include "core/interview_session.h"

#include <ctime>
#include <optional>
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
};

InterviewSession::InterviewSession(std::string candidate_name)
    : pImpl(std::make_unique<Impl>(std::move(candidate_name))) {}
InterviewSession::~InterviewSession() = default;
InterviewSession::InterviewSession(InterviewSession&&) noexcept = default;
InterviewSession& InterviewSession::operator=(InterviewSession&&) noexcept = default;

}  // namespace core
}  // namespace interview