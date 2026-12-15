#pragma once

#include <memory>
#include <string>

#include "core/interview_ports.h"
#include "core/interview_session.h"

namespace interview {
namespace core {

/**
 * @brief Orchestrator 每处理一次输入返回的下一步动作类型
 */
enum class InterviewActionType {
    kNone,
    kSpeakIntro,
    kAskQuestion,
    kAskFollowUp,
    kFinish
};

/**
 * @brief Orchestrator 返回给外层宿主（CLI / HTTP / GUI）的动作指令
 */
struct InterviewAction {
    InterviewActionType type = InterviewActionType::kNone;
    std::string text;
    int question_index = 0;
};

/**
 * @brief 面试流程编排器：协调 Session 与各个业务端口（Ports）推进单步状态机
 */
class InterviewOrchestrator {
public:
    InterviewOrchestrator(InterviewSession& session,
                          ResumeParser& resume_parser,
                          QuestionGenerator& question_generator,
                          AnswerEvaluator& answer_evaluator,
                          SummaryGenerator& summary_generator);

    ~InterviewOrchestrator();

    InterviewOrchestrator(const InterviewOrchestrator&) = delete;
    InterviewOrchestrator& operator=(const InterviewOrchestrator&) = delete;
    InterviewOrchestrator(InterviewOrchestrator&&) noexcept;
    InterviewOrchestrator& operator=(InterviewOrchestrator&&) noexcept;

    /**
     * @brief 简历驱动模式：解析简历 -> 生成定制题目 -> 加载到 Session
     */
    void ConfigureResumeInterview(const std::string& resume_path, int min_questions);

    /**
     * @brief 默认模式：生成通用 C++ 题目 -> 加载到 Session
     */
    void ConfigureDefaultInterview(int min_questions);

    /**
     * @brief 启动面试，返回开场白动作（kSpeakIntro）
     */
    InterviewAction Start();

    /**
     * @brief 处理候选人的一次回答，推进状态机并返回下一步动作（提问 / 追问 / 结束总结）
     */
    InterviewAction ProcessCandidateAnswer(const std::string& answer);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

}  // namespace core
}  // namespace interview
