#include "core/interview_orchestrator.h"

#include <stdexcept>
#include <string>
#include <utility>

namespace interview {
namespace core {

class InterviewOrchestrator::Impl {
public:
    Impl(InterviewSession& session_ref,
         ResumeParser& resume_parser_ref,
         QuestionGenerator& question_generator_ref,
         AnswerEvaluator& answer_evaluator_ref,
         SummaryGenerator& summary_generator_ref)
        : session_(session_ref),
          resume_parser_(resume_parser_ref),
          question_generator_(question_generator_ref),
          answer_evaluator_(answer_evaluator_ref),
          summary_generator_(summary_generator_ref) {}

    void ConfigureResumeInterview(const std::string& resume_path, int min_questions) {
        std::string resume_text = resume_parser_.ExtractText(resume_path);
        auto questions = question_generator_.GenerateFromResume(resume_text, min_questions);

        session_.SetResumeText(std::move(resume_text));
        session_.SetQuestions(std::move(questions));

        ResetFlowFlags();
    }

    void ConfigureDefaultInterview(int min_questions) {
        auto questions = question_generator_.GenerateDefault(min_questions);
        session_.SetQuestions(std::move(questions));

        ResetFlowFlags();
    }

    InterviewAction Start() {
        EnsureConfigured();
        ResetFlowFlags();

        return MakeAction(InterviewActionType::kSpeakIntro, session_.GetIntroPrompt());
    }

    InterviewAction ProcessCandidateAnswer(const std::string& answer) {
        EnsureConfigured();

        // 第一轮输入是候选人的自我介绍：不参与评分，直接推进到第一道技术题
        if (!intro_answer_received_) {
            intro_answer_received_ = true;
            return MakeAction(InterviewActionType::kAskQuestion, session_.GetFirstQuestion());
        }

        const bool is_followup = waiting_for_followup_answer_;

        // 调用外部注入的评分端口对当前题目进行评估
        AnswerEvaluation evaluation = answer_evaluator_.Evaluate(
            session_.GetCurrentQuestion(),
            answer,
            is_followup);

        session_.RecordAnswer(answer, evaluation, is_followup);

        // 普通主问题回答后，如果评分器建议追问，则优先进入追问分支
        if (!is_followup && session_.ShouldFollowUp()) {
            waiting_for_followup_answer_ = true;
            return MakeAction(InterviewActionType::kAskFollowUp, session_.GetFollowUpQuestion());
        }

        waiting_for_followup_answer_ = false;

        // 无需追问（或刚回答完追问），推进到下一道主问题
        std::string next_question = session_.GetNextQuestion();
        if (!next_question.empty()) {
            return MakeAction(InterviewActionType::kAskQuestion, std::move(next_question));
        }

        // 所有题目均已问完，调用总结生成端口产出总结并结束面试
        std::string summary = summary_generator_.GenerateSummary(
            session_.GetRecords(),
            session_.GetResumeText());

        return MakeAction(InterviewActionType::kFinish, std::move(summary));
    }

private:
    void EnsureConfigured() const {
        if (!session_.HasQuestions()) {
            throw std::runtime_error("Interview has not been configured with questions.");
        }
    }

    void ResetFlowFlags() {
        intro_answer_received_ = false;
        waiting_for_followup_answer_ = false;
    }

    InterviewAction MakeAction(InterviewActionType type, std::string text) const {
        InterviewAction action;
        action.type = type;
        action.text = std::move(text);
        action.question_index = session_.GetCurrentQuestionIndex();
        return action;
    }

    InterviewSession& session_;
    ResumeParser& resume_parser_;
    QuestionGenerator& question_generator_;
    AnswerEvaluator& answer_evaluator_;
    SummaryGenerator& summary_generator_;

    bool intro_answer_received_ = false;
    bool waiting_for_followup_answer_ = false;
};

InterviewOrchestrator::InterviewOrchestrator(InterviewSession& session,
                                             ResumeParser& resume_parser,
                                             QuestionGenerator& question_generator,
                                             AnswerEvaluator& answer_evaluator,
                                             SummaryGenerator& summary_generator)
    : pImpl(std::make_unique<Impl>(session,
                                   resume_parser,
                                   question_generator,
                                   answer_evaluator,
                                   summary_generator)) {}

InterviewOrchestrator::~InterviewOrchestrator() = default;

InterviewOrchestrator::InterviewOrchestrator(InterviewOrchestrator&&) noexcept = default;

InterviewOrchestrator& InterviewOrchestrator::operator=(InterviewOrchestrator&&) noexcept = default;

void InterviewOrchestrator::ConfigureResumeInterview(const std::string& resume_path,
                                                     int min_questions) {
    pImpl->ConfigureResumeInterview(resume_path, min_questions);
}

void InterviewOrchestrator::ConfigureDefaultInterview(int min_questions) {
    pImpl->ConfigureDefaultInterview(min_questions);
}

InterviewAction InterviewOrchestrator::Start() {
    return pImpl->Start();
}

InterviewAction InterviewOrchestrator::ProcessCandidateAnswer(const std::string& answer) {
    return pImpl->ProcessCandidateAnswer(answer);
}

}  // namespace core
}  // namespace interview
