#include "Window.hpp"
#include "util/log.hpp"

#include <imgui_impl_vulkan.h>

#include <vulkan/graphics.hpp>
#include <vulkan/vulkan_core.h>
#include <util/Util.hpp>


namespace vulkan {
	Window::Window(Window &&other) {
		this->~Window();

		_width = other._width;
		_height = other._height;
		_frame_index = other._frame_index;
		_swapchain_rebuild = other._swapchain_rebuild;
		_swapchain = util::move_ptr(other._swapchain);
		_physical_device = util::move_ptr(other._physical_device);
		_device = util::move_ptr(other._device);
		_surface = util::move_ptr(other._surface);
		_render_pass = util::move_ptr(other._render_pass);
		_surface_format = other._surface_format;
		_frames = std::move(other._frames);
		_semaphores = std::move(other._semaphores);
	}

	Window &Window::operator=(Window &&other) {
		this->~Window();

		_width = other._width;
		_height = other._height;
		_frame_index = other._frame_index;
		_swapchain_rebuild = other._swapchain_rebuild;
		_swapchain = util::move_ptr(other._swapchain);
		_physical_device = util::move_ptr(other._physical_device);
		_device = util::move_ptr(other._device);
		_surface = util::move_ptr(other._surface);
		_render_pass = util::move_ptr(other._render_pass);
		_surface_format = other._surface_format;
		_frames = std::move(other._frames);
		_semaphores = std::move(other._semaphores);

		return *this;
	}

	util::Result<Window::Ptr, Error> Window::create() {
		auto ptr = std::make_unique<Window>();

		glfwGetFramebufferSize(Graphics::DEFAULT->window(), &ptr->_width, &ptr->_height);

		ptr->_device = Graphics::DEFAULT->device();
		ptr->_physical_device = Graphics::DEFAULT->physical_device();
		ptr->_surface = Graphics::DEFAULT->surface();

		ptr->_swapchain_rebuild = true;

		if (auto err = ptr->_select_surface_format().move_or(ptr->_surface_format)) {
			return Error(ErrorType::VULKAN, "Could not select surface format when recreating window", *err);
		}

		return ptr;
	}

	Window::~Window() {
		_width = _height = 0;
		_swapchain_rebuild = false;

		if (_swapchain) {
			vkDestroySwapchainKHR(_device, _swapchain, nullptr);
			_swapchain = nullptr;
		}

		if (_render_pass) {
			vkDestroyRenderPass(_device, _render_pass, nullptr);
			_render_pass = nullptr;
		}

		_destroy_frames();

		if (_surface) {
			vkDestroySurfaceKHR(Graphics::DEFAULT->instance(), _surface, nullptr);
		}

		for (auto &semaphore : _semaphores) {
			semaphore.render_finished.destroy();
			semaphore.image_acquired.destroy();
		}
	}

	util::Result<void, Error> Window::begin_frame() {
		glfwPollEvents();

		if (_swapchain_rebuild || _swapchain == nullptr) {
			glfwGetFramebufferSize(Graphics::DEFAULT->window(), &_width, &_height);

			if (_width > 0 && _height > 0) {
				ImGui_ImplVulkan_SetMinImageCount(IMAGE_COUNT);
				if (auto err = _recreate_window().move_or()) {
					return Error(ErrorType::MISC, "Could not rebuild window", *err);
				}
				_swapchain_rebuild = false;
			} else {
				return Error(ErrorType::BEGIN_FAILED, "Window is not visible");
			}
		}

		auto err = vkAcquireNextImageKHR(_device, _swapchain, UINT64_MAX, *_semaphores[_semaphore_index].image_acquired, nullptr, &_frame_index);
		if (err == VK_ERROR_OUT_OF_DATE_KHR || err ==  VK_SUBOPTIMAL_KHR) {
			_swapchain_rebuild = true;
			return Error(ErrorType::BEGIN_FAILED, "Could not acquire frame");
		}

		if (err != VK_SUCCESS) {
			log_error(VkError(err));
			return Error(ErrorType::BEGIN_FAILED, "Could not acquire frame", VkError(err));
		}

		if (auto err = frame().fence.wait()) {
			log_error(VkError(err));
		}

		{
			auto begin_info = VkCommandBufferBeginInfo{};
			begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
			begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
			if (auto err = vkBeginCommandBuffer(frame().command_buffer, &begin_info)) {
				return Error(ErrorType::BEGIN_FAILED, "Could not begin command buffer", VkError(err));
			}
		}

		return {};
	}

	void Window::end_frame() {
		auto &frame = _frames[_frame_index];
		if (auto err = vkEndCommandBuffer(frame.command_buffer)) {
			log_error(VkError(err));
		}

		auto wait_stages = std::vector<VkPipelineStageFlags>{VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};

		auto submit_info = VkSubmitInfo{};
		submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
		submit_info.waitSemaphoreCount = 1;
		submit_info.pWaitSemaphores = &_semaphores[_semaphore_index].image_acquired.get();
		submit_info.pWaitDstStageMask = wait_stages.data();
		submit_info.commandBufferCount = 1;
		submit_info.pCommandBuffers = &frame.command_buffer;
		submit_info.signalSemaphoreCount = 1;
		submit_info.pSignalSemaphores = &_semaphores[_semaphore_index].render_finished.get();

		if (auto err = frame.fence.reset()) {
			log_error(VkError(err));
		}

		if (auto err = vkQueueSubmit(
				Graphics::DEFAULT->queue(),
				1,
				&submit_info,
				*frame.fence
		)) {
			//TODO: recover fence on or something on failure
			log_error(VkError(err));
		}

		/* Present */
		if (_swapchain_rebuild) return;

		{
			auto info = VkPresentInfoKHR{};
			info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
			info.waitSemaphoreCount = 1;
			info.pWaitSemaphores = &_semaphores[_semaphore_index].render_finished.get();
			info.swapchainCount = 1;
			info.pSwapchains = &_swapchain;
			info.pImageIndices = &_frame_index;

			auto res = vkQueuePresentKHR(Graphics::DEFAULT->queue(), &info);
			if (res == VK_ERROR_OUT_OF_DATE_KHR || res == VK_SUBOPTIMAL_KHR) {
				_swapchain_rebuild = true;
				return;
			}

			if (res) {
				log_error(VkError(res));
			}
		}

		if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
			ImGui::UpdatePlatformWindows();
			ImGui::RenderPlatformWindowsDefault();
		}


		_semaphore_index = (_semaphore_index + 1) % SEMAPHORE_COUNT;
	}


	Window::Frame &Window::frame() {
		return _frames[_frame_index];
	}

	VkSurfaceFormatKHR Window::surface_format() const {
		return _surface_format;
	}

	uint32_t Window::width() const {
		return _width;
	}

	uint32_t Window::height() const {
		return _height;
	}

	uint32_t Window::index() const {
		return _frame_index;
	}

	util::Result<VkSurfaceFormatKHR, Error> Window::_select_surface_format() {
		auto image_formats = std::array{
			VK_FORMAT_R8G8B8A8_UNORM,
			VK_FORMAT_B8G8R8A8_UNORM
		};

		auto color_space = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;

		uint32_t avail_count = 0;
		if (auto err = vkGetPhysicalDeviceSurfaceFormatsKHR(_physical_device, _surface, &avail_count, nullptr)) {
			return Error(ErrorType::VULKAN, "Could not query surface formats", VkError(err));
		}
		auto formats = std::vector<VkSurfaceFormatKHR>(avail_count);
		if (auto err = vkGetPhysicalDeviceSurfaceFormatsKHR(_physical_device, _surface, &avail_count, formats.data())) {
			return Error(ErrorType::VULKAN, "Could not query surface formats", VkError(err));
		}

		for (auto &image_format : image_formats) {
			for (auto &format : formats) {
				if (format.format == image_format && format.colorSpace == color_space) {
					return format;
				}
			}
		}
		return Error(ErrorType::VULKAN, "Could not find available format");
	}

	util::Result<VkPresentModeKHR, Error> Window::_select_present_mode() {
		uint32_t avail_count = 0;
		if (auto err = vkGetPhysicalDeviceSurfacePresentModesKHR(_physical_device, _surface, &avail_count, nullptr)) {
			return Error(ErrorType::VULKAN, "Could not query present modes", VkError(err));
		}
		auto modes = std::vector<VkPresentModeKHR>(avail_count);
		if (auto err = vkGetPhysicalDeviceSurfacePresentModesKHR(_physical_device, _surface, &avail_count, modes.data())) {
			return Error(ErrorType::VULKAN, "Could not query present modes", VkError(err));
		}

		for (auto &mode : modes) {
			if (mode == VK_PRESENT_MODE_FIFO_KHR) {
				return mode;
			}
		}

		return Error(ErrorType::VULKAN, "Could not find available format");
	}

	util::Result<void, Error> Window::_recreate_window() {
		auto device = vulkan::Graphics::DEFAULT->device();
		auto present_mode = VkPresentModeKHR{};
		if (auto err = _select_present_mode().move_or(present_mode)) {
			return Error(ErrorType::VULKAN, "Could not select present mode when recreating window", *err);
		}

		Graphics::DEFAULT->wait_idle();
		_destroy_frames();

		{
			auto old_swapchain = _swapchain;

			VkSwapchainCreateInfoKHR info = {};
			info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
			info.surface = _surface;
			info.minImageCount = IMAGE_COUNT;
			info.imageColorSpace = _surface_format.colorSpace;
			info.imageFormat = _surface_format.format;
			info.imageArrayLayers = 1;
			info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
			info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
			info.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
			info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
			info.presentMode = present_mode;
			info.clipped = VK_TRUE;
			info.oldSwapchain = old_swapchain;

			auto capabilities = VkSurfaceCapabilitiesKHR();
			util::require(
				vkGetPhysicalDeviceSurfaceCapabilitiesKHR(_physical_device, _surface, &capabilities),
				"Failed to get surface capabilities"
			);

			if (info.minImageCount < capabilities.minImageCount) {
				info.minImageCount = capabilities.minImageCount;
			} else if (
				capabilities.maxImageCount != 0
					&& info.minImageCount > capabilities.maxImageCount
			) {
				info.minImageCount = capabilities.maxImageCount;
			}

			if (capabilities.currentExtent.width == std::numeric_limits<uint32_t>::max()) {
				info.imageExtent.width = _width;
				info.imageExtent.height = _height;
			} else {
				info.imageExtent.width = _width = capabilities.currentExtent.width;
				info.imageExtent.height = _height = capabilities.currentExtent.height;
			}

			if (auto err = vkCreateSwapchainKHR(device, &info, nullptr, &_swapchain)) {
				return Error(ErrorType::VULKAN, "Could not create swapchain", VkError(err));
			}

			uint32_t image_count = 0;
			if (auto err = vkGetSwapchainImagesKHR(device, _swapchain, &image_count, nullptr)) {
				return Error(ErrorType::VULKAN, "Could not query swapchain image count", VkError(err));
			}
			if (image_count != IMAGE_COUNT) {
				//TODO: driver might return different count
				return Error(
					ErrorType::VULKAN,
					std::format("Image count does not match expected count ({} != {})", image_count, IMAGE_COUNT)
				);
			}
			
			auto images = std::array<VkImage, IMAGE_COUNT>();
			if (auto err = vkGetSwapchainImagesKHR(device, _swapchain, &image_count, images.data())) {
				return Error(ErrorType::VULKAN, "Could not acquire swapchain images", VkError(err));
			}

			for (uint32_t i = 0; i < IMAGE_COUNT; i++) {
				_frames[i].image = images[i];
			}

			if (old_swapchain) {
				vkDestroySwapchainKHR(device, old_swapchain, nullptr);
			}
		}

		{
			if (_render_pass) {
				vkDestroyRenderPass(Graphics::DEFAULT->device(), _render_pass, nullptr);
				_render_pass = nullptr;
			}
			auto attachment = VkAttachmentDescription{};
			attachment.format = _surface_format.format;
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
			if (auto err = vkCreateRenderPass(device, &info, nullptr, &_render_pass)) {
				return Error(ErrorType::VULKAN, "Could not create render pass", VkError(err));
			}
		}

		{
			auto info = VkImageViewCreateInfo{};
			info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
			info.viewType = VK_IMAGE_VIEW_TYPE_2D;
			info.format = _surface_format.format;
			info.components.r = VK_COMPONENT_SWIZZLE_R;
			info.components.g = VK_COMPONENT_SWIZZLE_G;
			info.components.b = VK_COMPONENT_SWIZZLE_B;
			info.components.a = VK_COMPONENT_SWIZZLE_A;
			auto image_range = VkImageSubresourceRange{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
			info.subresourceRange = image_range;
			for (uint32_t i = 0; i < IMAGE_COUNT; i++) {
				auto &f = _frames[i];
				info.image = f.image;
				if (auto err = vkCreateImageView(device, &info, nullptr, &f.image_view)) {
					return Error(ErrorType::VULKAN, "Could not create image view", VkError(err));
				}
			}
		}

		{
			auto attachment = VkImageView{};

			auto info = VkFramebufferCreateInfo{};
			info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
			info.renderPass = _render_pass;
			info.attachmentCount = 1;
			info.attachmentCount = 1;
			info.pAttachments = &attachment;
			info.width = _width;
			info.height = _height;
			info.layers = 1;

			for (uint32_t i = 0; i < IMAGE_COUNT; i++) {
				attachment = _frames[i].image_view;
				if (auto err = vkCreateFramebuffer(device, &info, nullptr, &_frames[i].framebuffer)) {
					return Error(ErrorType::VULKAN, "Could not create framebuffer", VkError(err));
				}
			}

		}

		for (uint32_t i = 0; i < IMAGE_COUNT; i++) {
			auto &f = _frames[i];
			{
				auto info = VkCommandBufferAllocateInfo{};
				info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
				info.commandPool = Graphics::DEFAULT->command_pool();
				info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
				info.commandBufferCount = 1;
				if (auto err = vkAllocateCommandBuffers(device, &info, &f.command_buffer)) {
					return Error(
						ErrorType::VULKAN,
						"Could not allocate command buffers",
						VkError(err)
					);
				}
			}

			if (auto err = Fence::create().move_or(f.fence)) {
				return Error(ErrorType::VULKAN, "Could not setup frame fence", VkError(*err));
			}
		}

		for (uint32_t i = 0; i < SEMAPHORE_COUNT; i++) {
			if (auto err = Semaphore::create(
				std::format("Image acquired semaphore {}", i)
			).move_or(_semaphores[i].image_acquired)) {
				return Error(ErrorType::VULKAN, "Could not create image acquired semaphore", VkError(*err));
			}

			if (auto err = Semaphore::create(
				std::format("Render finished semaphore {}", i)
			).move_or(_semaphores[i].render_finished)) {
				return Error(ErrorType::VULKAN, "Could not create render finished semaphore", VkError(*err));
			}
		}

		return {};
	}

	void Window::_destroy_frames() {
		for (auto &frame : _frames) {
			vkFreeCommandBuffers(_device, Graphics::DEFAULT->command_pool(), 1, &frame.command_buffer);

			vkDestroyImageView(_device, frame.image_view, nullptr);

			vkDestroyFramebuffer(_device, frame.framebuffer, nullptr);

			frame = {};
		}
	}
}
