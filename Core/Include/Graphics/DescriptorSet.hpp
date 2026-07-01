#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_DESCRIPTORSET_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_DESCRIPTORSET_HPP

#include "Graphics/GraphicsResource.hpp"

#include "Graphics/Descriptors.hpp"
#include "Utils/Assert.hpp"

#include <vector>
#include <utility>
#include <algorithm>

struct DescriptorSetLayout : GraphicsResource
{
	std::vector<DescriptorBinding> bindings;
};

class DescriptorSet : public GraphicsResource
{
public:

	DescriptorSetLayout& GetLayout()
	{
		return m_Layout;
	}

	DescriptorSetLayout const& GetLayout() const
	{
		return m_Layout;
	}

	void SetLayout(DescriptorSetLayout& newLayout)
	{

		m_Layout = newLayout;
		for (size_t i = 0; i < newLayout.bindings.size(); i++)
		{
			lastBindingNumber = std::max(lastBindingNumber, newLayout.bindings[i].bindingNumber);
			DescriptorBinding& binding = newLayout.bindings[i];

			if (binding.descriptorType == DescriptorType::STORAGE_BUFFER || binding.descriptorType == DescriptorType::UNIFORM_BUFFER)
			{
				descriptorDataOffset.push_back(bufferDescriptorData.size());

				for (uint32_t descriptorIdx = 0; descriptorIdx < binding.descriptorCount; descriptorIdx++)
				{
					bufferDescriptorData.emplace_back();
				}
			}
			else if (binding.descriptorType == DescriptorType::COMBINED_IMAGE_SAMPLER || binding.descriptorType == DescriptorType::SAMPLED_IMAGE || binding.descriptorType == DescriptorType::STORAGE_IMAGE)
			{
				descriptorDataOffset.push_back(imageDescriptorData.size());

				for (uint32_t descriptorIdx = 0; descriptorIdx < binding.descriptorCount; descriptorIdx++)
				{
					imageDescriptorData.emplace_back();
				}
			}
			else
			{
				ENGINE_ASSERT_NOT_IMPLEMENTED();
			}
		}
	}

	void AddBufferDescriptorBinding(DescriptorType type, ShaderStage stage, uint32_t count, const std::vector<BufferDescriptor>& bufferDescriptors)
	{
		m_Layout.bindings.push_back(
			{
				.debugName = "Buffer Descriptor Binding",
				.bindingNumber = lastBindingNumber++,
				.descriptorCount = count,
				.descriptorType = type,
				.shaderStages = stage,
			});

		descriptorDataOffset.push_back(bufferDescriptorData.size());

		for (const BufferDescriptor& bufferDescriptor : bufferDescriptors)
		{
			bufferDescriptorData.push_back(bufferDescriptor);
		}
		isUpdated = false;
	}

	void addImageDescriptorBinding(DescriptorType type, ShaderStage stage, uint32_t count, const std::vector<ImageDescriptor>& imageDescriptors)
	{
		m_Layout.bindings.push_back(
			{
				.debugName = "Image Descriptor Binding",
				.bindingNumber = lastBindingNumber++,
				.descriptorCount = count,
				.descriptorType = type,
				.shaderStages = stage
			});

		descriptorDataOffset.push_back(imageDescriptorData.size());

		for (const ImageDescriptor& imageDescriptor : imageDescriptors)
		{
			imageDescriptorData.push_back(imageDescriptor);
		}

		isUpdated = false;
	}

	void WriteDescriptorBindingData(size_t bindingNumber, std::vector<BufferDescriptor> updatedBufferDescriptor)
	{
		for (size_t i = 0; i < updatedBufferDescriptor.size(); i++)
		{
			bufferDescriptorData[descriptorDataOffset[bindingNumber] + i] = updatedBufferDescriptor[i];
		}
		isUpdated = false;
	}

	void WriteDescriptorBindingData(size_t bindingNumber, std::vector<ImageDescriptor> updatedImageDescriptor)
	{
		for (size_t i = 0; i < updatedImageDescriptor.size(); i++)
		{
			imageDescriptorData[descriptorDataOffset[bindingNumber] + i] = updatedImageDescriptor[i];
		}
		isUpdated = false;
	}

	/*
	 *	bindingNumber The index of the binding in the descriptor set
	 *	descriptorOffset needed if the binding is a descriptor array
	 */
	ImageDescriptor const& getImageDescriptor(size_t bindingNumber, size_t descriptorOffset = 0) const
	{
		return imageDescriptorData[descriptorDataOffset[bindingNumber] + descriptorOffset];
	}

	BufferDescriptor const& getBufferDescriptor(size_t bindingNumber, size_t descriptorOffset = 0) const
	{
		return bufferDescriptorData[descriptorDataOffset[bindingNumber] + descriptorOffset];
	}

private:
	// Actual descriptor data associated to this binding
	std::vector<BufferDescriptor> bufferDescriptorData;
	std::vector<ImageDescriptor> imageDescriptorData;

	/* Stores for each descriptor binding index, the starting offset into the buffer/image descriptor array */
	std::vector<size_t> descriptorDataOffset;

	uint32_t lastBindingNumber = 0;

	/* If the caller has written descriptor data, they need to be updated */
	bool isUpdated = false;

	DescriptorSetLayout m_Layout;

	friend class VulkanRenderBackend;
};

struct DescriptorPoolSize
{
	DescriptorType descriptorType = DescriptorType::NONE;
	uint32_t descriptorCount = 0;
};

struct DescriptorPoolDesc
{
	std::vector<DescriptorPoolSize> descriptorCounts;
};

struct DescriptorPool : GraphicsResource
{
	DescriptorPoolDesc desc;
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_DESCRIPTORSET_HPP
