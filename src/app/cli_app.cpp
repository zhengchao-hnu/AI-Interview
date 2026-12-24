#include "app/cli_app.h"

#include <ctime>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

#include "core/interview_models.h"
#include "core/interview_orchestrator.h"
#include "core/interview_session.h"
#include "core/report_builder.h"
#include "llm/llm_answer_evaluator.h"
#include "llm/llm_client.h"
#include "llm/llm_question_generator.h"
#include "llm/llm_summary_generator.h"
#include "pdf/pdf_resume_parser.h"
#include "report/json_report_writer.h"

namespace interview {
namespace app {
namespace {

/**
 * @brief 判断输入字符串是否仅包含空白字符
 * @param text 待检查的文本
 * @return true 表示为空或全空白，false 表示包含有效非空白字符
 */
bool IsBlank(const std::string& text) {
    return text.find_first_not_of(" \t\r\n") == std::string::npos;
}

/**
 * @brief 清洗文件名片段，将可能影响路径拼接的特殊字符替换为下划线
 * @param value 原始字符串（如候选人姓名）
 * @return 安全的文件名片段；输入为空时返回 "Candidate"
 */
std::string SafeFilePart(std::string value) {
    if (value.empty()) {
        return "Candidate";
    }

    for (char& ch : value) {
        if (ch == ' ' || ch == '/' || ch == '\\' || ch == ':') {
            ch = '_';
        }
    }

    return value;
}

/**
 * @brief 将 core 编排器返回的面试动作打印到 CLI 终端
 * @param action core 层返回的动作指令，包含动作类型、题号与展示文本
 * @note 仅负责命令行输出展示，不修改面试状态，也不触发外部 I/O 服务。
 */
void PrintAction(const core::InterviewAction& action) {
    std::cout << "\n";

    switch (action.type) {
        case core::InterviewActionType::kSpeakIntro:
            std::cout << "[开场] " << action.text << "\n";
            break;
        case core::InterviewActionType::kAskQuestion:
            std::cout << "[提问 #" << (action.question_index + 1) << "] " << action.text << "\n";
            break;
        case core::InterviewActionType::kAskFollowUp:
            std::cout << "[追问 #" << (action.question_index + 1) << "] " << action.text << "\n";
            break;
        case core::InterviewActionType::kFinish:
            std::cout << "[总结]\n" << action.text << "\n";
            break;
        case core::InterviewActionType::kNone:
            break;
    }
}

}  // namespace

class CliApp::Impl {
public:
    explicit Impl(config::AppConfig app_config) : config_(std::move(app_config)) {}

    /**
     * @brief 直接装配真实业务端口并执行 CLI 面试闭环
     * @param resume_path PDF 简历路径；为空时使用默认面试模式
     * @param candidate_name 候选人姓名
     * @param min_questions 最少题目数量
     * @return 进程退出码（正常返回 0）
     */
    int Run(const std::string& resume_path,
            const std::string& candidate_name,
            int min_questions) {
        if (min_questions <= 0) {
            throw std::runtime_error("min_questions must be positive");
        }

        const std::string effective_name = candidate_name.empty() ? "Candidate" : candidate_name;

        // 1. 直接在 CLI 应用层装配真实端口（暂不引入 InterviewRuntime 层）
        core::InterviewSession session(effective_name);
        pdf::PdfResumeParser resume_parser;
        llm::OpenAICompatibleLLMClient llm_client(config_.ToLLMConfig());
        llm::LLMQuestionGenerator question_generator(llm_client);
        llm::LLMAnswerEvaluator answer_evaluator(llm_client);
        llm::LLMSummaryGenerator summary_generator(llm_client);

        core::InterviewOrchestrator orchestrator(session,
                                                 resume_parser,
                                                 question_generator,
                                                 answer_evaluator,
                                                 summary_generator);

        // 2. 配置面试题库（简历驱动或默认通用题库）
        std::cout << ">>> 候选人: " << session.GetCandidateName() << " | 模型: " << config_.llm_model << " <<<\n";
        if (resume_path.empty()) {
            std::cout << "正在生成默认面试题（至少 " << min_questions << " 题）...\n";
            orchestrator.ConfigureDefaultInterview(min_questions);
        } else {
            std::cout << "正在解析 PDF 简历并生成定制面试题: " << resume_path << " ...\n";
            orchestrator.ConfigureResumeInterview(resume_path, min_questions);
        }

        // 3. 启动单步状态机并进入命令行问答循环
        core::InterviewAction action = orchestrator.Start();
        PrintAction(action);

        std::string summary_text;
        while (action.type != core::InterviewActionType::kFinish) {
            std::cout << "\n候选人 (" << session.GetCandidateName() << ") > " << std::flush;
            std::string answer;
            if (!std::getline(std::cin, answer)) {
                throw std::runtime_error("failed to read candidate answer");
            }

            if (IsBlank(answer)) {
                std::cout << "(请输入非空回答，或按 Ctrl+D 退出)\n";
                continue;
            }

            const std::size_t prev_records = session.GetRecords().size();
            action = orchestrator.ProcessCandidateAnswer(answer);

            if (session.GetRecords().size() > prev_records) {
                const auto& latest = session.GetRecords().back();
                std::cout << "  -> [实时评分 " << latest.timestamp << "] 得分: " << latest.evaluation.score << " | "
                          << latest.evaluation.feedback << "\n";
            }

            if (action.type == core::InterviewActionType::kFinish) {
                summary_text = action.text;
            }

            PrintAction(action);
        }

        // 4. 构建结构化报告并落盘为 JSON 文件
        const core::ReportBuilder report_builder;
        const core::InterviewReport report_data =
            report_builder.BuildReport(session, std::move(summary_text), std::time(nullptr));

        const std::filesystem::path report_dir =
            config_.report_output_dir.empty() ? std::filesystem::path("reports")
                                              : std::filesystem::path(config_.report_output_dir);
        const std::filesystem::path output_path =
            report_dir / (SafeFilePart(effective_name) + "_cli_interview_report.json");

        report::JsonReportWriter report_writer;
        const std::string written_path = report_writer.WriteReport(report_data, output_path.string());

        std::cout << "\nReport written to: " << written_path << "\n";
        return 0;
    }

private:
    config::AppConfig config_;
};

CliApp::CliApp(config::AppConfig config) : pImpl(std::make_unique<Impl>(std::move(config))) {}

CliApp::~CliApp() = default;

CliApp::CliApp(CliApp&&) noexcept = default;

CliApp& CliApp::operator=(CliApp&&) noexcept = default;

int CliApp::Run(const std::string& resume_path,
                const std::string& candidate_name,
                int min_questions) {
    if (!pImpl) {
        throw std::logic_error("CliApp used after move.");
    }

    return pImpl->Run(resume_path, candidate_name, min_questions);
}

}  // namespace app
}  // namespace interview
