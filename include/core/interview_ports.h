#pragma once

#include <string>
#include <vector>

#include "core/interview_models.h"

namespace interview {
namespace core {

/**
 * @brief 简历解析接口
 *
 */
class ResumeParser {
public:
    virtual ~ResumeParser() = default;

    /**
     * @brief 从简历中提取纯文本
     *
     * @param resume_path 简历路径
     * @return 简历纯文本
     */
    virtual std::string ExtractText(const std::string& resume_path) = 0;
};

/**
 * @brief 题目生成接口
 */
class QuestionGenerator {
public:
    virtual ~QuestionGenerator() = default;

    /**
     * @brief 根据简历文本生成面试题
     *
     * @param resume_text 简历解析后的纯文本
     * @param min_questions 希望生成的最少题目数量
     * @return 面试题列表
     */
    virtual std::vector<InterviewQuestion> GenerateFromResume(const std::string& resume_text, int min_questions) = 0;

    /**
     * @brief 生成默认通用面试题
     *
     * @param min_questions 希望生成的最少题目数量
     * @return 通用题目列表，通常用于没有简历的场景
     */
    virtual std::vector<InterviewQuestion> GenerateDefault(int min_questions) = 0;
};

/**
 * @brief 答案评分接口
 */
class AnswerEvaluator {
public:
    virtual ~AnswerEvaluator() = default;

    /**
     * @brief 对候选人的一次回答进行评分
     *
     * @param question 当前问题；如果 is_followup 为 true，仍然传入追问所关联的原始题目
     * @param answer 候选人的回答文本
     * @param is_followup 当前回答是否是追问回答
     * @return 评分结果，包括分数、反馈、是否继续追问
     */
    virtual AnswerEvaluation Evaluate(const InterviewQuestion& question,
                                      const std::string& answer,
                                      bool is_followup) = 0;
};

/**
 * @brief 面试总结生成接口
 */
class SummaryGenerator {
public:
    virtual ~SummaryGenerator() = default;

    /**
     * @brief 根据所有回答记录生成面试总结
     *
     * @param records 面试过程中的全部回答记录
     * @param resume_text 简历文本，可为空；有简历时可辅助生成更贴合背景的总结
     * @return 面试总结文本，供最终展示或报告使用
     */
    virtual std::string GenerateSummary(const std::vector<InterviewRecord>& records,
                                        const std::string& resume_text) = 0;
};

/**
 * @brief 报告写入接口
 */
class ReportWriter {
public:
    virtual ~ReportWriter() = default;

    /**
     * @brief 将结构化报告写入外部存储
     *
     * @param report 核心逻辑生成的报告数据
     * @param output_path 输出路径；为空时实现类可以自行生成默认路径
     * @return 实际写入的文件路径或资源标识
     */
    virtual std::string WriteReport(const InterviewReport& report, const std::string& output_path) = 0;
};

}  // namespace core
}  // namespace interview
