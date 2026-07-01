#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_SHADERCOMPILER_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_SHADERCOMPILER_HPP

#include "Engine/PlatformDefinitions.hpp"
#include "Graphics/GraphicsEnums.hpp"

#include <dxcapi.h>
#include <wrl/client.h>

#include <string_view>
#include <span>
#include <string>
#include <vector>

using namespace Microsoft::WRL;

class ShaderCompiler
{
public:
	ShaderCompiler();

	/* Helper function to compile an HLSL shader file with arguments
	 *
	 * param[in] filename  The shader filename
	 * param[in] stage	   The shader stage
	 *
	 * return The SPIR-V bytecode as an array of 32 bits words
	 */
	static std::vector<uint32_t> CompileHLSLtoSPIRV(std::string filename, ShaderStage stage);

protected:
	/* Helper function to compile an HLSL shader file with arguments
	 *
	 * param[in] filename  The shader filename
	 * param[in] arguments The command line arguments for Dxc
	 *
	 * return A pointer to the shader object if successful, nullptr if not
	 */
	static ComPtr<IDxcBlob> CompileHLSL(std::string filename, std::span<LPCWSTR> arguments);

	static inline ComPtr<IDxcCompiler3> m_dxcCompiler;
	static inline ComPtr<IDxcIncludeHandler> m_dxcIncludeHandler = nullptr;
	static inline ComPtr<IDxcUtils> m_dxcUtils = nullptr;
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_SHADERCOMPILER_HPP
