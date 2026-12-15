#pragma once

#include <ctime>
#include <memory>
#include <string>
#include <vector>

#include "core/interview_models.h"

namespace interview {
namespace core {

/**
 * @brief InterviewSession 是一次面试的状态容器
 * @note 主要负责：题目列表、当前题号、回答记录、追问状态、候选人信息
 *       不会做：PDF 解析、LLM 调用、音频、网络或报告落盘
 */
class InterviewSession {
public:
    explicit InterviewSession(std::string candidate_name = "Candidate");
    ~InterviewSession();

    InterviewSession(const InterviewSession&) = delete;
    InterviewSession& operator=(const InterviewSession&) = delete;
    InterviewSession(InterviewSession&&) noexcept;
    InterviewSession& operator=(InterviewSession&&) noexcept;

    /**
     * @brief 保存题目并重置会话进度
     */
    void SetQuestions(std::vector<InterviewQuestion> questions);

    /**
     * @brief 保存简历纯文本
     */
    void SetResumeText(std::string resume_text);

    /**
     * @brief 获取开场白提示文本
     */
    std::string GetIntroPrompt() const;

    /**
     * @brief 获取第一道题，并进入正式提问阶段
     */
    std::string GetFirstQuestion();

    /**
     * @brief 推进到下一道题；若无下一题则标记完成并返回空字符串
     */
    std::string GetNextQuestion();

    /**
     * @brief 获取并消费当前待发送的追问（调用后清空内部追问缓存）
     */
    std::string GetFollowUpQuestion();

    /**
     * @brief 记录候选人的一次回答与评分结果
     */
    void RecordAnswer(const std::string& answer,
                      const AnswerEvaluation& answer_evaluation,
                      bool is_followup = false);

    /**
     * @brief 判断当前是否有待发送的追问
     */
    bool ShouldFollowUp() const;

    /**
     * @brief 判断面试是否已完成
     */
    bool IsComplete() const;

    /**
     * @brief 判断是否已加载题目
     */
    bool HasQuestions() const;

    /**
     * @brief 获取当前题目索引（从 0 开始）
     */
    int GetCurrentQuestionIndex() const;

    /**
     * @brief 获取最后一次回答的分数
     */
    int GetLastScore() const;

    /**
     * @brief 获取当前累计总分
     */
    int GetTotalScore() const;

    /**
     * @brief 计算面试持续时长（分钟）
     */
    double GetDurationMinutes(std::time_t now) const;

    /**
     * @brief 获取候选人姓名
     */
    const std::string& GetCandidateName() const;

    /**
     * @brief 获取简历纯文本
     */
    const std::string& GetResumeText() const;

    /**
     * @brief 获取当前题目结构（供 AnswerEvaluator 评分使用）
     */
    const InterviewQuestion& GetCurrentQuestion() const;

    /**
     * @brief 获取全部回答记录（供 SummaryGenerator / 报告生成使用）
     */
    const std::vector<InterviewRecord>& GetRecords() const;

    /**
     * @brief 获取当前面试阶段
     */
    InterviewStage GetStage() const;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

}  // namespace core
}  // namespace interview
