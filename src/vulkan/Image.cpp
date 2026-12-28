#include <vulkan/vulkan_core.h>

#include "Image.hpp"
#include "graphics.hpp"
#include "util/format.hpp"

namespace vulkan {
	const std::string Image::format_str(VkFormat format) {
		switch (format) {
			case VK_FORMAT_UNDEFINED:
				return "VK_FORMAT_UNDEFINED";
			case VK_FORMAT_R32G32_SFLOAT:
				return "VK_FORMAT_R32G32_SFLOAT";
			case VK_FORMAT_R32G32B32_SFLOAT:
				return "VK_FORMAT_R32G32B32_SFLOAT";
			case VK_FORMAT_R32G32B32A32_SFLOAT:
				return "VK_FORMAT_R32G32B32A32_SFLOAT";
			case VK_FORMAT_R8G8B8A8_UNORM:
				return "VK_FORMAT_R8G8B8A8_UNORM";
			case VK_FORMAT_D32_SFLOAT:
				return "VK_FORMAT_D32_SFLOAT";
			case VK_FORMAT_D32_SFLOAT_S8_UINT:
				return "VK_FORMAT_D32_SFLOAT_S8_UINT";
			case VK_FORMAT_D24_UNORM_S8_UINT:
				return "VK_FORMAT_D24_UNORM_S8_UINT";
			case VK_FORMAT_R16_UINT:
				return "VK_FORMAT_R16_UINT";
			case VK_FORMAT_R8_SRGB:
				return "VK_FORMAT_R8_SRGB";
			case VK_FORMAT_R8_UNORM:
				return "VK_FORMAT_R8_UNORM:";
			case VK_FORMAT_R8G8_SRGB:
				return "VK_FORMAT_R8G8_SRGB";
			default:
				return std::format("UNKNOWN({})", static_cast<uint32_t>(format));
		}
	}

	util::Result<Image, Error> Image::create(
			VkExtent2D size,
			VkFormat format,
			VkImageUsageFlags usage,
			std::string const &name
	) {
		return create(
				size,
				format,
				usage,
				name,
				VK_IMAGE_ASPECT_COLOR_BIT,
				VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
		);
	}

	util::Result<Image, Error> Image::create(
		VkExtent2D size,
		VkFormat format,
		VkImageUsageFlags usage,
		std::string const &debug_name,
		VkImageAspectFlagBits aspect,
		VkMemoryPropertyFlagBits memory_properties,
		VkImageTiling tiling
	) {
		auto result = Image();

		/* Create Image */
		auto image_info = VkImageCreateInfo{};
		image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
		image_info.imageType = VK_IMAGE_TYPE_2D;
		image_info.extent.width = size.width;
		image_info.extent.height = size.height;
		image_info.extent.depth = 1;
		image_info.arrayLayers = 1;
		image_info.format = format;
		image_info.tiling = tiling;
		image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		image_info.usage = usage;
		image_info.samples = VK_SAMPLE_COUNT_1_BIT;
		image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		image_info.mipLevels = 1;

		auto res = vkCreateImage(
				Graphics::DEFAULT->device(),
				&image_info,
				nullptr,
				&result._image);

		if (res != VK_SUCCESS) {
			return Error(ErrorType::VULKAN, "Could not create image. ", VkError(res));
		}

		Graphics::DEFAULT->set_debug_name(result._image, debug_name);

		auto mem_requirements = VkMemoryRequirements{};
		vkGetImageMemoryRequirements(
				Graphics::DEFAULT->device(),
				result._image,
				&mem_requirements);

		uint32_t memory_type;
		if (auto err = Graphics::DEFAULT->find_memory_type(
			mem_requirements.memoryTypeBits,
			memory_properties
		).move_or(memory_type)) {
			return Error(ErrorType::VULKAN, "Could not find memory type when allocating image", err.value());
		}

		auto alloc_info_res = VkMemoryAllocateInfo{};
		alloc_info_res.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		alloc_info_res.allocationSize = mem_requirements.size;
		alloc_info_res.memoryTypeIndex = memory_type;

		res = vkAllocateMemory(
				Graphics::DEFAULT->device(), 
				&alloc_info_res, 
				nullptr, 
				&result._image_memory);
		if (res != VK_SUCCESS) {
			return Error(ErrorType::VULKAN, "Could not allocate memory.", VkError(res));
		}

		vkBindImageMemory(
				Graphics::DEFAULT->device(),
				result._image,
				result._image_memory,
				0);

		Graphics::DEFAULT->set_debug_name(result._image_memory, debug_name + " backed memory");

		/* Image View */
		auto image_view_info = VkImageViewCreateInfo{};
		image_view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		image_view_info.image = result._image;
		image_view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
		image_view_info.format = format;
		image_view_info.subresourceRange.aspectMask = aspect;
		image_view_info.subresourceRange.baseMipLevel = 0;
		image_view_info.subresourceRange.levelCount = 1;
		image_view_info.subresourceRange.baseArrayLayer = 0;
		image_view_info.subresourceRange.layerCount = 1;
		image_view_info.subresourceRange.levelCount = 1;

		res = vkCreateImageView(
				Graphics::DEFAULT->device(),
				&image_view_info,
				nullptr,
				&result._image_view);

		if (res != VK_SUCCESS) {
			return Error(ErrorType::VULKAN, "Could not create image view.", VkError(res));
		}

		Graphics::DEFAULT->set_debug_name(result._image_view, debug_name);

		result._size = size;
		result._format = format;

		return std::move(result);
	}

	Image::Image():
		_image(nullptr),
		_image_view(nullptr),
		_image_memory(nullptr)
	{}

	Image::Image(Image &&other) {
		_image = other._image;
		other._image = nullptr;

		_image_view = other._image_view;
		other._image_view = nullptr;

		_image_memory = other._image_memory;
		other._image_memory = nullptr;

		_size = other._size;
		_format = other._format;
	}

	Image& Image::operator=(Image &&other) {
		destroy();
		_image = other._image;
		other._image = nullptr;

		_image_view = other._image_view;
		other._image_view = nullptr;

		_image_memory = other._image_memory;
		other._image_memory = nullptr;

		_size = other._size;
		_format = other._format;

		return *this;
	}

	bool Image::has_value() const {
		return _image != nullptr;
	}

	Image::operator bool() const {
		return has_value();
	}

	void Image::destroy() {
		if (_image) {
			vkDestroyImage(Graphics::DEFAULT->device(), _image, nullptr);
			_image = nullptr;
		}

		if (_image_view) {
			vkDestroyImageView(Graphics::DEFAULT->device(), _image_view, nullptr);
			_image_view = nullptr;
		}

		if (_image_memory) {
			vkFreeMemory(Graphics::DEFAULT->device(), _image_memory, nullptr);
			_image_memory = nullptr;
		}
	}

	Image::~Image() {
		destroy();
	}

	VkImage Image::image() const {
		return _image;
	}

	VkImageView Image::image_view() const {
		return _image_view;
	}

	VkFormat Image::format() const {
		return _format;
	}
}

std::ostream &operator<<(std::ostream &os, VkFormat const &format) {
	return os << vulkan::Image::format_str(format);
}
