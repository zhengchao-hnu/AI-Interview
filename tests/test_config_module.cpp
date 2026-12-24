#include <cassert>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include "app/cli_app.h"
#include "config/app_config.h"

namespace {

using interview::app::CliApp;
using interview::config::AppConfig;
using interview::config::LoadAppConfig;
using interview::config::LoadAppConfigFromEnv;
using interview::config::LoadAppConfigFromFile;

class ScopedTempFile {
public:
    ScopedTempFile(const std::string& filename, const std::string& content)
        : path_(std::filesystem::temp_directory_path() / filename) {
        std::ofstream out(path_);
        assert(out.is_open());
        out << content;
        out.flush();
        assert(static_cast<bool>(out));
    }

    ~ScopedTempFile() {
        std::error_code ec;
        std::filesystem::remove(path_, ec);
    }

    ScopedTempFile(const ScopedTempFile&) = delete;
    ScopedTempFile& operator=(const ScopedTempFile&) = delete;

    std::string PathString() const {
        return path_.string();
    }

private:
    std::filesystem::path path_;
};

class ScopedEnvVar {
public:
    ScopedEnvVar(std::string name, const char* new_value) : name_(std::move(name)) {
        const char* existing = std::getenv(name_.c_str());
        if (existing != nullptr) {
            had_original_ = true;
            original_value_ = existing;
        }
        Apply(new_value);
    }

    ~ScopedEnvVar() {
        if (had_original_) {
            Apply(original_value_.c_str());
        } else {
            Apply(nullptr);
        }
    }

    ScopedEnvVar(const ScopedEnvVar&) = delete;
    ScopedEnvVar& operator=(const ScopedEnvVar&) = delete;

private:
    void Apply(const char* value) const {
#ifdef _WIN32
        _putenv_s(name_.c_str(), value == nullptr ? "" : value);
#else
        if (value == nullptr) {
            unsetenv(name_.c_str());
        } else {
            setenv(name_.c_str(), value, 1);
        }
#endif
    }

    std::string name_;
    bool had_original_ = false;
    std::string original_value_;
};

void TestLoadFromFileSuccessAndMapping() {
    const ScopedTempFile config_file("ai_interview_test_valid.env",
                                     "# comment line\n"
                                     "\n"
                                     "  AI_INTERVIEW_LLM_API_URL = \"https://api.example.com/v1/chat/completions\"  \n"
                                     "AI_INTERVIEW_LLM_API_KEY='sk-test-secret-123'\n"
                                     "AI_INTERVIEW_LLM_MODEL = gpt-test-model\n"
                                     "AI_INTERVIEW_LLM_TEMPERATURE=0.35\n"
                                     "AI_INTERVIEW_LLM_MAX_TOKENS=4096\n"
                                     "AI_INTERVIEW_LLM_TIMEOUT_SECONDS=90\n"
                                     "AI_INTERVIEW_REPORT_DIR=custom_reports\n");

    const AppConfig config = LoadAppConfigFromFile(config_file.PathString());
    assert(config.llm_api_url == "https://api.example.com/v1/chat/completions");
    assert(config.llm_api_key == "sk-test-secret-123");
    assert(config.llm_model == "gpt-test-model");
    assert(std::fabs(config.llm_temperature - 0.35) < 1e-9);
    assert(config.llm_max_tokens == 4096);
    assert(config.llm_timeout_seconds == 90);
    assert(config.report_output_dir == "custom_reports");

    const auto llm_config = config.ToLLMConfig();
    assert(llm_config.api_url == config.llm_api_url);
    assert(llm_config.api_key == config.llm_api_key);
    assert(llm_config.model == config.llm_model);
    assert(std::fabs(llm_config.temperature - config.llm_temperature) < 1e-9);
    assert(llm_config.max_tokens == config.llm_max_tokens);
    assert(llm_config.timeout_seconds == config.llm_timeout_seconds);

    // 显式路径加载应直接走 LoadAppConfigFromFile
    const AppConfig via_loader = LoadAppConfig(config_file.PathString());
    assert(via_loader.llm_model == "gpt-test-model");
}

void TestLoadFromFileDefaults() {
    const ScopedTempFile config_file("ai_interview_test_defaults.env",
                                     "AI_INTERVIEW_LLM_API_URL=https://api.example.com/v1/chat/completions\n"
                                     "AI_INTERVIEW_LLM_API_KEY=sk-key\n"
                                     "AI_INTERVIEW_LLM_MODEL=demo-model\n");

    const AppConfig config = LoadAppConfigFromFile(config_file.PathString());
    assert(std::fabs(config.llm_temperature - 0.2) < 1e-9);
    assert(config.llm_max_tokens == 2048);
    assert(config.llm_timeout_seconds == 60);
    assert(config.report_output_dir == "reports");
}

void TestLoadFromFileValidationErrors() {
    // 1. 文件不存在
    bool threw_not_found = false;
    try {
        (void)LoadAppConfigFromFile("/tmp/non_existent_ai_interview_config_999999.env");
    } catch (const std::runtime_error&) {
        threw_not_found = true;
    }
    assert(threw_not_found);

    // 2. 必填项留空（如 model 为空）
    {
        const ScopedTempFile missing_model("ai_interview_test_missing_model.env",
                                           "AI_INTERVIEW_LLM_API_URL=https://api.example.com/v1/chat/completions\n"
                                           "AI_INTERVIEW_LLM_API_KEY=sk-key\n"
                                           "AI_INTERVIEW_LLM_MODEL=\n");
        bool threw = false;
        try {
            (void)LoadAppConfigFromFile(missing_model.PathString());
        } catch (const std::runtime_error&) {
            threw = true;
        }
        assert(threw);
    }

    // 3. 缺少 '='
    {
        const ScopedTempFile invalid_syntax("ai_interview_test_bad_syntax.env",
                                            "AI_INTERVIEW_LLM_API_URL https://api.example.com\n");
        bool threw = false;
        try {
            (void)LoadAppConfigFromFile(invalid_syntax.PathString());
        } catch (const std::runtime_error&) {
            threw = true;
        }
        assert(threw);
    }

    // 4. 空键
    {
        const ScopedTempFile empty_key("ai_interview_test_empty_key.env", "=some_value\n");
        bool threw = false;
        try {
            (void)LoadAppConfigFromFile(empty_key.PathString());
        } catch (const std::runtime_error&) {
            threw = true;
        }
        assert(threw);
    }

    // 5. 非法整数（非正或含非法尾随字符）
    {
        const ScopedTempFile bad_tokens("ai_interview_test_bad_tokens.env",
                                        "AI_INTERVIEW_LLM_API_URL=https://api.example.com/v1/chat/completions\n"
                                        "AI_INTERVIEW_LLM_API_KEY=sk-key\n"
                                        "AI_INTERVIEW_LLM_MODEL=demo-model\n"
                                        "AI_INTERVIEW_LLM_MAX_TOKENS=0\n");
        bool threw = false;
        try {
            (void)LoadAppConfigFromFile(bad_tokens.PathString());
        } catch (const std::runtime_error&) {
            threw = true;
        }
        assert(threw);
    }

    {
        const ScopedTempFile bad_timeout("ai_interview_test_bad_timeout.env",
                                         "AI_INTERVIEW_LLM_API_URL=https://api.example.com/v1/chat/completions\n"
                                         "AI_INTERVIEW_LLM_API_KEY=sk-key\n"
                                         "AI_INTERVIEW_LLM_MODEL=demo-model\n"
                                         "AI_INTERVIEW_LLM_TIMEOUT_SECONDS=60s\n");
        bool threw = false;
        try {
            (void)LoadAppConfigFromFile(bad_timeout.PathString());
        } catch (const std::runtime_error&) {
            threw = true;
        }
        assert(threw);
    }
}

void TestLoadFromEnv() {
    {
        const ScopedEnvVar url("AI_INTERVIEW_LLM_API_URL", "https://env.example.com/v1/chat/completions");
        const ScopedEnvVar key("AI_INTERVIEW_LLM_API_KEY", "sk-env-key");
        const ScopedEnvVar model("AI_INTERVIEW_LLM_MODEL", "env-model");
        const ScopedEnvVar temp("AI_INTERVIEW_LLM_TEMPERATURE", "0.5");
        const ScopedEnvVar tokens("AI_INTERVIEW_LLM_MAX_TOKENS", "1024");
        const ScopedEnvVar timeout("AI_INTERVIEW_LLM_TIMEOUT_SECONDS", "45");
        const ScopedEnvVar report_dir("AI_INTERVIEW_REPORT_DIR", "env_reports");

        const AppConfig config = LoadAppConfigFromEnv();
        assert(config.llm_api_url == "https://env.example.com/v1/chat/completions");
        assert(config.llm_api_key == "sk-env-key");
        assert(config.llm_model == "env-model");
        assert(std::fabs(config.llm_temperature - 0.5) < 1e-9);
        assert(config.llm_max_tokens == 1024);
        assert(config.llm_timeout_seconds == 45);
        assert(config.report_output_dir == "env_reports");
    }

    {
        const ScopedEnvVar url("AI_INTERVIEW_LLM_API_URL", nullptr);
        const ScopedEnvVar key("AI_INTERVIEW_LLM_API_KEY", "sk-env-key");
        const ScopedEnvVar model("AI_INTERVIEW_LLM_MODEL", "env-model");

        bool threw = false;
        try {
            (void)LoadAppConfigFromEnv();
        } catch (const std::runtime_error&) {
            threw = true;
        }
        assert(threw);
    }
}

void TestCliAppContracts() {
    // 1. PImpl 特殊成员函数与内存布局约束
    static_assert(!std::is_copy_constructible_v<CliApp>, "CliApp should not be copy-constructible");
    static_assert(!std::is_copy_assignable_v<CliApp>, "CliApp should not be copy-assignable");
    static_assert(std::is_nothrow_move_constructible_v<CliApp>, "CliApp should be nothrow move-constructible");
    static_assert(std::is_nothrow_move_assignable_v<CliApp>, "CliApp should be nothrow move-assignable");
    static_assert(sizeof(CliApp) == sizeof(void*), "PImpl CliApp should only hold unique_ptr");

    // 2. 非法题目数量在发起网络请求前即应被拦截
    AppConfig config;
    config.llm_api_url = "https://api.example.com/v1/chat/completions";
    config.llm_api_key = "sk-key";
    config.llm_model = "demo-model";

    CliApp app(std::move(config));
    bool threw_non_positive = false;
    try {
        (void)app.Run("", "Alice", 0);
    } catch (const std::runtime_error&) {
        threw_non_positive = true;
    }
    assert(threw_non_positive);

    // 3. 移动后的原对象再次调用应抛出 logic_error
    CliApp moved_app(std::move(app));
    (void)moved_app;
    bool threw_moved = false;
    try {
        (void)app.Run("", "Alice", 1);
    } catch (const std::logic_error&) {
        threw_moved = true;
    }
    assert(threw_moved);
}

}  // namespace

int main() {
    TestLoadFromFileSuccessAndMapping();
    TestLoadFromFileDefaults();
    TestLoadFromFileValidationErrors();
    TestLoadFromEnv();
    TestCliAppContracts();

    std::cout << "test_config_module passed.\n";
    return 0;
}
