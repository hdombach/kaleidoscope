#include "StaticBuffer.hpp"

#include <vulkan/vulkan_core.h>

#include "util/log.hpp"
#include "util/result.hpp"
#include "graphics.hpp"

namespace vulkan {
	util::Result<StaticBuffer, Error> StaticBuffer::create(
		void *data,
		VkDeviceSize range,
		VkBufferUsageFlags usage,
		std::string const &debug_name
	) {
		auto result = StaticBuffer();

		result._range = range;

		VkBuffer staging_buffer;
		VkDeviceMemory staging_buffer_memory;
		
		if (range == 0) {
			return Error(ErrorType::EMPTY_BUFFER, "Cannot create empty static buffer");
		}

		Graphics::DEFAULT->create_buffer(
				range, 
				VK_BUFFER_USAGE_TRANSFER_SRC_BIT, 
				VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, 
				staging_buffer, 
				staging_buffer_memory);

		Graphics::DEFAULT->set_debug_name(staging_buffer, debug_name + " staging");
		Graphics::DEFAULT->set_debug_name(staging_buffer_memory, debug_name + " staging");

		void *mapped_data;
		auto res = vkMapMemory(
				Graphics::DEFAULT->device(), 
				staging_buffer_memory, 
				0, 
				range,
				0,
				&mapped_data);
		if (res != VK_SUCCESS) {
			return Error(ErrorType::VULKAN, "Cannot map memory", VkError(res));
		}

		memcpy(mapped_data, data, range);

		vkUnmapMemory(Graphics::DEFAULT->device(), staging_buffer_memory);

		Graphics::DEFAULT->create_buffer(
				range,
				usage,
				VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
				result._buffer,
				result._buffer_memory);

		Graphics::DEFAULT->set_debug_name(result._buffer, debug_name);
		Graphics::DEFAULT->set_debug_name(result._buffer_memory, debug_name);

		Graphics::DEFAULT->copy_buffer(staging_buffer, result._buffer, range);

		vkDestroyBuffer(Graphics::DEFAULT->device(), staging_buffer, nullptr);
		vkFreeMemory(Graphics::DEFAULT->device(), staging_buffer_memory, nullptr);

		staging_buffer = nullptr;
		staging_buffer_memory = nullptr;

		return {std::move(result)};
	}

	StaticBuffer::StaticBuffer(StaticBuffer &&other) {
		_buffer = other._buffer;
		other._buffer = nullptr;

		_buffer_memory = other._buffer_memory;
		other._buffer_memory = nullptr;

		_range = other._range;
	}

	StaticBuffer& StaticBuffer::operator=(StaticBuffer&& other) {
		destroy();

		_buffer = other._buffer;
		other._buffer = nullptr;

		_buffer_memory = other._buffer_memory;
		other._buffer_memory = nullptr;

		_range = other._range;

		return *this;
	}

	StaticBuffer::StaticBuffer():
		_buffer(nullptr),
		_buffer_memory(nullptr),
		_range(0)
	{}

	void StaticBuffer::destroy() {
		if (_buffer) {
			vkDestroyBuffer(Graphics::DEFAULT->device(), _buffer, nullptr);
			_buffer = nullptr;
		}
		if (_buffer_memory) {
			vkFreeMemory(Graphics::DEFAULT->device(), _buffer_memory, nullptr);
			_buffer_memory = nullptr;
		}
	}

	StaticBuffer::~StaticBuffer() {
		destroy();
	}

	VkBuffer StaticBuffer::buffer() { return _buffer; }

	const VkBuffer StaticBuffer::buffer() const { return _buffer; }

	VkDeviceSize StaticBuffer::range() const { return _range; }

	bool StaticBuffer::has_value() const {
		return _buffer != nullptr;
	}

	StaticBuffer::operator bool() const {
		return has_value();
	}
}
