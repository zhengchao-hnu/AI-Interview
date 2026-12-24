#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

#include "app/cli_app.h"
#include "config/app_config.h"

namespace {

/**
 * @brief CLI 命令行参数解析结果
 */
struct CliOptions {
    std::string config_path;
    std::string resume_path;
    std::string candidate_name = "Candidate";
    int min_questions = 5;
};

/**
 * @brief 打印 CLI 命令行帮助信息与可用环境变量说明
 * @param program_name 可执行程序名称（通常为 argv[0]）
 */
void PrintUsage(const char* program_name) {
    std::cout << "Usage:\n"
              << "  " << program_name << " [--config path] [--resume path] [--name candidate] [--questions n]\n\n"
              << "Options:\n"
              << "  --config path      指定配置文件路径（默认读取 config/app.local.env）\n"
              << "  --resume path      指定 PDF 简历路径（省略时使用默认通用面试题）\n"
              << "  --name candidate   指定候选人姓名（默认 Candidate）\n"
              << "  --questions n      指定最少面试题目数量（默认 5，必须为正整数）\n"
              << "  -h, --help         打印本帮助信息\n\n"
              << "Default config file:\n"
              << "  config/app.local.env (template: config/app.example.env)\n\n"
              << "Environment variables (used when config file is absent):\n"
              << "  AI_INTERVIEW_LLM_API_URL          (required)\n"
              << "  AI_INTERVIEW_LLM_API_KEY          (required)\n"
              << "  AI_INTERVIEW_LLM_MODEL            (required)\n"
              << "  AI_INTERVIEW_LLM_TEMPERATURE      (optional, default: 0.2)\n"
              << "  AI_INTERVIEW_LLM_MAX_TOKENS       (optional, default: 2048)\n"
              << "  AI_INTERVIEW_LLM_TIMEOUT_SECONDS  (optional, default: 60)\n"
              << "  AI_INTERVIEW_REPORT_DIR           (optional, default: reports)\n";
}

/**
 * @brief 严格解析命令行中的正整数参数
 * @param raw_value 原始命令行参数字符串
 * @param option_name 参数名（用于报错提示）
 * @return 解析后的正整数值
 * @throws std::runtime_error 当参数不是合法正整数时抛出
 */
int ParsePositiveArg(const std::string& raw_value, const char* option_name) {
    std::size_t parsed_len = 0;
    int value = 0;
    try {
        value = std::stoi(raw_value, &parsed_len);
    } catch (const std::exception&) {
        throw std::runtime_error(std::string(option_name) + " must be a positive integer: " + raw_value);
    }

    if (parsed_len != raw_value.size() || value <= 0) {
        throw std::runtime_error(std::string(option_name) + " must be a positive integer: " + raw_value);
    }

    return value;
}

/**
 * @brief 解析命令行参数
 * @param argc 参数个数
 * @param argv 参数数组
 * @return 解析后的命令行选项结构体
 * @throws std::runtime_error 当参数未知、缺失参数值或数值非法时抛出
 */
CliOptions ParseArgs(int argc, char* argv[]) {
    CliOptions options;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];

        if (arg == "--help" || arg == "-h") {
            PrintUsage(argv[0]);
            std::exit(0);
        }

        if (arg == "--config" && i + 1 < argc) {
            options.config_path = argv[++i];
        } else if (arg == "--resume" && i + 1 < argc) {
            options.resume_path = argv[++i];
        } else if (arg == "--name" && i + 1 < argc) {
            options.candidate_name = argv[++i];
        } else if (arg == "--questions" && i + 1 < argc) {
            options.min_questions = ParsePositiveArg(argv[++i], "--questions");
        } else {
            throw std::runtime_error("unknown or incomplete argument: " + arg);
        }
    }

    return options;
}

}  // namespace

/**
 * @brief CLI 程序主入口
 * @param argc 命令行参数个数
 * @param argv 命令行参数数组
 * @return 0 表示面试流程成功完成，非 0 表示启动或运行失败
 */
int main(int argc, char* argv[]) {
    try {
        const CliOptions options = ParseArgs(argc, argv);
        interview::config::AppConfig config = interview::config::LoadAppConfig(options.config_path);

        interview::app::CliApp app(std::move(config));
        return app.Run(options.resume_path, options.candidate_name, options.min_questions);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n\n";
        PrintUsage(argv[0]);
        return 1;
    }
}
