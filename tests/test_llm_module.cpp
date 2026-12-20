#include <cassert>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "llm/llm_answer_evaluator.h"
#include "llm/llm_client.h"
#include "llm/llm_question_generator.h"
#include "llm/llm_response_parser.h"
#include "llm/llm_summary_generator.h"

using interview::core::InterviewQuestion;
using interview::core::InterviewRecord;
using interview::llm::LLMAnswerEvaluator;
using interview::llm::LLMClient;
using interview::llm::LLMConfig;
using interview::llm::LLMMessage;
using interview::llm::LLMQuestionGenerator;
using interview::llm::LLMSummaryGenerator;
using interview::llm::OpenAICompatibleLLMClient;
using interview::llm::ParseEvaluation;
using interview::llm::ParseQuestions;
using interview::llm::ParseSummaryText;

namespace {

class MockLLMClient final : public LLMClient {
public:
    std::string next_response;
    bool should_throw = false;
    int call_count = 0;
    std::string last_message;
    std::string last_system_prompt;

    std::string SendMessage(const std::string& message, const std::string& system_prompt) override {
        ++call_count;
        last_message = message;
        last_system_prompt = system_prompt;
        if (should_throw) {
            throw std::runtime_error("mock network error");
        }
        return next_response;
    }

    std::string SendConversation(const std::vector<LLMMessage> messages) override {
        ++call_count;
        if (!messages.empty()) {
            last_message = messages.back().content;
        }
        if (should_throw) {
            throw std::runtime_error("mock network error");
        }
        return next_response;
    }
};

void TestLLMResponseParser() {
    // 1. 解析 Markdown 包裹的题目数组
    const std::string questions_raw = R"(
以下是生成的面试题：
```json
[
  {
    "question": "请解释 RAII 的核心原理。",
    "category": "C++基础",
    "level": "intermediate",
    "key_points": ["构造函数获取资源", "析构函数释放资源"],
    "expected_keywords": ["unique_ptr", "异常安全"]
  },
  {
    "question": ""
  }
]
```
)";
    const auto questions = ParseQuestions(questions_raw);
    assert(questions.size() == 1);
    assert(questions[0].question == "请解释 RAII 的核心原理。");
    assert(questions[0].category == "C++基础");
    assert(questions[0].level == "intermediate");
    assert(questions[0].key_points.size() == 2);
    assert(questions[0].expected_keywords.size() == 2);

    // 2. 非法题目响应抛异常
    bool threw_invalid_questions = false;
    try {
        (void)ParseQuestions("no json here");
    } catch (const std::runtime_error&) {
        threw_invalid_questions = true;
    }
    assert(threw_invalid_questions);

    // 3. 解析评分结果：分数越界裁剪与 null 追问字段容错
    const auto eval = ParseEvaluation(
        R"({"score": 120, "feedback": "回答准确", "need_followup": true, "followup_question": null})");
    assert(eval.score == 100);
    assert(eval.feedback == "回答准确");
    assert(!eval.need_followup);
    assert(eval.followup_question.empty());

    const auto eval_low = ParseEvaluation(
        R"({"score": -10, "feedback": "偏弱", "need_followup": true, "followup_question": "请举例说明"})");
    assert(eval_low.score == 0);
    assert(eval_low.need_followup);
    assert(eval_low.followup_question == "请举例说明");

    // 4. 解析总结：JSON 格式化拼接与纯文本回退
    const auto summary_json = ParseSummaryText(
        R"({"summary": "基础扎实", "recommendation": "建议录用", "hiring_level": "高级工程师"})");
    assert(summary_json.find("基础扎实") != std::string::npos);
    assert(summary_json.find("录用建议：建议录用") != std::string::npos);
    assert(summary_json.find("建议级别：高级工程师") != std::string::npos);

    const auto summary_plain = ParseSummaryText("候选人表现良好。");
    assert(summary_plain == "候选人表现良好。");
}

void TestOpenAICompatibleLLMClient() {
    // 1. 编译期校验：PImpl 封装与特殊成员函数约束
    static_assert(!std::is_copy_constructible_v<OpenAICompatibleLLMClient>,
                  "OpenAICompatibleLLMClient should not be copy-constructible");
    static_assert(!std::is_copy_assignable_v<OpenAICompatibleLLMClient>,
                  "OpenAICompatibleLLMClient should not be copy-assignable");
    static_assert(std::is_nothrow_move_constructible_v<OpenAICompatibleLLMClient>,
                  "OpenAICompatibleLLMClient should be nothrow move-constructible");
    static_assert(std::is_nothrow_move_assignable_v<OpenAICompatibleLLMClient>,
                  "OpenAICompatibleLLMClient should be nothrow move-assignable");
    static_assert(sizeof(OpenAICompatibleLLMClient) == 2 * sizeof(void*),
                  "PImpl OpenAICompatibleLLMClient should only hold vptr + unique_ptr");

    // 2. 参数与配置校验（离线，不发起真实网络请求）
    LLMConfig empty_config;
    OpenAICompatibleLLMClient client(empty_config);

    bool threw_empty_message = false;
    try {
        (void)client.SendMessage("", "");
    } catch (const std::invalid_argument&) {
        threw_empty_message = true;
    }
    assert(threw_empty_message);

    bool threw_empty_conversation = false;
    try {
        std::vector<LLMMessage> empty_messages;
        (void)client.SendConversation(empty_messages);
    } catch (const std::invalid_argument&) {
        threw_empty_conversation = true;
    }
    assert(threw_empty_conversation);

    bool threw_empty_model = false;
    try {
        (void)client.SendMessage("hello", "system");
    } catch (const std::invalid_argument&) {
        threw_empty_model = true;
    }
    assert(threw_empty_model);

    bool threw_conv_empty_model = false;
    try {
        std::vector<LLMMessage> msgs = {{"user", "hello"}};
        (void)client.SendConversation(msgs);
    } catch (const std::invalid_argument&) {
        threw_conv_empty_model = true;
    }
    assert(threw_conv_empty_model);

    LLMConfig no_url_config;
    no_url_config.model = "gpt-4o-mini";
    OpenAICompatibleLLMClient client_no_url(no_url_config);

    bool threw_empty_url = false;
    try {
        (void)client_no_url.SendMessage("hello", "");
    } catch (const std::invalid_argument&) {
        threw_empty_url = true;
    }
    assert(threw_empty_url);

    // 3. 移动语义与 moved-from 防护校验
    OpenAICompatibleLLMClient moved_client(std::move(client_no_url));
    bool threw_moved_from = false;
    try {
        (void)client_no_url.SendMessage("hello", "");
    } catch (const std::logic_error&) {
        threw_moved_from = true;
    }
    assert(threw_moved_from);
    (void)moved_client;
}

void TestLLMAdapters() {
    // 1. 编译期校验：三个适配器的 PImpl 与移动语义约束
    static_assert(!std::is_copy_constructible_v<LLMQuestionGenerator>);
    static_assert(std::is_nothrow_move_constructible_v<LLMQuestionGenerator>);
    static_assert(sizeof(LLMQuestionGenerator) == 2 * sizeof(void*));

    static_assert(!std::is_copy_constructible_v<LLMAnswerEvaluator>);
    static_assert(std::is_nothrow_move_constructible_v<LLMAnswerEvaluator>);
    static_assert(sizeof(LLMAnswerEvaluator) == 2 * sizeof(void*));

    static_assert(!std::is_copy_constructible_v<LLMSummaryGenerator>);
    static_assert(std::is_nothrow_move_constructible_v<LLMSummaryGenerator>);
    static_assert(sizeof(LLMSummaryGenerator) == 2 * sizeof(void*));

    // 2. LLMQuestionGenerator
    {
        MockLLMClient mock;
        mock.next_response = R"([{"question":"什么是虚函数表？","category":"C++","level":"intermediate"}])";
        LLMQuestionGenerator generator(mock);

        const auto from_resume = generator.GenerateFromResume("熟悉 C++17 与 Linux", 2);
        assert(from_resume.size() == 1);
        assert(from_resume[0].question == "什么是虚函数表？");
        assert(mock.last_message.find("熟悉 C++17 与 Linux") != std::string::npos);
        assert(mock.last_system_prompt.find("2") != std::string::npos);

        const auto defaults = generator.GenerateDefault(1);
        assert(defaults.size() == 1);
        assert(mock.last_message.find("C++17") != std::string::npos);

        bool threw_non_positive = false;
        try {
            (void)generator.GenerateDefault(0);
        } catch (const std::runtime_error&) {
            threw_non_positive = true;
        }
        assert(threw_non_positive);
    }

    // 3. LLMAnswerEvaluator
    {
        MockLLMClient mock;
        LLMAnswerEvaluator evaluator(mock);

        InterviewQuestion q;
        q.question = "解释 RAII";
        q.category = "C++基础";
        q.level = "intermediate";
        q.key_points = {"资源生命周期绑定"};
        q.expected_keywords = {"unique_ptr"};

        mock.next_response =
            R"({"score": 82, "feedback": "不错", "need_followup": true, "followup_question": "谈谈异常安全"})";
        const auto eval_main = evaluator.Evaluate(q, "利用析构函数自动释放资源", false);
        assert(eval_main.score == 82);
        assert(eval_main.need_followup);
        assert(eval_main.followup_question == "谈谈异常安全");
        assert(mock.last_message.find("unique_ptr") != std::string::npos);

        // 追问回答即使 LLM 返回 need_followup=true，也应强制置为 false
        const auto eval_followup = evaluator.Evaluate(q, "栈展开时会调用析构", true);
        assert(eval_followup.score == 82);
        assert(!eval_followup.need_followup);
        assert(eval_followup.followup_question.empty());
        assert(mock.last_system_prompt.find("need_followup 必须为 false") != std::string::npos);

        // 网络异常或解析失败时返回默认 50 分兜底
        mock.should_throw = true;
        const auto eval_fallback = evaluator.Evaluate(q, "回答", false);
        assert(eval_fallback.score == 50);
        assert(!eval_fallback.need_followup);
    }

    // 4. LLMSummaryGenerator
    {
        MockLLMClient mock;
        LLMSummaryGenerator summary_gen(mock);

        const std::vector<InterviewRecord> empty_records;
        const auto empty_summary = summary_gen.GenerateSummary(empty_records, "");
        assert(empty_summary == "本次面试暂无回答记录，无法生成完整总结。");
        assert(mock.call_count == 0);

        InterviewRecord rec;
        rec.question.question = "解释 RAII";
        rec.answer = "构造获取，析构释放";
        rec.evaluation.score = 90;
        rec.evaluation.feedback = "清晰准确";
        rec.is_followup = false;

        mock.next_response = R"({"summary": "整体优秀", "recommendation": "录用", "hiring_level": "中级"})";
        const auto summary = summary_gen.GenerateSummary({rec}, "3年 C++ 后端经验");
        assert(mock.call_count == 1);
        assert(mock.last_message.find("3年 C++ 后端经验") != std::string::npos);
        assert(mock.last_message.find("解释 RAII") != std::string::npos);
        assert(summary.find("整体优秀") != std::string::npos);
        assert(summary.find("录用建议：录用") != std::string::npos);
        assert(summary.find("建议级别：中级") != std::string::npos);
    }
}

}  // namespace

int main() {
    TestLLMResponseParser();
    TestOpenAICompatibleLLMClient();
    TestLLMAdapters();
    return 0;
}
