#include <nlohmann/json.hpp>

#include <cassert>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "core/interview_models.h"
#include "core/interview_session.h"
#include "core/report_builder.h"
#include "report/json_report_writer.h"

using interview::core::AnswerEvaluation;
using interview::core::InterviewQuestion;
using interview::core::InterviewReport;
using interview::core::InterviewSession;
using interview::core::ReportBuilder;
using interview::core::ReportWriter;
using interview::report::JsonReportWriter;

namespace {

void TestReportBuilder() {
    static_assert(!std::is_copy_constructible_v<ReportBuilder>);
    static_assert(!std::is_copy_assignable_v<ReportBuilder>);
    static_assert(std::is_nothrow_move_constructible_v<ReportBuilder>);
    static_assert(std::is_nothrow_move_assignable_v<ReportBuilder>);
    static_assert(sizeof(ReportBuilder) == sizeof(void*));

    // 1. 空记录场景
    {
        InterviewSession empty_session("EmptyCandidate");
        ReportBuilder builder;
        const std::time_t now = std::time(nullptr);
        const InterviewReport report = builder.BuildReport(empty_session, "暂无记录", now);

        assert(report.candidate_name == "EmptyCandidate");
        assert(!report.interview_date.empty());
        assert(report.total_question == 0);
        assert(report.total_score == 0);
        assert(report.average_score == 0.0);
        assert(report.evaluation.find("待提高") != std::string::npos);
        assert(report.summary_text == "暂无记录");
        assert(report.records.empty());
    }

    // 2. 正常问答与平均分/评级计算
    {
        InterviewSession session("Alice Zhang");
        InterviewQuestion q1;
        q1.question = "请解释 RAII 原则。";
        q1.category = "C++基础";
        q1.level = "intermediate";
        q1.key_points = {"构造函数获取", "析构函数释放"};
        q1.expected_keywords = {"unique_ptr", "lock_guard"};

        InterviewQuestion q2;
        q2.question = "std::vector 扩容过程？";
        q2.category = "STL";
        q2.level = "intermediate";

        session.SetQuestions({q1, q2});
        (void)session.GetFirstQuestion();

        AnswerEvaluation eval1;
        eval1.score = 90;
        eval1.feedback = "回答清晰准确。";
        eval1.need_followup = true;
        eval1.followup_question = "异常发生时如何保证释放？";
        session.RecordAnswer("利用栈对象析构自动释放资源。", eval1, false);

        (void)session.GetFollowUpQuestion();
        AnswerEvaluation eval_followup;
        eval_followup.score = 86;
        eval_followup.feedback = "补充到位。";
        session.RecordAnswer("栈展开会触发析构。", eval_followup, true);

        (void)session.GetNextQuestion();
        AnswerEvaluation eval2;
        eval2.score = 82;
        eval2.feedback = "基础扎实。";
        session.RecordAnswer("重新申请更大内存并移动/拷贝元素。", eval2, false);

        ReportBuilder builder;
        const std::time_t now = std::time(nullptr) + 90;
        const InterviewReport report = builder.BuildReport(session, "综合表现优秀。\n建议录用。", now);

        assert(report.candidate_name == "Alice Zhang");
        assert(report.total_question == 3);
        assert(report.total_score == 258);
        assert(std::abs(report.average_score - 86.0) < 1e-6);
        assert(report.duration_minutes >= 1.4 && report.duration_minutes <= 2.0);
        assert(report.evaluation.find("优秀") != std::string::npos);
        assert(report.records.size() == 3);
        assert(report.records[1].is_followup);
    }

    // 3. 移动语义与 moved-from 防护
    {
        ReportBuilder b1;
        ReportBuilder b2(std::move(b1));
        InterviewSession session("Moved");
        bool threw = false;
        try {
            (void)b1.BuildReport(session, "", std::time(nullptr));
        } catch (const std::logic_error&) {
            threw = true;
        }
        assert(threw);
        (void)b2;
    }
}

void TestJsonReportWriter() {
    static_assert(!std::is_copy_constructible_v<JsonReportWriter>);
    static_assert(!std::is_copy_assignable_v<JsonReportWriter>);
    static_assert(std::is_nothrow_move_constructible_v<JsonReportWriter>);
    static_assert(std::is_nothrow_move_assignable_v<JsonReportWriter>);
    static_assert(sizeof(JsonReportWriter) == 2 * sizeof(void*));
    static_assert(std::is_base_of_v<ReportWriter, JsonReportWriter>);

    InterviewSession session("Alice / Bob:Test");
    InterviewQuestion q1;
    q1.question = "什么是 \"PImpl\" 模式？\n有什么好处？";
    q1.category = "架构设计";
    q1.level = "senior";
    q1.key_points = {"编译防火墙", "二进制兼容"};
    q1.expected_keywords = {"unique_ptr", "Impl"};
    session.SetQuestions({q1});
    (void)session.GetFirstQuestion();

    AnswerEvaluation eval1;
    eval1.score = 88;
    eval1.feedback = "解释清楚了编译隔离。\t逻辑清晰。";
    eval1.need_followup = false;
    session.RecordAnswer("通过前向声明和智能指针隐藏实现细节。", eval1, false);

    ReportBuilder builder;
    const InterviewReport report = builder.BuildReport(session, "总结：\"表现优秀\"\n建议录用。", std::time(nullptr));

    JsonReportWriter writer;
    ReportWriter& writer_port = writer;

    const std::filesystem::path temp_dir =
        std::filesystem::temp_directory_path() / "ai_interview_test_reports";
    std::filesystem::remove_all(temp_dir);

    // 1. 指定带多级目录的输出路径（自动创建父目录并验证 JSON 内容）
    const std::filesystem::path explicit_path = temp_dir / "nested" / "report.json";
    const std::string written_path = writer_port.WriteReport(report, explicit_path.string());
    assert(written_path == explicit_path.string());
    assert(std::filesystem::exists(explicit_path));

    {
        std::ifstream ifs(explicit_path);
        assert(ifs.is_open());
        const auto parsed = nlohmann::json::parse(ifs);
        assert(parsed.at("candidate_name") == "Alice / Bob:Test");
        assert(parsed.at("total_question") == 1);
        assert(parsed.at("total_score") == 88);
        assert(std::abs(parsed.at("average_score").get<double>() - 88.0) < 1e-6);
        assert(parsed.at("summary_text") == "总结：\"表现优秀\"\n建议录用。");
        assert(parsed.at("records").is_array());
        assert(parsed.at("records").size() == 1);
        assert(parsed.at("records").at(0).at("question").at("question") == "什么是 \"PImpl\" 模式？\n有什么好处？");
        assert(parsed.at("records").at(0).at("question").at("key_points").size() == 2);
        assert(parsed.at("records").at(0).at("evaluation").at("score") == 88);
        assert(parsed.at("records").at(0).at("is_followup") == false);
    }

    // 2. 空路径时生成清洗后的默认文件名
    const std::filesystem::path prev_cwd = std::filesystem::current_path();
    std::filesystem::current_path(temp_dir);
    const std::string default_written = writer_port.WriteReport(report, "");
    std::filesystem::current_path(prev_cwd);
    assert(default_written == "Alice___Bob_Test_interview_report.json");
    assert(std::filesystem::exists(temp_dir / default_written));

    // 3. 目标路径为目录时抛出 std::runtime_error
    bool threw_open_error = false;
    try {
        (void)writer_port.WriteReport(report, temp_dir.string());
    } catch (const std::runtime_error&) {
        threw_open_error = true;
    }
    assert(threw_open_error);

    std::filesystem::remove_all(temp_dir);
}

}  // namespace

int main() {
    TestReportBuilder();
    TestJsonReportWriter();
    return 0;
}
