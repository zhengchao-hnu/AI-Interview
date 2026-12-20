#pragma once

#include <llm/llm_config.h>

#include <memory>
#include <string>
#include <vector>

namespace interview {
namespace llm {
namespace {
struct LLMMessage {
    std::string role;
    std::string content;
};
}  // namespace

/**
 * @brief 大模型客户端抽象接口
 *
 */
class LLMClient {
public:
    virtual ~LLMClient() = default;

    virtual std::string SendMessage(const std::string& message, const std::string& system_prompt) = 0;

    virtual std::string SendConversation(const std::vector<LLMMessage> messages) = 0;
};

/**
 * @brief OpenAI兼容大模型实现
 *
 */
class OpenAICompatibleLLMClient final : public LLMClient {
public:
    explicit OpenAICompatibleLLMClient(LLMConfig& llm_config);
    ~OpenAICompatibleLLMClient() override;

    OpenAICompatibleLLMClient(const OpenAICompatibleLLMClient&) = delete;
    OpenAICompatibleLLMClient& operator=(const OpenAICompatibleLLMClient&) = delete;

    OpenAICompatibleLLMClient(OpenAICompatibleLLMClient&&) noexcept;
    OpenAICompatibleLLMClient& operator=(OpenAICompatibleLLMClient&&) noexcept;

    std::string SendMessage(const std::string& message, const std::string& system_prompt) override;

    std::string SendConversation(const std::vector<LLMMessage> messages) override;

private:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
};

}  // namespace llm
}  // namespace interview
