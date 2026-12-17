#pragma once

#include <cstdint>

#include <vulkan/vulkan_core.h>

#include "util/result.hpp"
#include "Error.hpp"

namespace vulkan {
	/**
	 * @brief Memory backed image
	 */
	class Image {
		public:
			static const std::string format_str(VkFormat format);

			static util::Result<Image, Error> create(
					VkExtent2D size,
					VkFormat format,
					VkImageUsageFlags usage,
					std::string const &debug_name
			);

			static util::Result<Image, Error> create(
					VkExtent2D size,
					VkFormat format,
					VkImageUsageFlags usage,
					std::string const &debug_name,
					VkImageAspectFlagBits aspect,
					VkMemoryPropertyFlagBits memory_properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
					VkImageTiling tiling = VK_IMAGE_TILING_OPTIMAL
				);

			Image();

			Image(const Image& other) = delete;
			Image(Image &&other);
			Image& operator=(const Image& other) = delete;
			Image& operator=(Image &&other);

			bool has_value() const;
			operator bool() const;

			void destroy();
			~Image();

			VkImage image() const;
			VkImageView image_view() const;
			VkFormat format() const;

			uint32_t width() const { return _size.width; }
			uint32_t height() const { return _size.height; }
			VkExtent2D size() const { return _size; }

		private:
			VkImage _image;
			VkImageView _image_view;
			VkDeviceMemory _image_memory;
			VkExtent2D _size;
			VkFormat _format;
	};
}

std::ostream &operator<<(std::ostream &os, VkFormat const &format);
