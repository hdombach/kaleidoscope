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
			using Ptr = std::unique_ptr<UIRenderPipeline>;
		public:
			UIRenderPipeline() = default;
			static util::Result<UIRenderPipeline::Ptr, Error> create(Window &window);

			UIRenderPipeline(UIRenderPipeline const &other) = delete;
			UIRenderPipeline(UIRenderPipeline &&other);

			UIRenderPipeline &operator=(UIRenderPipeline const &other) = delete;
			UIRenderPipeline &operator=(UIRenderPipeline &&other);

			void destroy();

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
			ImGuiContext *_ctx = nullptr;
			VkDescriptorPool _descriptor_pool = nullptr;
			ImGuiIO *_io = nullptr;
			VkClearValue _clear_value;
			VkRenderPass _render_pass = nullptr;
	};
}
