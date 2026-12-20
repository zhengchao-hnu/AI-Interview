#include <cassert>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "llm/llm_client.h"
#include "llm/llm_response_parser.h"

using interview::llm::LLMConfig;
using interview::llm::LLMMessage;
using interview::llm::OpenAICompatibleLLMClient;
using interview::llm::ParseEvaluation;
using interview::llm::ParseQuestions;
using interview::llm::ParseSummaryText;

namespace {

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

}  // namespace

int main() {
    TestLLMResponseParser();
    TestOpenAICompatibleLLMClient();
    return 0;
}
