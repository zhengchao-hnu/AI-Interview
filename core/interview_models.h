#pragma once

#include <string>
#include <vector>

namespace interview {
namespace core {
/**
 * @brief 面试流程所处阶段
 */
enum class InterviewStage { kNotStarted, kIntro, kQuestioning, kFollowUp, kCompleted };

/**
 * @brief 一道题目的描述
 */
struct InterviewQuestion {
    std::string question;
    std::string category = "general";
    std::string level = "intermediate";
    std::vector<std::string> key_points;
    std::vector<std::string> expected_keywords;
};

/**
 * @brief 对一道题回答的评估
 *
 */
struct AnswerEvaluation {
    int score = 0;
    std::string feedback;
    bool need_followup = false;
    std::string followup_question;
};

/**
 * @brief 一条问答记录
 *
 */
struct InterviewRecord {
    InterviewQuestion question;
    std::string answer;
    std::string timestamp;
    AnswerEvaluation evaluation;
    bool is_followup = false;
};

/**
 * @brief 一次面试报告
 *
 */
struct InterviewReport {
    std::string candidate_name;
    std::string interview_date;
    double duration_minutes = 0.0;
    int total_question = 0;
    int total_score = 0;
    double average_score = 0.0;
    std::string evaluation;
    std::string summary_text;
    std::vector<InterviewRecord> records;
};
}  // namespace core
}  // namespace interview
