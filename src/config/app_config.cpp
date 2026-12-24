#include "config/app_config.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>

namespace interview {
namespace config {
namespace {

constexpr const char* kDefaultLocalConfigPath = "config/app.local.env";

/**
 * @brief 去除字符串首尾空白字符（空格、制表符、回车、换行）
 * @param value 原始字符串
 * @return 去除首尾空白后的字符串
 */
std::string Trim(const std::string& value) {
    const auto begin = value.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return "";
    }

    const auto end = value.find_last_not_of(" \t\r\n");
    return value.substr(begin, end - begin + 1);
}

/**
 * @brief 去除配置值外层成对的单引号或双引号
 * @param value 已裁剪首尾空白的配置值
 * @return 去除外层成对引号后的字符串
 */
std::string StripSurroundingQuotes(const std::string& value) {
    if (value.size() >= 2U) {
        const char first = value.front();
        const char last = value.back();
        if ((first == '"' && last == '"') || (first == '\'' && last == '\'')) {
            return value.substr(1, value.size() - 2U);
        }
    }

    return value;
}

/**
 * @brief 严格解析正整数配置值
 * @param raw_value 原始字符串值
 * @param key 配置项名称（用于拼接错误信息）
 * @return 解析后的正整数
 * @throws std::runtime_error 当字符串不是合法整数或数值非正时抛出
 */
int ParsePositiveInt(const std::string& raw_value, const char* key) {
    std::size_t parsed_len = 0;
    int result = 0;
    try {
        result = std::stoi(raw_value, &parsed_len);
    } catch (const std::exception&) {
        throw std::runtime_error(std::string("invalid integer config value for ") + key + ": " + raw_value);
    }

    if (parsed_len != raw_value.size() || result <= 0) {
        throw std::runtime_error(std::string("config value must be a positive integer for ") + key + ": " + raw_value);
    }

    return result;
}

/**
 * @brief 严格解析浮点数配置值
 * @param raw_value 原始字符串值
 * @param key 配置项名称（用于拼接错误信息）
 * @return 解析后的 double 值
 * @throws std::runtime_error 当字符串不是合法浮点数时抛出
 */
double ParseDouble(const std::string& raw_value, const char* key) {
    std::size_t parsed_len = 0;
    double result = 0.0;
    try {
        result = std::stod(raw_value, &parsed_len);
    } catch (const std::exception&) {
        throw std::runtime_error(std::string("invalid floating-point config value for ") + key + ": " + raw_value);
    }

    if (parsed_len != raw_value.size()) {
        throw std::runtime_error(std::string("invalid floating-point config value for ") + key + ": " + raw_value);
    }

    return result;
}

/**
 * @brief 读取环境变量，如果不存在或为空则返回默认值
 * @param name 环境变量名称
 * @param default_value 当环境变量不存在或为空时使用的默认值
 * @return 环境变量字符串值或默认值
 */
std::string ReadEnvOrDefault(const char* name, std::string default_value) {
    const char* value = std::getenv(name);
    if (value == nullptr) {
        return default_value;
    }

    const std::string trimmed = Trim(value);
    if (trimmed.empty()) {
        return default_value;
    }

    return trimmed;
}

/**
 * @brief 读取必须存在的环境变量
 * @param name 环境变量名称
 * @return 非空环境变量字符串值
 * @throws std::runtime_error 当环境变量不存在或为空时抛出
 */
std::string ReadRequiredEnv(const char* name) {
    const std::string value = ReadEnvOrDefault(name, "");
    if (value.empty()) {
        throw std::runtime_error(std::string("missing required environment variable: ") + name);
    }

    return value;
}

/**
 * @brief 读取正整数类型环境变量，不存在或为空时返回默认值
 * @param name 环境变量名称
 * @param default_value 默认值
 * @return 解析后的正整数值或默认值
 * @throws std::runtime_error 当值非正整数时抛出
 */
int ReadPositiveIntEnvOrDefault(const char* name, int default_value) {
    const std::string value = ReadEnvOrDefault(name, "");
    if (value.empty()) {
        return default_value;
    }

    return ParsePositiveInt(value, name);
}

/**
 * @brief 读取浮点类型环境变量，不存在或为空时返回默认值
 * @param name 环境变量名称
 * @param default_value 默认值
 * @return 解析后的浮点值或默认值
 * @throws std::runtime_error 当值无法解析为合法浮点数时抛出
 */
double ReadDoubleEnvOrDefault(const char* name, double default_value) {
    const std::string value = ReadEnvOrDefault(name, "");
    if (value.empty()) {
        return default_value;
    }

    return ParseDouble(value, name);
}

/**
 * @brief 解析 key=value 风格的本地配置文件
 * @param config_path 配置文件路径
 * @return 键值对映射表
 * @throws std::runtime_error 当文件无法打开或某一行格式不合法时抛出
 */
std::map<std::string, std::string> ReadKeyValueFile(const std::string& config_path) {
    std::ifstream input(config_path);
    if (!input.is_open()) {
        throw std::runtime_error("failed to open config file: " + config_path);
    }

    std::map<std::string, std::string> values;
    std::string line;
    int line_number = 0;

    while (std::getline(input, line)) {
        ++line_number;
        const std::string trimmed = Trim(line);
        if (trimmed.empty() || trimmed[0] == '#') {
            continue;
        }

        const auto separator = trimmed.find('=');
        if (separator == std::string::npos) {
            throw std::runtime_error("invalid config line " + std::to_string(line_number) + ": missing '='");
        }

        const std::string key = Trim(trimmed.substr(0, separator));
        const std::string value = StripSurroundingQuotes(Trim(trimmed.substr(separator + 1)));
        if (key.empty()) {
            throw std::runtime_error("invalid config line " + std::to_string(line_number) + ": empty key");
        }

        values[key] = value;
    }

    return values;
}

/**
 * @brief 从配置映射表中读取必填字符串项
 * @param values 配置键值映射表
 * @param key 配置项键名
 * @return 非空配置值
 * @throws std::runtime_error 当键不存在或对应值为空时抛出
 */
std::string ReadMapRequired(const std::map<std::string, std::string>& values, const char* key) {
    const auto iter = values.find(key);
    if (iter == values.end() || iter->second.empty()) {
        throw std::runtime_error(std::string("missing required config value: ") + key);
    }

    return iter->second;
}

/**
 * @brief 从配置映射表中读取可选字符串项
 * @param values 配置键值映射表
 * @param key 配置项键名
 * @param default_value 缺失或为空时的默认值
 * @return 配置值或默认值
 */
std::string ReadMapOrDefault(const std::map<std::string, std::string>& values,
                             const char* key,
                             std::string default_value) {
    const auto iter = values.find(key);
    if (iter == values.end() || iter->second.empty()) {
        return default_value;
    }

    return iter->second;
}

/**
 * @brief 从配置映射表中读取可选正整数项
 * @param values 配置键值映射表
 * @param key 配置项键名
 * @param default_value 缺失或为空时的默认值
 * @return 解析后的正整数值或默认值
 * @throws std::runtime_error 当值非正整数时抛出
 */
int ReadMapPositiveIntOrDefault(const std::map<std::string, std::string>& values,
                                const char* key,
                                int default_value) {
    const std::string value = ReadMapOrDefault(values, key, "");
    if (value.empty()) {
        return default_value;
    }

    return ParsePositiveInt(value, key);
}

/**
 * @brief 从配置映射表中读取可选浮点数项
 * @param values 配置键值映射表
 * @param key 配置项键名
 * @param default_value 缺失或为空时的默认值
 * @return 解析后的浮点值或默认值
 * @throws std::runtime_error 当值无法解析为合法浮点数时抛出
 */
double ReadMapDoubleOrDefault(const std::map<std::string, std::string>& values,
                              const char* key,
                              double default_value) {
    const std::string value = ReadMapOrDefault(values, key, "");
    if (value.empty()) {
        return default_value;
    }

    return ParseDouble(value, key);
}

}  // namespace

llm::LLMConfig AppConfig::ToLLMConfig() const {
    llm::LLMConfig llm_config;
    llm_config.api_url = llm_api_url;
    llm_config.api_key = llm_api_key;
    llm_config.model = llm_model;
    llm_config.temperature = llm_temperature;
    llm_config.max_tokens = llm_max_tokens;
    llm_config.timeout_seconds = llm_timeout_seconds;
    return llm_config;
}

AppConfig LoadAppConfigFromEnv() {
    AppConfig config;

    config.llm_api_url = ReadRequiredEnv("AI_INTERVIEW_LLM_API_URL");
    config.llm_api_key = ReadRequiredEnv("AI_INTERVIEW_LLM_API_KEY");
    config.llm_model = ReadRequiredEnv("AI_INTERVIEW_LLM_MODEL");

    config.llm_temperature = ReadDoubleEnvOrDefault("AI_INTERVIEW_LLM_TEMPERATURE", config.llm_temperature);
    config.llm_max_tokens = ReadPositiveIntEnvOrDefault("AI_INTERVIEW_LLM_MAX_TOKENS", config.llm_max_tokens);
    config.llm_timeout_seconds =
        ReadPositiveIntEnvOrDefault("AI_INTERVIEW_LLM_TIMEOUT_SECONDS", config.llm_timeout_seconds);
    config.report_output_dir = ReadEnvOrDefault("AI_INTERVIEW_REPORT_DIR", std::move(config.report_output_dir));

    return config;
}

AppConfig LoadAppConfigFromFile(const std::string& config_path) {
    AppConfig config;
    const auto values = ReadKeyValueFile(config_path);

    config.llm_api_url = ReadMapRequired(values, "AI_INTERVIEW_LLM_API_URL");
    config.llm_api_key = ReadMapRequired(values, "AI_INTERVIEW_LLM_API_KEY");
    config.llm_model = ReadMapRequired(values, "AI_INTERVIEW_LLM_MODEL");

    config.llm_temperature = ReadMapDoubleOrDefault(values, "AI_INTERVIEW_LLM_TEMPERATURE", config.llm_temperature);
    config.llm_max_tokens = ReadMapPositiveIntOrDefault(values, "AI_INTERVIEW_LLM_MAX_TOKENS", config.llm_max_tokens);
    config.llm_timeout_seconds =
        ReadMapPositiveIntOrDefault(values, "AI_INTERVIEW_LLM_TIMEOUT_SECONDS", config.llm_timeout_seconds);
    config.report_output_dir = ReadMapOrDefault(values, "AI_INTERVIEW_REPORT_DIR", std::move(config.report_output_dir));

    return config;
}

AppConfig LoadAppConfig(const std::string& config_path) {
    if (!config_path.empty()) {
        return LoadAppConfigFromFile(config_path);
    }

    if (std::filesystem::exists(kDefaultLocalConfigPath)) {
        return LoadAppConfigFromFile(kDefaultLocalConfigPath);
    }

    return LoadAppConfigFromEnv();
}

}  // namespace config
}  // namespace interview
