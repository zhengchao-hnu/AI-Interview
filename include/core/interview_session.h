#pragma once

#include <memory>
#include <string>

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

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

}  // namespace core
}  // namespace interview