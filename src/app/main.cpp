#include <cstdlib>
#include <exception>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "core/interview_models.h"
#include "core/interview_orchestrator.h"
#include "core/interview_ports.h"
#include "core/interview_session.h"

namespace {

using interview::core::AnswerEvaluation;
using interview::core::AnswerEvaluator;
using interview::core::InterviewAction;
using interview::core::InterviewActionType;
using interview::core::InterviewOrchestrator;
using interview::core::InterviewQuestion;
using interview::core::InterviewRecord;
using interview::core::InterviewSession;
using interview::core::QuestionGenerator;
using interview::core::ResumeParser;
using interview::core::SummaryGenerator;

// ============================================================================
// 1. 定义四个 Mock 端口实现（替代真实的 PDF 解析器与大模型客户端）
// ============================================================================

class MockResumeParser final : public ResumeParser {
public:
    std::string ExtractText(const std::string& resume_path) override {
        return "[Mock简历内容] 候选人简历路径: " + resume_path +
               " | 核心技能: C++17, PImpl, RAII, STL, 多线程并发网络服务";
    }
};

class MockQuestionGenerator final : public QuestionGenerator {
public:
    std::vector<InterviewQuestion> GenerateFromResume(const std::string& resume_text,
                                                      int min_questions) override {
        auto questions = GenerateDefault(min_questions);
        if (!resume_text.empty() && !questions.empty()) {
            questions.front().question =
                "看到你简历中提到 C++17 与 PImpl，请结合项目讲讲为什么要用 PImpl 以及它对特殊成员函数的影响？";
            questions.front().category = "简历项目深挖";
            questions.front().expected_keywords = {"编译防火墙", "unique_ptr", "析构"};
        }
        return questions;
    }

    std::vector<InterviewQuestion> GenerateDefault(int min_questions) override {
        if (min_questions <= 0) {
            throw std::runtime_error("min_questions must be positive.");
        }

        std::vector<InterviewQuestion> seed = {
            {"请解释 C++ 中 RAII 的核心思想，并举一个标准库中的实际例子。",
             "C++基础",
             "intermediate",
             {"资源绑定生命周期", "析构释放"},
             {"析构", "unique_ptr", "lock_guard"}},
            {"std::vector 扩容时底层会发生什么？为什么会导致迭代器失效？",
             "STL容器",
             "intermediate",
             {"重新分配连续内存", "移动/拷贝元素"},
             {"内存", "移动", "失效"}},
            {"多线程环境下如何避免数据竞争（Data Race）？请说明常见手段。",
             "并发编程",
             "intermediate",
             {"互斥锁", "原子操作"},
             {"mutex", "atomic", "锁"}},
        };

        while (static_cast<int>(seed.size()) < min_questions) {
            seed.push_back({"请分享一次你在 C++ 项目中排查内存或崩溃问题的经历。",
                            "工程实践",
                            "intermediate",
                            {"定位工具", "复现与验证"},
                            {"asan", "gdb", "日志"}});
        }
        seed.resize(static_cast<std::size_t>(min_questions));
        return seed;
    }
};

class MockAnswerEvaluator final : public AnswerEvaluator {
public:
    AnswerEvaluation Evaluate(const InterviewQuestion& question,
                              const std::string& answer,
                              bool is_followup) override {
        AnswerEvaluation eval;

        int matched_keywords = 0;
        for (const auto& kw : question.expected_keywords) {
            if (answer.find(kw) != std::string::npos) {
                ++matched_keywords;
            }
        }

        // Mock 评分规则：结合回答长度与关键词命中数打分
        if (answer.size() < 25U && matched_keywords == 0) {
            eval.score = 58;
            eval.feedback = "回答偏简略，尚未触及核心机制。";
        } else if (matched_keywords >= 2 || answer.size() >= 60U) {
            eval.score = 88;
            eval.feedback = "回答清晰扎实，关键知识点覆盖到位。";
        } else {
            eval.score = 75;
            eval.feedback = "方向正确，但细节还可以进一步展开。";
        }

        // 若是主问题且回答较短（< 45 字节），触发一次追问以演示追问分支
        if (!is_followup && answer.size() < 45U) {
            eval.need_followup = true;
            eval.followup_question =
                "围绕【" + question.category + "】，能否再补充一个具体的代码场景或底层细节？";
        }

        return eval;
    }
};

class MockSummaryGenerator final : public SummaryGenerator {
public:
    std::string GenerateSummary(const std::vector<InterviewRecord>& records,
                                const std::string& resume_text) override {
        std::ostringstream oss;
        oss << "==================== Mock 面试总结报告 ====================\n";
        if (!resume_text.empty()) {
            oss << "简历背景：" << resume_text << "\n";
        }
        oss << "计分回答总数：" << records.size() << " 条\n";

        int total = 0;
        for (std::size_t i = 0; i < records.size(); ++i) {
            const auto& rec = records[i];
            total += rec.evaluation.score;
            oss << "  " << (i + 1) << ". [" << rec.timestamp << "] "
                << (rec.is_followup ? "[追问] " : "[主问题] ")
                << "《" << rec.question.category << "》"
                << " 得分: " << rec.evaluation.score
                << " | 点评: " << rec.evaluation.feedback << "\n";
        }

        if (!records.empty()) {
            double avg = static_cast<double>(total) / static_cast<double>(records.size());
            oss << "累计总分：" << total << " | 平均分：" << avg << "\n";
        }
        oss << "===========================================================";
        return oss.str();
    }
};

// ============================================================================
// 2. CLI 终端展示与命令行参数辅助函数
// ============================================================================

struct CliOptions {
    std::string candidate_name = "Alice";
    std::string resume_path;
    int min_questions = 2;
    bool auto_demo = false;
};

CliOptions ParseArgs(int argc, char* argv[]) {
    CliOptions opts;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--name" && i + 1 < argc) {
            opts.candidate_name = argv[++i];
        } else if (arg == "--resume" && i + 1 < argc) {
            opts.resume_path = argv[++i];
        } else if (arg == "--questions" && i + 1 < argc) {
            opts.min_questions = std::stoi(argv[++i]);
        } else if (arg == "--demo") {
            opts.auto_demo = true;
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "用法: " << argv[0]
                      << " [--name 姓名] [--resume 假简历路径] [--questions 题数] [--demo]\n"
                      << "  --demo : 自动输入预设回答，一键直观演示『开场->追问->下一题->总结』全流程\n";
            std::exit(0);
        } else {
            throw std::runtime_error("未知或残缺参数: " + arg);
        }
    }
    return opts;
}

void PrintAction(const InterviewAction& action) {
    std::cout << "\n";
    switch (action.type) {
        case InterviewActionType::kSpeakIntro:
            std::cout << "面试官 [开场] > " << action.text << "\n";
            break;
        case InterviewActionType::kAskQuestion:
            std::cout << "面试官 [提问 #" << (action.question_index + 1) << "] > " << action.text << "\n";
            break;
        case InterviewActionType::kAskFollowUp:
            std::cout << "面试官 [追问 #" << (action.question_index + 1) << "] > " << action.text << "\n";
            break;
        case InterviewActionType::kFinish:
            std::cout << "\n" << action.text << "\n";
            break;
        case InterviewActionType::kNone:
            break;
    }
}

}  // namespace

// ============================================================================
// 3. 主函数：手动依赖装配 + CLI 事件循环驱动 Orchestrator 状态机
// ============================================================================

int main(int argc, char* argv[]) {
    try {
        const CliOptions options = ParseArgs(argc, argv);

        // 第一步：在栈上直接创建状态容器与四个 Mock 端口对象（暂不引入 Runtime）
        InterviewSession session(options.candidate_name);
        MockResumeParser resume_parser;
        MockQuestionGenerator question_generator;
        MockAnswerEvaluator answer_evaluator;
        MockSummaryGenerator summary_generator;

        // 第二步：通过构造函数依赖注入（DI）组装编排器
        InterviewOrchestrator orchestrator(session,
                                           resume_parser,
                                           question_generator,
                                           answer_evaluator,
                                           summary_generator);

        // 第三步：根据是否提供简历路径配置面试题目
        if (options.resume_path.empty()) {
            orchestrator.ConfigureDefaultInterview(options.min_questions);
        } else {
            orchestrator.ConfigureResumeInterview(options.resume_path, options.min_questions);
        }

        std::cout << ">>> 候选人: " << session.GetCandidateName()
                  << " | 模式: Mock CLI 直连编排器 <<<\n";

        // 第四步：启动状态机，拿到开场白动作
        InterviewAction action = orchestrator.Start();
        PrintAction(action);

        // 预设的自动演示回答：故意让第 1 题答得很短以触发追问，第 2 题详细作答直接过关
        const std::vector<std::string> demo_answers = {
            "你好，我是学习 C++ 架构的候选人，熟悉现代 C++ 与 Linux 开发。",
            "RAII 就是用对象管资源。",
            "比如 std::unique_ptr 和 std::lock_guard，在构造时获取资源，在析构函数中自动释放，异常安全。",
            "std::vector 容量不足时会重新分配更大的连续内存，把旧元素移动或拷贝过去并释放旧空间，原地址改变所以迭代器失效。",
            "多线程可以用 std::mutex 配合 std::lock_guard 加锁保护临界区，或者用 std::atomic 做无锁原子计数。",
        };
        std::size_t demo_idx = 0;

        // 第五步：由外层 CLI 掌握 while 主循环，每拿到一句输入就推进一步 Orchestrator
        while (action.type != InterviewActionType::kFinish) {
            std::cout << "\n候选人 (" << session.GetCandidateName() << ") > ";
            std::string answer;

            if (options.auto_demo) {
                answer = demo_idx < demo_answers.size()
                             ? demo_answers[demo_idx++]
                             : "我会结合日志与 ASan 定位并补充回归测试验证修复。";
                std::cout << answer << "\n";
            } else {
                if (!std::getline(std::cin, answer)) {
                    std::cout << "\n[检测到输入结束，退出面试]\n";
                    return 0;
                }
                if (answer.empty()) {
                    std::cout << "(请输入非空回答，或按 Ctrl+D 退出)\n";
                    continue;
                }
            }

            const std::size_t prev_records = session.GetRecords().size();

            // 核心单步推进：输入候选人回答 -> 返回下一步动作指令
            action = orchestrator.ProcessCandidateAnswer(answer);

            // 如果本轮产生了新的评分记录，顺便打印实时评分与 MakeTimestamp() 生成的时间戳
            if (session.GetRecords().size() > prev_records) {
                const auto& latest = session.GetRecords().back();
                std::cout << "  -> [实时记录 " << latest.timestamp << "] 本次得分: "
                          << latest.evaluation.score << " | " << latest.evaluation.feedback << "\n";
            }

            PrintAction(action);
        }

        return 0;
    } catch (const std::exception& e) {
        std::cerr << "运行出错: " << e.what() << "\n";
        return 1;
    }
}
