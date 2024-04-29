#include "Logger.h"

#include <Engine/Core/PlatformDefinitions.h>

std::shared_ptr<spdlog::logger> Logger::s_Logger;

void Logger::init(const char* name, spdlog::level::level_enum log_level)
{
	spdlog::set_pattern("%^[%T] %n: %v%$");
	s_Logger = spdlog::stdout_color_mt(name);
	s_Logger->set_level(log_level);
	s_Logger->flush();
}

void Logger::exitOnError(const char* msg)
{
#if defined(_WIN32)
	MessageBoxA(nullptr, msg, "Error", MB_ICONERROR);
#else
	s_logger->error(msg);
#endif
	exit(EXIT_FAILURE);
}
