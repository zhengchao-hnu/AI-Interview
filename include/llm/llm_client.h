#pragma once

#include <llm/llm_config.h>

#include <memory>
#include <string>
#include <vector>

namespace interview {
namespace llm {

struct LLMMessage {
    std::string role;
    std::string content;
};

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
    /**
     * @brief 构造 OpenAI 兼容大模型客户端
     * @param llm_config 大模型连接与推理参数配置（内部按值保存）
     */
    explicit OpenAICompatibleLLMClient(const LLMConfig& llm_config);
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
