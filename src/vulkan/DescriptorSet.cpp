#include "DescriptorSet.hpp"
#include "util/Util.hpp"
#include "util/log.hpp"

#include <vulkan/vulkan_core.h>

namespace vulkan {
	using util::f;

	const char *descriptor_type_str(VkDescriptorType const &t) {
		switch (t) {
			case VK_DESCRIPTOR_TYPE_SAMPLER:
				return "VK_DESCRIPTOR_TYPE_SAMPLER";
			case VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:
				return "VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER";
			case VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE:
				return "VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE";
			case VK_DESCRIPTOR_TYPE_STORAGE_IMAGE:
				return "VK_DESCRIPTOR_TYPE_STORAGE_IMAGE";
			case VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER:
				return "VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER";
			case VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER:
				return "VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER";
			case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
				return "VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER";
			case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER:
				return "VK_DESCRIPTOR_TYPE_STORAGE_BUFFER";
			case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC:
				return "VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC";
			case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC:
				return "VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC";
			case VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT:
				return "VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT";
			case VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK:
				return "VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK";
			case VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR:
				return "VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR";
			case VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_NV:
				return "VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_NV";
			case VK_DESCRIPTOR_TYPE_SAMPLE_WEIGHT_IMAGE_QCOM:
				return "VK_DESCRIPTOR_TYPE_SAMPLE_WEIGHT_IMAGE_QCOM";
			case VK_DESCRIPTOR_TYPE_BLOCK_MATCH_IMAGE_QCOM:
				return "VK_DESCRIPTOR_TYPE_BLOCK_MATCH_IMAGE_QCOM";
			case VK_DESCRIPTOR_TYPE_MUTABLE_EXT:
				return "VK_DESCRIPTOR_TYPE_MUTABLE_EXT";
			case VK_DESCRIPTOR_TYPE_MAX_ENUM:
				return "VK_DESCRIPTOR_TYPE_MAX_ENUM";
		}
		return "Unknown VkDescriptorType";
	}
	
	util::Result<DescriptorSetLayout, Error> DescriptorSetLayout::create(
		std::vector<DescAttachment> const &attachments
	) {
		auto layout = DescriptorSetLayout();
		layout._desc_attachments = attachments;

		uint32_t i = 0;
		auto bindings = std::vector<VkDescriptorSetLayoutBinding>();

		for (auto &attachment : attachments) {
			VkDescriptorSetLayoutBinding binding;
			if (auto err = attachment.descriptor_binding().move_or(binding)) {
				return Error(
					ErrorType::SHADER_RESOURCE,
					util::f("Could not resolve descriptor set layout for binding ", i),
					err.value()
				);
			}
			binding.binding = i;
			bindings.push_back(binding);
			i++;
		}

		auto layout_info = VkDescriptorSetLayoutCreateInfo{};
		layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		layout_info.pBindings = bindings.data();
		layout_info.bindingCount = static_cast<uint32_t>(bindings.size());

		auto r= vkCreateDescriptorSetLayout(
			Graphics::DEFAULT->device(),
			&layout_info,
			nullptr,
			&layout._layout
		);

		if (r != VK_SUCCESS) {
			return Error(ErrorType::INVALID_ARG, "Could not create desriptor set layout", VkError(r));
		}

		return layout;
	}

	DescriptorSetLayout::DescriptorSetLayout(DescriptorSetLayout &&other) {
		_layout = util::move_ptr(other._layout);
		_desc_attachments = std::move(other._desc_attachments);
	}

	DescriptorSetLayout& DescriptorSetLayout::operator=(DescriptorSetLayout &&other) {
		destroy();

		_layout = util::move_ptr(other._layout);
		_desc_attachments = std::move(other._desc_attachments);

		return *this;
	}

	void DescriptorSetLayout::destroy() {
		if (_layout) {
			vkDestroyDescriptorSetLayout(
				Graphics::DEFAULT->device(),
				_layout,
				nullptr
			);
			_layout = nullptr;
		}
	}

	DescriptorSetLayout::~DescriptorSetLayout() { destroy(); }

	bool DescriptorSetLayout::has_value() const { return _layout; }

	DescriptorSetLayout::operator bool() const { return has_value(); }

	VkDescriptorSetLayout const &DescriptorSetLayout::layout() const {
		return _layout;
	}

	std::vector<DescAttachment> const &DescriptorSetLayout::desc_attachments() const {
		return _desc_attachments;
	}

	util::Result<DescriptorSets, Error> DescriptorSets::create(
		std::vector<DescAttachment> &attachments,
		uint32_t count,
		DescriptorSetLayout const &layout,
		DescriptorPool const &pool,
		std::string const &debug_name
	) {
		if (!layout.has_value()) {
			return Error(ErrorType::INVALID_ARG, "Layout must be initialized");
		}
		if (!pool.descriptor_pool()) {
			return Error(ErrorType::INVALID_ARG, "Descriptor pool must be initialized");
		}

		auto layouts = std::vector<VkDescriptorSetLayout>(count, layout.layout());

		auto set = DescriptorSets();
		set._descriptor_pool = &pool;

		auto alloc_info = VkDescriptorSetAllocateInfo{};
		alloc_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
		alloc_info.descriptorPool = pool.descriptor_pool();
		alloc_info.descriptorSetCount = count;
		alloc_info.pSetLayouts = layouts.data();

		set._descriptor_sets.resize(count);
		auto res = vkAllocateDescriptorSets(
			Graphics::DEFAULT->device(),
			&alloc_info,
			set._descriptor_sets.data()
		);
		if (res != VK_SUCCESS) {
			return Error(
				ErrorType::VULKAN,
				"Cannot allocate descriptor sets",
				VkError(res)
			);
		}

		{
			size_t i = 0;
			for (auto ds : set._descriptor_sets) {
				Graphics::DEFAULT->set_debug_name(ds, util::f(debug_name, " #", std::to_string(i)));
				i++;
			}
		}

		for (uint32_t i = 0; i < count; i++) {
			auto writes = std::vector<VkWriteDescriptorSet>();
			int binding = 0;
			for (auto &attachment : attachments) {
				auto write = VkWriteDescriptorSet{};
				if (auto err = attachment.descriptor_write(i).move_or(write)) {
					return Error(
						ErrorType::SHADER_RESOURCE,
						util::f("Could not resolve descriptor write for binding ", binding),
						err.value()
					);
				}
				write.dstBinding = binding;
				write.dstSet = set._descriptor_sets[i];
				writes.push_back(write);
				binding++;
			}
			vkUpdateDescriptorSets(
				Graphics::DEFAULT->device(),
				static_cast<uint32_t>(writes.size()),
				writes.data(),
				0,
				nullptr
			);
		}

		return set;
	}

	DescriptorSets::DescriptorSets(DescriptorSets &&other) {
		_descriptor_sets = std::move(other._descriptor_sets);

		_descriptor_pool = other._descriptor_pool;
		other._descriptor_pool = nullptr;
	}

	DescriptorSets &DescriptorSets::operator=(DescriptorSets &&other) {
		destroy();

		_descriptor_sets = std::move(other._descriptor_sets);

		_descriptor_pool = other._descriptor_pool;
		other._descriptor_pool = nullptr;

		return *this;
	}

	void DescriptorSets::destroy() {
		if (_descriptor_sets.size() > 0) {
			log_assert(_descriptor_pool->descriptor_pool(), "Descriptor pool must exist");
			vkFreeDescriptorSets(
				Graphics::DEFAULT->device(),
				_descriptor_pool->descriptor_pool(),
				_descriptor_sets.size(),
				_descriptor_sets.data()
			);
			_descriptor_sets.clear();
		}
	}

	DescriptorSets::~DescriptorSets() { destroy(); }

	bool DescriptorSets::has_value() const {
		return _descriptor_sets.size() > 0;
	}

	DescriptorSets::operator bool() const {
		return has_value();
	}

	VkDescriptorSet const DescriptorSets::descriptor_set(uint32_t frame_index) const {
		return _descriptor_sets[frame_index];
	}
}
