#pragma once

#include <functional>

#include <imgui.h>
#include <vulkan/vulkan.h>

#include "Semaphore.hpp"
#include "Window.hpp"
#include "imgui_impl_vulkan.h"
#include "vulkan/vulkan_core.h"
#include "util/result.hpp"

namespace vulkan {
	class Graphics;

	class UIRenderPipeline {
		public:
			UIRenderPipeline(Window &window);
			~UIRenderPipeline();

			void submit(
				std::function<void()> ui_callback,
				Window &window
			);

		private:
			void _create_descriptor_pool();
			void _init_im_gui();

			void _render_frame(ImDrawData *draw_data, Window &window);

			util::Result<VkRenderPass, Error> _create_render_pass(Window &window);

		private:
			VkDescriptorPool _descriptor_pool;
			ImGuiIO *_io;
			VkClearValue _clear_value;
			VkRenderPass _render_pass;
	};
}
