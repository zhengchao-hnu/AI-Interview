#include "llm/llm_client.h"

#include <curl/curl.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace interview {
namespace llm {
namespace {

struct CurlGlobalGuard {
    CurlGlobalGuard() {
        const CURLcode code = curl_global_init(CURL_GLOBAL_DEFAULT);
        if (code != CURLE_OK) {
            throw std::runtime_error(std::string("Failed to initialize libcurl: ") + curl_easy_strerror(code));
        }
    }

    ~CurlGlobalGuard() {
        curl_global_cleanup();
    }

    CurlGlobalGuard(const CurlGlobalGuard&) = delete;
    CurlGlobalGuard& operator=(const CurlGlobalGuard&) = delete;
};

void EnsureCurlGlobalInitialized() {
    static CurlGlobalGuard guard;
    (void)guard;
}

using CurlHandle = std::unique_ptr<CURL, decltype(&curl_easy_cleanup)>;
using CurlHeaders = std::unique_ptr<struct curl_slist, decltype(&curl_slist_free_all)>;

void AppendHeader(CurlHeaders& headers, const char* header) {
    struct curl_slist* next = curl_slist_append(headers.get(), header);
    if (next == nullptr) {
        throw std::runtime_error("Failed to append libcurl HTTP header.");
    }
    headers.release();
    headers.reset(next);
}

std::size_t WriteResponseCallback(char* ptr, std::size_t size, std::size_t nmemb, void* userdata) {
    if (ptr == nullptr || userdata == nullptr) {
        return 0;
    }

    const std::size_t total_bytes = size * nmemb;
    auto* response_body = static_cast<std::string*>(userdata);
    response_body->append(ptr, total_bytes);
    return total_bytes;
}

std::string ExtractErrorDetail(const std::string& response_body) {
    if (response_body.empty()) {
        return "empty response body";
    }

    try {
        const auto parsed = nlohmann::json::parse(response_body);
        if (parsed.contains("error") && !parsed["error"].is_null()) {
            const auto& err = parsed["error"];
            if (err.is_object() && err.contains("message") && err["message"].is_string()) {
                return err["message"].get<std::string>();
            }
            if (err.is_string()) {
                return err.get<std::string>();
            }
            return err.dump();
        }
    } catch (const nlohmann::json::exception&) {
        // Fallback to raw body snippet below if response is not JSON.
    }

    constexpr std::size_t kMaxSnippetLength = 256;
    if (response_body.size() > kMaxSnippetLength) {
        return response_body.substr(0, kMaxSnippetLength) + "...";
    }
    return response_body;
}

}  // namespace

class OpenAICompatibleLLMClient::Impl {
public:
    explicit Impl(const LLMConfig& config) : config_(config) {}

    std::string SendMessage(const std::string& message, const std::string& system_prompt) {
        if (message.empty() && system_prompt.empty()) {
            throw std::invalid_argument("message and system_prompt cannot both be empty.");
        }

        std::vector<LLMMessage> messages;
        if (!system_prompt.empty()) {
            messages.push_back(LLMMessage{"system", system_prompt});
        }
        messages.push_back(LLMMessage{"user", message});

        return SendConversation(messages);
    }

    std::string SendConversation(const std::vector<LLMMessage>& messages) {
        if (messages.empty()) {
            throw std::invalid_argument("messages cannot be empty.");
        }

        const std::string request_body = BuildRequest(messages);
        const std::string response_body = CallAPI(request_body);
        return ExtractAssistantContent(response_body);
    }

private:
    std::string BuildRequest(const std::vector<LLMMessage>& messages) const {
        if (config_.model.empty()) {
            throw std::invalid_argument("LLMConfig::model cannot be empty.");
        }

        nlohmann::json payload;
        payload["model"] = config_.model;
        payload["temperature"] = config_.temperature;
        payload["stream"] = false;
        if (config_.max_tokens > 0) {
            payload["max_tokens"] = config_.max_tokens;
        }

        nlohmann::json json_messages = nlohmann::json::array();
        for (const auto& msg : messages) {
            json_messages.push_back({
                {"role", msg.role},
                {"content", msg.content},
            });
        }
        payload["messages"] = std::move(json_messages);

        return payload.dump();
    }

    std::string CallAPI(const std::string& request_body) const {
        if (config_.api_url.empty()) {
            throw std::invalid_argument("LLMConfig::api_url cannot be empty.");
        }

        EnsureCurlGlobalInitialized();

        CurlHandle curl(curl_easy_init(), &curl_easy_cleanup);
        if (!curl) {
            throw std::runtime_error("Failed to create libcurl easy handle.");
        }

        CurlHeaders headers(nullptr, &curl_slist_free_all);
        AppendHeader(headers, "Content-Type: application/json");
        AppendHeader(headers, "Accept: application/json");
        if (!config_.api_key.empty()) {
            const std::string auth_header = "Authorization: Bearer " + config_.api_key;
            AppendHeader(headers, auth_header.c_str());
        }

        std::string response_body;
        char error_buffer[CURL_ERROR_SIZE] = {};

        const long timeout_seconds = config_.timeout_seconds > 0 ? static_cast<long>(config_.timeout_seconds) : 60L;
        const long connect_timeout = std::min(timeout_seconds, 10L);

        curl_easy_setopt(curl.get(), CURLOPT_URL, config_.api_url.c_str());
        curl_easy_setopt(curl.get(), CURLOPT_HTTPHEADER, headers.get());
        curl_easy_setopt(curl.get(), CURLOPT_POST, 1L);
        curl_easy_setopt(curl.get(), CURLOPT_POSTFIELDS, request_body.data());
        curl_easy_setopt(curl.get(), CURLOPT_POSTFIELDSIZE_LARGE, static_cast<curl_off_t>(request_body.size()));
        curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, &WriteResponseCallback);
        curl_easy_setopt(curl.get(), CURLOPT_WRITEDATA, &response_body);
        curl_easy_setopt(curl.get(), CURLOPT_TIMEOUT, timeout_seconds);
        curl_easy_setopt(curl.get(), CURLOPT_CONNECTTIMEOUT, connect_timeout);
        curl_easy_setopt(curl.get(), CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(curl.get(), CURLOPT_ERRORBUFFER, error_buffer);

        const CURLcode res = curl_easy_perform(curl.get());
        if (res != CURLE_OK) {
            std::string message = std::string("libcurl request failed: ") + curl_easy_strerror(res);
            if (error_buffer[0] != '\0') {
                message += std::string(" (") + error_buffer + ")";
            }
            throw std::runtime_error(message);
        }

        long http_status = 0;
        curl_easy_getinfo(curl.get(), CURLINFO_RESPONSE_CODE, &http_status);
        if (http_status < 200 || http_status >= 300) {
            throw std::runtime_error("LLM API request failed with HTTP status " + std::to_string(http_status) + ": " +
                                     ExtractErrorDetail(response_body));
        }

        return response_body;
    }

    std::string ExtractAssistantContent(const std::string& response_body) const {
        nlohmann::json parsed;
        try {
            parsed = nlohmann::json::parse(response_body);
        } catch (const nlohmann::json::parse_error& e) {
            throw std::runtime_error(std::string("Failed to parse LLM API JSON response: ") + e.what());
        }

        if (parsed.contains("error") && !parsed["error"].is_null()) {
            throw std::runtime_error("LLM API returned error: " + ExtractErrorDetail(response_body));
        }

        if (!parsed.contains("choices") || !parsed["choices"].is_array() || parsed["choices"].empty()) {
            throw std::runtime_error("LLM API response missing non-empty 'choices' array.");
        }

        const auto& first_choice = parsed["choices"].at(0);
        if (!first_choice.is_object()) {
            throw std::runtime_error("LLM API response 'choices[0]' is not an object.");
        }

        if (first_choice.contains("message") && first_choice["message"].is_object()) {
            const auto& message = first_choice["message"];
            if (message.contains("content")) {
                const auto& content = message["content"];
                if (content.is_string()) {
                    return content.get<std::string>();
                }
                if (content.is_array()) {
                    std::string combined;
                    for (const auto& part : content) {
                        if (part.is_object() && part.contains("text") && part["text"].is_string()) {
                            combined += part["text"].get<std::string>();
                        }
                    }
                    if (!combined.empty()) {
                        return combined;
                    }
                }
            }
        }

        if (first_choice.contains("text") && first_choice["text"].is_string()) {
            return first_choice["text"].get<std::string>();
        }

        throw std::runtime_error("LLM API response missing assistant content.");
    }

    LLMConfig config_;
};

OpenAICompatibleLLMClient::OpenAICompatibleLLMClient(const LLMConfig& llm_config)
    : pimpl_(std::make_unique<Impl>(llm_config)) {}

OpenAICompatibleLLMClient::~OpenAICompatibleLLMClient() = default;

OpenAICompatibleLLMClient::OpenAICompatibleLLMClient(OpenAICompatibleLLMClient&&) noexcept = default;

OpenAICompatibleLLMClient& OpenAICompatibleLLMClient::operator=(OpenAICompatibleLLMClient&&) noexcept = default;

std::string OpenAICompatibleLLMClient::SendMessage(const std::string& message, const std::string& system_prompt) {
    if (!pimpl_) {
        throw std::logic_error("OpenAICompatibleLLMClient used after move.");
    }
    return pimpl_->SendMessage(message, system_prompt);
}

std::string OpenAICompatibleLLMClient::SendConversation(const std::vector<LLMMessage> messages) {
    if (!pimpl_) {
        throw std::logic_error("OpenAICompatibleLLMClient used after move.");
    }
    return pimpl_->SendConversation(messages);
}

}  // namespace llm
}  // namespace interview
