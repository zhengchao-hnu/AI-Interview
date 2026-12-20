#pragma once

#include <string>

namespace interview {
namespace llm {
struct LLMConfig {
    std::string api_url;
    std::string api_key;
    std::string model;
    double temperature = 0.7;
    int max_tokens = 4096;
    int timeout_seconds = 60;
};
}  // namespace llm
}  // namespace interview