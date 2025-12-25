#pragma once

#include "spdlog/spdlog.h"
#include "spdlog/include/spdlog/formatter.h"
#include "spdlog/include/spdlog/sinks/stdout_color_sinks.h"

#include <memory>

class Logger
{
public:
	static void init(const char* loggerName, spdlog::level::level_enum e_LogLevel = spdlog::level::trace);
	static std::shared_ptr<spdlog::logger>& get() { return s_Logger; }
	static void exitOnError(const char* msg);

	Logger() = delete;
protected:
	static std::shared_ptr<spdlog::logger> s_Logger;
private:
};
#define LOG_ERROR(...) Logger::get()->error(__VA_ARGS__)
#define LOG_WARN(...)  Logger::get()->warn(__VA_ARGS__)
#define LOG_INFO(...)  Logger::get()->info(__VA_ARGS__)
#define LOG_DEBUG(...) Logger::get()->debug(__VA_ARGS__)
#define LOG_TRACE(...) Logger::get()->trace(__VA_ARGS__)
#define EXIT_ON_ERROR(...) Logger::exitOnError(__VA_ARGS__)



