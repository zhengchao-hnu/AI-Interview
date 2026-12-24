#pragma once

#include <string>

#include "llm/llm_config.h"

namespace interview {
namespace config {

/**
 * @brief 应用启动配置
 * @note 仅负责保存 CLI 场景下的大模型服务与报告落盘参数，不包含核心业务流程逻辑。
 */
struct AppConfig {
    /**
     * @brief OpenAI 兼容大模型 API 请求地址（例如 https://api.example.com/v1/chat/completions）
     */
    std::string llm_api_url;

    /**
     * @brief OpenAI 兼容大模型 API 访问密钥
     */
    std::string llm_api_key;

    /**
     * @brief 使用的大模型名称
     */
    std::string llm_model;

    /**
     * @brief 采样温度参数，数值越低输出越稳定
     */
    double llm_temperature = 0.2;

    /**
     * @brief 单次响应允许生成的最大 Token 数量
     */
    int llm_max_tokens = 2048;

    /**
     * @brief 单次 HTTP 请求超时时间（秒）
     */
    int llm_timeout_seconds = 60;

    /**
     * @brief 面试 JSON 报告默认输出目录
     */
    std::string report_output_dir = "reports";

    /**
     * @brief 将应用配置转换为 LLM 模块使用的配置对象
     * @return llm::LLMConfig 结构体副本
     */
    llm::LLMConfig ToLLMConfig() const;
};

/**
 * @brief 从环境变量读取应用配置
 * @return 解析并校验后的应用配置对象
 * @throws std::runtime_error 当必填环境变量缺失、为空或数值参数非法时抛出
 */
AppConfig LoadAppConfigFromEnv();

/**
 * @brief 从 key=value 配置文件读取应用配置
 * @param config_path 配置文件路径
 * @return 解析并校验后的应用配置对象
 * @throws std::runtime_error 当配置文件无法打开、语法非法、必填项缺失或数值参数非法时抛出
 */
AppConfig LoadAppConfigFromFile(const std::string& config_path);

/**
 * @brief 按优先级加载应用配置
 * @param config_path 显式指定的配置文件路径；为空时优先读取默认本地配置，不存在时再回退读取环境变量
 * @return 解析并校验后的应用配置对象
 * @throws std::runtime_error 当配置文件读取失败或必要配置缺失时抛出
 * @note 默认本地配置路径为 config/app.local.env，该文件已在 .gitignore 中忽略。
 */
AppConfig LoadAppConfig(const std::string& config_path = "");

}  // namespace config
}  // namespace interview
