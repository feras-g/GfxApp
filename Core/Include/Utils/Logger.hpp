#ifndef GFXAPP_CORE_INCLUDE_UTILS_LOGGER_HPP
#define GFXAPP_CORE_INCLUDE_UTILS_LOGGER_HPP

#include "spdlog/spdlog.h"
#include "spdlog/include/spdlog/formatter.h"
#include "spdlog/include/spdlog/sinks/stdout_color_sinks.h"

#include <memory>

class Logger
{
public:
	static void Init(const char* loggerName, spdlog::level::level_enum e_LogLevel = spdlog::level::trace);
	static std::shared_ptr<spdlog::logger>& Get() { return s_Logger; }
	static void ExitOnError(const char* msg);

	Logger() = delete;
protected:
	static std::shared_ptr<spdlog::logger> s_Logger;
private:
};
#define LOG_ERROR(...) Logger::Get()->error(__VA_ARGS__)
#define LOG_WARN(...)  Logger::Get()->warn(__VA_ARGS__)
#define LOG_INFO(...)  Logger::Get()->info(__VA_ARGS__)
#define LOG_DEBUG(...) Logger::Get()->debug(__VA_ARGS__)
#define LOG_TRACE(...) Logger::Get()->trace(__VA_ARGS__)
#define EXIT_ON_ERROR(...) Logger::ExitOnError(__VA_ARGS__)




#endif  // GFXAPP_CORE_INCLUDE_UTILS_LOGGER_HPP
