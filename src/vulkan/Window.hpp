#pragma once

#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan.hpp>

#include "util/result.hpp"
#include "Error.hpp"
#include "Fence.hpp"
#include "Semaphore.hpp"

namespace vulkan {
	class Window {
		public:
			//TODO: need more permanent method
#if defined(__APPLE__)
			static constexpr uint32_t IMAGE_COUNT = 2;
#else
			static constexpr uint32_t IMAGE_COUNT = 3;
#endif
			static constexpr uint32_t SEMAPHORE_COUNT = IMAGE_COUNT + 1;

			struct Frame {
				VkCommandBuffer command_buffer = nullptr;
				Fence fence;
				VkImage image = nullptr;
				VkImageView image_view = nullptr;
				VkFramebuffer framebuffer = nullptr;
			};

			struct SemaphoreSet {
				Semaphore image_acquired;
				Semaphore render_finished;
			};

			using Ptr = std::unique_ptr<Window>;

		public:
			Window() = default;

			Window(Window &&other);
			Window &operator=(Window &&other);

			Window(Window const &other) = delete;
			Window &operator=(Window const &other) = delete;

			static util::Result<Ptr, Error> create();

			~Window();

			util::Result<void, Error> begin_frame();
			void end_frame();

			Frame &frame();
			VkSurfaceFormatKHR surface_format() const;
			uint32_t width() const;
			uint32_t height() const;

			uint32_t index() const;

		private:
			util::Result<VkSurfaceFormatKHR, Error> _select_surface_format();
			util::Result<VkPresentModeKHR, Error> _select_present_mode();

			util::Result<void, Error> _recreate_window();

			void _destroy_frames();
		private:
			int _width = 0, _height = 0;
			uint32_t _frame_index = 0;
			uint32_t _semaphore_index = 0;
			bool _swapchain_rebuild = false;
			VkSwapchainKHR _swapchain = nullptr;
			VkPhysicalDevice _physical_device = nullptr;
			VkDevice _device = nullptr;
			VkSurfaceKHR _surface = nullptr;
			VkRenderPass _render_pass = nullptr;
			VkSurfaceFormatKHR _surface_format;
			std::array<Frame, IMAGE_COUNT> _frames;
			std::array<SemaphoreSet, SEMAPHORE_COUNT> _semaphores;
	};
}
