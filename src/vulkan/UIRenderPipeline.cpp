#include <array>
#include <cstdint>
#include <functional>

#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan.h>
#include <imgui.h>
#include <imgui_impl_vulkan.h>

#include "UIRenderPipeline.hpp"
#include "defs.hpp"
#include "imgui_impl_glfw.h"
#include "imgui_impl_vulkan.h"
#include "util/Env.hpp"
#include "util/Util.hpp"
#include "util/log.hpp"
#include "util/file.hpp"
#include "graphics.hpp"

//https://github.com/ocornut/imgui/blob/master/examples/example_glfw_vulkan/main.cpp

namespace vulkan {
	util::Result<UIRenderPipeline::Ptr, Error> UIRenderPipeline::create(Window &window) {
		auto result = std::make_unique<UIRenderPipeline>();
		result->_clear_value.color.float32[0] = 0.1;
		result->_clear_value.color.float32[1] = 0.1;
		result->_clear_value.color.float32[2] = 0.1;
		result->_clear_value.color.float32[3] = 1.0;

		result->_create_descriptor_pool();
		if (auto err = result->_create_render_pass(window).move_or(result->_render_pass)) {
			return Error(ErrorType::MISC, "Could not create ui render pipeline", *err);
		}
		result->_init_im_gui();

		return result;
	}

	UIRenderPipeline::UIRenderPipeline(UIRenderPipeline &&other) {
		destroy();

		_ctx = util::move_ptr(other._ctx);
		_descriptor_pool = util::move_ptr(other._descriptor_pool);
		_io = util::move_ptr(other._io);
		_clear_value = std::move(other._clear_value);
		_render_pass = util::move_ptr(other._render_pass);
	}

	UIRenderPipeline& UIRenderPipeline::operator=(UIRenderPipeline &&other) {
		destroy();

		_ctx = util::move_ptr(other._ctx);
		_descriptor_pool = util::move_ptr(other._descriptor_pool);
		_io = util::move_ptr(other._io);
		_clear_value = std::move(other._clear_value);
		_render_pass = util::move_ptr(other._render_pass);

		return *this;
	}

	void UIRenderPipeline::destroy() {
		if (_ctx) {
			util::require(vkDeviceWaitIdle(Graphics::DEFAULT->device()));
			ImGui_ImplVulkan_Shutdown();
			ImGui_ImplGlfw_Shutdown();
			ImGui::DestroyContext(_ctx);
			_ctx = nullptr;
		}

		if (_descriptor_pool) {
			vkDestroyDescriptorPool(Graphics::DEFAULT->device(), _descriptor_pool, nullptr);
			_descriptor_pool = nullptr;
		}

		if (_render_pass) {
			vkDestroyRenderPass(Graphics::DEFAULT->device(), _render_pass, nullptr);
			_render_pass = nullptr;
		}
	}

	UIRenderPipeline::~UIRenderPipeline() {
		destroy();
	}

	void UIRenderPipeline::submit(
			std::function<void()> ui_callback,
			Window &window
	) {
		ImGui_ImplVulkan_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		ui_callback();

		ImGui::Render();
		auto main_draw_data = ImGui::GetDrawData();
		const bool main_is_minimized = (main_draw_data->DisplaySize.x <= 0.0f || main_draw_data->DisplaySize.y <= 0.0f);

		if (!main_is_minimized) {
			_render_frame(main_draw_data, window);
		}

		if (_io->ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
			//ImGui::UpdatePlatformWindows();
			//ImGui::RenderPlatformWindowsDefault();
		}
	}

	void UIRenderPipeline::_create_descriptor_pool() {
		auto pool_sizes = std::array<VkDescriptorPoolSize, 11>{{
			{ VK_DESCRIPTOR_TYPE_SAMPLER, 1000 },
			{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1000 },
			{ VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1000 },
			{ VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1000 },
			{ VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1000 },
			{ VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER, 1000 },
			{ VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1000 },
			{ VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1000 },
			{ VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1000 },
			{ VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 1000 },
			{ VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1000 }
		}};

		auto pool_info = VkDescriptorPoolCreateInfo{};
		pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
		pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
		pool_info.maxSets = 1000 * pool_sizes.size();
		pool_info.poolSizeCount = pool_sizes.size();
		pool_info.pPoolSizes = pool_sizes.data();

		util::require(vkCreateDescriptorPool(Graphics::DEFAULT->device(), &pool_info, nullptr, &_descriptor_pool));
	}

	void UIRenderPipeline::_init_im_gui() {
		int w, h;
		glfwGetFramebufferSize(Graphics::DEFAULT->window(), &w, &h);

		IMGUI_CHECKVERSION();
		_ctx = ImGui::CreateContext();

		_io = &ImGui::GetIO();
		_io->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
		_io->ConfigFlags |= ImGuiConfigFlags_DockingEnable;
		_io->ConfigFlags |= ImGuiConfigFlags_ViewportsEnable; // allows imgui windows to be dragged outisde of main window
		log_info() << "Font path is " << util::g_env.working_dir << "/assets/Helvetica.ttc" << std::endl;
		//TODO: error handling
		_io->Fonts->AddFontFromFileTTF(util::env_file_path("./assets/Helvetica.ttc").value().c_str(), 14);


		#define ICON_MIN_FA 0xe005
		#define ICON_MAX_FA 0xf8ff

		auto config = ImFontConfig();
		config.MergeMode = true;
		static ImWchar ranges[] = { ICON_MIN_FA, ICON_MAX_FA, 0 };
		_io->Fonts->AddFontFromFileTTF(util::env_file_path("./assets/fontawesome-webfont.ttf").value().c_str(), 14, &config, ranges);


		ImGui::StyleColorsDark();

		auto& style = ImGui::GetStyle();
		style.WindowRounding = 10.0f;


		ImGui_ImplGlfw_InitForVulkan(Graphics::DEFAULT->window(), true);
		auto init_info = ImGui_ImplVulkan_InitInfo{};
		init_info.Instance = Graphics::DEFAULT->instance();
		init_info.PhysicalDevice = Graphics::DEFAULT->physical_device();
		init_info.Device = Graphics::DEFAULT->device();
		init_info.QueueFamily = Graphics::DEFAULT->get_queue_index().value();
		init_info.Queue = Graphics::DEFAULT->queue();
		init_info.DescriptorPool = _descriptor_pool;
		init_info.MinImageCount = Window::IMAGE_COUNT;
		init_info.ImageCount = Window::IMAGE_COUNT;
		init_info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
		init_info.PipelineInfoMain.RenderPass = _render_pass;
		init_info.PipelineInfoMain.Subpass = 0;

		ImGui_ImplVulkan_Init(&init_info);
	}

	void UIRenderPipeline::_render_frame(
		ImDrawData* drawData,
		Window &window 
	) {
		auto pass_begin_info = VkRenderPassBeginInfo{};
		pass_begin_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		pass_begin_info.renderPass = _render_pass;
		pass_begin_info.framebuffer = window.frame().framebuffer;
		pass_begin_info.renderArea.extent.width = window.width();
		pass_begin_info.renderArea.extent.height = window.height();
		pass_begin_info.clearValueCount = 1;
		pass_begin_info.pClearValues = &_clear_value;
		vkCmdBeginRenderPass(
			window.frame().command_buffer,
			&pass_begin_info,
			VK_SUBPASS_CONTENTS_INLINE
		);

		ImGui_ImplVulkan_RenderDrawData(drawData, window.frame().command_buffer);

		vkCmdEndRenderPass(window.frame().command_buffer);
	}

	util::Result<VkRenderPass, Error> UIRenderPipeline::_create_render_pass(Window &window) {
		auto attachment = VkAttachmentDescription{};
		attachment.format = window.surface_format().format;
		attachment.samples = VK_SAMPLE_COUNT_1_BIT;
		// sometimes set to don't care in example code
		attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		attachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
		auto color_attachment = VkAttachmentReference{};
		color_attachment.attachment = 0;
		color_attachment.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		auto subpass = VkSubpassDescription{};
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = 1;
		subpass.pColorAttachments = &color_attachment;
		auto dependency = VkSubpassDependency{};
		dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
		dependency.dstSubpass = 0;
		dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		dependency.srcAccessMask = 0;
		dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
		auto info = VkRenderPassCreateInfo{};
		info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
		info.attachmentCount = 1;
		info.pAttachments = &attachment;
		info.subpassCount = 1;
		info.pSubpasses = &subpass;
		info.dependencyCount = 1;
		info.pDependencies = &dependency;

		VkRenderPass render_pass;

		if (auto err = vkCreateRenderPass(Graphics::DEFAULT->device(), &info, nullptr, &render_pass)) {
			return Error(ErrorType::VULKAN, "Could not create render pass", VkError(err));
		}

		return render_pass;
	}
}
