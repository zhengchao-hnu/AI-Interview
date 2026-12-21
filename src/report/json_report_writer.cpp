#include "report/json_report_writer.h"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace interview {
namespace report {
namespace {

std::string MakeDefaultOutputPath(const core::InterviewReport& report) {
    std::string name = report.candidate_name.empty() ? "candidate" : report.candidate_name;

    for (char& ch : name) {
        if (ch == ' ' || ch == '/' || ch == '\\' || ch == ':') {
            ch = '_';
        }
    }

    return name + "_interview_report.json";
}

nlohmann::json QuestionToJson(const core::InterviewQuestion& question) {
    return {
        {"question", question.question},
        {"category", question.category},
        {"level", question.level},
        {"key_points", question.key_points},
        {"expected_keywords", question.expected_keywords},
    };
}

nlohmann::json EvaluationToJson(const core::AnswerEvaluation& evaluation) {
    return {
        {"score", evaluation.score},
        {"feedback", evaluation.feedback},
        {"need_followup", evaluation.need_followup},
        {"followup_question", evaluation.followup_question},
    };
}

nlohmann::json RecordToJson(const core::InterviewRecord& record) {
    return {
        {"question", QuestionToJson(record.question)},
        {"answer", record.answer},
        {"timestamp", record.timestamp},
        {"evaluation", EvaluationToJson(record.evaluation)},
        {"is_followup", record.is_followup},
    };
}

}  // namespace

class JsonReportWriter::Impl {
public:
    std::string WriteReport(const core::InterviewReport& report, const std::string& output_path) const {
        const std::string actual_path = output_path.empty() ? MakeDefaultOutputPath(report) : output_path;

        const std::filesystem::path target_path(actual_path);
        const std::filesystem::path parent_dir = target_path.parent_path();
        if (!parent_dir.empty()) {
            std::filesystem::create_directories(parent_dir);
        }

        std::ofstream file(target_path);
        if (!file.is_open()) {
            throw std::runtime_error("Failed to open output report file: " + actual_path);
        }

        file << SerializeReport(report) << "\n";
        file.flush();
        if (!file) {
            throw std::runtime_error("Failed to write output report file: " + actual_path);
        }

        return actual_path;
    }

private:
    static std::string SerializeReport(const core::InterviewReport& report) {
        nlohmann::json root;
        root["candidate_name"] = report.candidate_name;
        root["interview_date"] = report.interview_date;
        root["duration_minutes"] = report.duration_minutes;
        root["total_question"] = report.total_question;
        root["total_score"] = report.total_score;
        root["average_score"] = report.average_score;
        root["evaluation"] = report.evaluation;
        root["summary_text"] = report.summary_text;

        nlohmann::json records_json = nlohmann::json::array();
        for (const auto& record : report.records) {
            records_json.push_back(RecordToJson(record));
        }
        root["records"] = std::move(records_json);

        return root.dump(2);
    }
};

JsonReportWriter::JsonReportWriter() : pImpl(std::make_unique<Impl>()) {}

JsonReportWriter::~JsonReportWriter() = default;

JsonReportWriter::JsonReportWriter(JsonReportWriter&&) noexcept = default;

JsonReportWriter& JsonReportWriter::operator=(JsonReportWriter&&) noexcept = default;

std::string JsonReportWriter::WriteReport(const core::InterviewReport& report, const std::string& output_path) {
    if (!pImpl) {
        throw std::logic_error("JsonReportWriter used after move.");
    }
    return pImpl->WriteReport(report, output_path);
}

}  // namespace report
}  // namespace interview
