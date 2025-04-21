#include "ShaderCompiler.hpp"

#include <Core/Util/Logger.h>
#include <Core/Util/Assert.hpp>
#include <Core/Util/FileUtils.hpp>
#include <Core/Graphics/GraphicsResources.hpp>
#include <Core/EngineConfig.hpp>

#include <filesystem>

const std::string shaderBaseFolder = EngineConfig::getAssetsBasePath() + "/Shaders/";
const std::string engineRootFolder = EngineConfig::getEngineBasePath();

/*
	https://github.com/microsoft/hlsl-specs/blob/main/proposals/0016-c-interface-compiler-library.md 
*/

std::vector<uint32_t> ShaderCompiler::compileHLSLtoSPIRV(std::string filename, ShaderStage stage)
{
	std::vector<LPCWSTR> arguments;
	// -T : shader model/profile
	arguments.push_back(L"-T");
	if (stage == ShaderStage::SHADER_STAGE_VERTEX)
	{
		arguments.push_back(L"vs_6_6");
	}
	else if (stage == ShaderStage::SHADER_STAGE_FRAGMENT)
	{
		arguments.push_back(L"ps_6_6");
	}
	else if (stage == ShaderStage::SHADER_STAGE_COMPUTE)
	{
		arguments.push_back(L"cs_6_6");
	}

	arguments.push_back(L"-E");
	arguments.push_back(L"main");

	arguments.push_back(L"-I");

	std::string includeDir = engineRootFolder + "Source/Core/Graphics/ShaderDefinitions/";
	std::wstring includeDirW = std::wstring(includeDir.begin(), includeDir.end());

	arguments.push_back(includeDirW.c_str());

	arguments.push_back(L"-spirv");
	arguments.push_back(L"-fspv-target-env=vulkan1.3");

	arguments.push_back(L"-H");
	arguments.push_back(L"-Vi");

	arguments.push_back(DXC_ARG_WARNINGS_ARE_ERRORS); //-WX
#ifdef ENGINE_DEBUG_BUILD
	arguments.push_back(DXC_ARG_DEBUG);               //-Zi
#endif

	arguments.push_back(L"-enable-16bit-types"); // https://github.com/microsoft/DirectXShaderCompiler/wiki/16-Bit-Scalar-Types
	
	ComPtr<IDxcBlob> shaderObject = compileHLSL(filename, arguments);

	std::vector<uint32_t> bytecodeSpirv = {};

	if (shaderObject)
	{
		// A SPIR-V module is a single linear stream of 32bit words. https://registry.khronos.org/SPIR-V/specs/1.0/SPIRV.pdf
		bytecodeSpirv.resize(shaderObject->GetBufferSize() / sizeof(uint32_t));
		memcpy(&bytecodeSpirv[0], static_cast<uint32_t*>(shaderObject->GetBufferPointer()), bytecodeSpirv.size() * sizeof(uint32_t));
		shaderObject->Release();
	}

	return bytecodeSpirv;
}

ComPtr<IDxcBlob> ShaderCompiler::compileHLSL(std::string filename, std::span<LPCWSTR> arguments)
{
	if (nullptr == m_dxcCompiler)
	{
		DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&m_dxcCompiler));
	}

	if (nullptr == m_dxcUtils)
	{
		DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&m_dxcUtils));

		m_dxcUtils->CreateDefaultIncludeHandler(&m_dxcIncludeHandler);
	}

	std::string shaderSource = FileUtils::readBinary(shaderBaseFolder + filename);

	DxcBuffer sourceBuffer =
	{
		.Ptr = shaderSource.data(),
		.Size = shaderSource.size(),
		.Encoding = 0,
	};

	ComPtr<IDxcResult> result = nullptr;
	m_dxcCompiler->Compile(&sourceBuffer, arguments.data(), static_cast<uint32_t>(arguments.size()), m_dxcIncludeHandler.Get(), IID_PPV_ARGS(&result));

	/* Print stdout */
	ComPtr<IDxcBlobUtf8> dxcStdout = nullptr;
	result->GetOutput(DXC_OUT_TEXT, IID_PPV_ARGS(&dxcStdout), nullptr);
	if (nullptr != dxcStdout)
	{
		LOG_DEBUG("{}: \n{}", filename, dxcStdout->GetStringPointer());
	}

	/* Print stderr */
	ComPtr<IDxcBlobUtf8> dxcErrors = nullptr;
	result->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&dxcErrors), nullptr);

	if (dxcErrors && dxcErrors->GetStringLength() > 0)
	{
		LOG_ERROR("Shader compilation failed for {}: \n{}", filename, dxcErrors->GetStringPointer());
		dxcErrors->Release();
		result->Release();
		return nullptr;
	}


	ComPtr<IDxcBlob> shaderObject = nullptr;
	result->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&shaderObject), nullptr);

	return shaderObject;
}
