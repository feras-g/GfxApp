#pragma once

#include <filesystem>

#include <Core/Util/Logger.h>
#include <Core/Util/FileUtils.hpp>

class EngineConfig
{
public:

	std::string assetsBasePath;
	std::string engineRoot = std::filesystem::current_path().string() + "/";

	static EngineConfig const & get()
	{
		static EngineConfig s_EngineConfig;
		static bool b_isInitialized = false;

		if (not b_isInitialized)
		{
			b_isInitialized = true;
			s_EngineConfig.init();
		}
		return s_EngineConfig;
	}
private:
	void init()
	{
		std::string path = engineRoot + "EngineConfig.json";
		json parsedConfig = FileUtils::parseJson(path.c_str());

		if (parsedConfig.empty())
		{
			LOG_ERROR("Could not read engine configuration file.");
			return;
		}

		assetsBasePath = engineRoot;
		assetsBasePath += parsedConfig.at("assetsBasePath");
	}



};

struct AppConfig
{
	uint32_t swapchainWidth = 1024;
	uint32_t swapchainHeight = 1024;
};

static inline EngineConfig engineConfig;

