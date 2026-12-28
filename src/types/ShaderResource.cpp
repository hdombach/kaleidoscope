#include <algorithm>
#include <string>
#include <stdlib.h>
#include <vector>

#include <glm/glm.hpp>

#include "ShaderResource.hpp"
#include "util/log.hpp"
#include "vulkan/MappedUniform.hpp"
#include "vulkan/Texture.hpp"
#include "util/format.hpp"

namespace types {
	ShaderResource::Ptr ShaderResource::create_primitive(
			std::string name,
			uint32_t val
	) {
		auto result = new ShaderResource(name, Type::Uint);
		result->_as_float = val;
		result->_primitive_size = sizeof(uint32_t);
		result->_declaration = std::format("uint {}", name);
		result->_uniform_declaration = result->_glsl_declaration = "uint";
		result->_alignment = 4;
		return Ptr(result);
	}

	ShaderResource::Ptr ShaderResource::create_primitive(
			std::string name,
			float val
	) {
		auto result = new ShaderResource(name, Type::Float);
		result->_as_float = val;
		result->_primitive_size = sizeof(float);
		result->_declaration = std::format("float {}", name);
		result->_uniform_declaration = result->_glsl_declaration = "float";
		result->_alignment = 4;
		return Ptr(result);
	}

	ShaderResource::Ptr ShaderResource::create_primitive(
			std::string name,
			glm::mat4 mat
	) {
		auto result = new ShaderResource(name, Type::Mat4);
		result->_as_mat4 = mat;
		result->_primitive_size = sizeof(mat);
		result->_declaration = std::format("mat4 {}", name);
		result->_uniform_declaration = result->_glsl_declaration = "mat4";
		result->_alignment = 16;
		return Ptr(result);
	}

	ShaderResource::Ptr ShaderResource::create_primitive(
			std::string name,
			glm::vec3 vec
	) {
		auto result = new ShaderResource(name, Type::Vec3);
		result->_as_vec3 = vec;
		result->_primitive_size = sizeof(vec);
		result->_declaration = std::format("vec3 {}", name);
		result->_uniform_declaration = result->_glsl_declaration = "vec3";
		result->_alignment = 16;
		return Ptr(result);
	}

	ShaderResource::Ptr ShaderResource::create_color(std::string name, glm::vec3 color) {
	auto result = create_primitive(name, color);
	result->_type = Type::Color3;
	return result;
}

ShaderResource::Ptr ShaderResource::create_texture(
			std::string name,
			const vulkan::Texture *texture
	) {
		auto result = new ShaderResource(name, Type::Texture);
		result->_as_texture = texture;
		result->_primitive_size = sizeof(uint32_t);
		result->_declaration = std::format("sampler2D {}", name);
		result->_glsl_declaration = "sampler2D"; // reference to a list of textures
		result->_uniform_declaration = "uint";
		result->_alignment = 4;
		return Ptr(result);
	}

	bool ShaderResource::is_primitive() const {
		switch (_type) {
			case Type::Uint:
			case Type::Mat4:
			case Type::Vec3:
			case Type::Float:
			case Type::Color3:
				return true;
			default:
				return false;
		}
	}

	cg::TemplObj ShaderResource::templ_declaration() const {
		return cg::TemplObj{
			{"uniform_type", _uniform_declaration},
			{"arg_type", _glsl_declaration},
			{"name", _name},
			{"is_texture", type() == Type::Texture}
		};
	}

	util::Result<void, BaseError> ShaderResource::set_texture(const vulkan::Texture *texture) {
		if (type() == Type::Texture) {
			if (texture != _as_texture) {
				_set_dirty_bit();
				_as_texture = texture;
			}
			return {};
		} else {
			return BaseError("Invalid arg: ShaderResource is not a texture");
		}
	}

	util::Result<vulkan::Texture const *, void> ShaderResource::as_texture() const {
		if (type() == Type::Texture) {
			return _as_texture;
		} else {
			return {};
		}
	}

	util::Result<void, BaseError> ShaderResource::set_mat4(glm::mat4 const &val) {
		if (type() == Type::Mat4) {
			if (val != _as_mat4) {
				_set_dirty_bit();
				_as_mat4 = val;
			}
			return {};
		} else {
			return BaseError("Invalid arg: ShaderResource is not a mat4");
		}
	}
	util::Result<glm::mat4, void> ShaderResource::as_mat4() const {
		if (type() == Type::Mat4) {
			return _as_mat4;
		} else {
			return {};
		}
	}

	util::Result<void, BaseError> ShaderResource::set_vec3(glm::vec3 const &val) {
		using namespace std::chrono_literals;

		if (type() == Type::Vec3) {
			if (val != _as_vec3) {
				_set_dirty_bit();
				_as_vec3 = val;
			}
			return {};
		} else {
			return BaseError("Invalid arg: ShaderResource is not a vec3");
		}
	}

	util::Result<glm::vec3, void> ShaderResource::as_vec3() const {
		if (type() == Type::Vec3) {
			return _as_vec3;
		} else {
			return {};
		}
	}

	util::Result<void, BaseError> ShaderResource::set_color3(const glm::vec3 &val) {
		if (type() == Type::Color3) {
			if (val != _as_vec3) {
				_set_dirty_bit();
				_as_vec3 = val;
			}
			return {};
		} else {
			return BaseError("Invalid arg: ShaderResource is not a color");
		}
	}

	util::Result<glm::vec3, void> ShaderResource::as_color3() const {
		if (type() == Type::Color3) {
			return _as_vec3;
		} else {
			return {};
		}
	}

	util::Result<void, BaseError> ShaderResource::set_float(float val) {
		if (type() == Type::Float) {
			if (val != _as_float) {
				_set_dirty_bit();
				_as_float = val;
			}
			return {};
		} else {
			return BaseError("Invalid arg: ShaderResource is not a float");
		}
	}

	util::Result<float, void> ShaderResource::as_float() const {
		if (type() == Type::Float) {
			return _as_float;
		} else {
			return {};
		}
	}

	util::Result<void, BaseError> ShaderResource::set_uint32(uint32_t val) {
		if (type() == Type::Uint) {
			if (val != _as_uint32) {
				_set_dirty_bit();
				_as_uint32 = val;
			}
			return {};
		} else {
			return BaseError("Invalid arg: ShaderResource is not an int");
		}
	}

	util::Result<uint32_t, void> ShaderResource::as_uint32() const {
		if (type() == Type::Uint) {
			return _as_uint32;
		} else {
			return {};
		}
	}


	ShaderResource::ShaderResource(std::string const &name, Type type):
		_name(name),
		_primitive_size(0),
		_type(type),
		_dirty_bit(true)
	{
	}

	void ShaderResource::_set_dirty_bit() {
		_dirty_bit = true;
	}

	ShaderResources::ShaderResources(ShaderResources const *parent):
		_resources(),
		_range(0),
		_parent(parent)
	{
		add_resource(ShaderResource::create_primitive("node_id", static_cast<uint32_t>(0)));
		add_resource(ShaderResource::create_primitive("object_transformation", glm::mat4(1.0)));
	}

	void ShaderResources::add_resource(ShaderResource::Ptr &&resource) {
		log_assert(resource.get(), "Valid resource must be passed");
		log_assert(resource->alignment(), "Resource with nonzero alignment must be provided");
		for (auto &r : _resources) {
			if (r->name() == resource->name()) {
				return;
			}
		}
		log_trace() << "Added resource " << resource->name() << std::endl;
		_resources.push_back(std::move(resource));
		_range = _calc_range();
	}

	std::vector<ShaderResource const *> ShaderResources::get() const {
		auto result = std::vector<ShaderResource const *>();

		auto c = this;
		while (c) {
			for (auto &new_r : c->_resources) {
				bool found = false;
				for (auto &r : result) {
					if (r->name() == new_r->name()) {
						found = true;
					}
				}
				if (!found) {
					result.push_back(new_r.get());
					//log_debug() << "Adding shader resource with name " << new_r.name() << std::endl;
				}
			}
			c = c->_parent;
		}

		std::sort(result.begin(), result.end(), [](ShaderResource const *l, ShaderResource const *r) {
			return l->name() > r->name();
		});

		return result;
	}

	ShaderResource const *ShaderResources::get(std::string name) const {
		for (auto &r : _resources) {
			if (r->name() == name) {
				return r.get();
			}
		}
		if (_parent) {
			return _parent->get(name);
		} else {
			return nullptr;
		}
	}

	cg::TemplObj ShaderResources::templ_declarations() const {
		auto result = cg::TemplList();
		for (auto &resource : get()) {
			result.push_back(resource->templ_declaration());
		}
		return result;
	}

	void ShaderResources::set_texture(
			const std::string &name,
			const vulkan::Texture *texture)
	{
		for (auto &resource : _resources) {
			if (resource->name() == name) {
				log_trace() << "Updating texture resource " << name << " = "  << texture->name() << std::endl;
				if (auto err = resource->set_texture(texture).move_or()) {
					log_error() << "Could not set texture: \n" << err.value() << std::endl;
				}
				return;
			}
		}
		log_trace() << "Adding texture resource: " << name << " = " << texture->name() << std::endl;
		add_resource(ShaderResource::create_texture(name, texture));
	}

	void ShaderResources::set_mat4(const std::string &name, const glm::mat4 &val) {
		for (auto &resource : _resources) {
			if (resource->name() == name) {
				if (auto err = resource->set_mat4(val).move_or()) {
					log_error() << "Could not set mat4: " << err.value() << std::endl;
				}
				return;
			}
		}
		add_resource(ShaderResource::create_primitive(name, val));
	}

	void ShaderResources::set_vec3(std::string const &name, glm::vec3 const &val) {
		using namespace std::chrono_literals;
		for (auto &resource : _resources) {
			if (resource->name() == name) {
				log_every_t(util::TRACE, 1s) << "Updating vec3 resource " << name << " = " << val << std::endl;
				if (auto err = resource->set_vec3(val).move_or()) {
					log_error() << "Could not set vec3: " << err.value() << std::endl;
				}
				return;
			}
		}
		log_trace() << "Adding vec3 resouce " << name << " = " << val << std::endl;
		add_resource(ShaderResource::create_primitive(name, val));
	}

	void ShaderResources::set_color3(const std::string &name, const glm::vec3 &val) {
		using namespace std::chrono_literals;
		for (auto &resource : _resources) {
			if (resource->name() == name) {
				log_every_t(util::TRACE, 1s) << "Update color resource " << name << " = " << val << std::endl;
				if (auto err = resource->set_color3(val).move_or()) {
					log_error() << "Could not set color3: " << err.value() << std::endl;
				}
				return;
			}
		}
		log_trace() << "Adding color3 resource " << name << " = " << val << std::endl;
		add_resource(ShaderResource::create_color(name, val));
	}

	void ShaderResources::set_float(const std::string &name, float &val) {
		using namespace std::chrono_literals;
		for (auto &resource : _resources) {
			if (resource->name() == name) {
				log_every_t(util::TRACE, 1s) << "Update float resource " << name << " = " << val << std::endl;
				if (auto err = resource->set_float(val).move_or()) {
					log_error() << "Could not set float: " << err.value() << std::endl;
				}
				return;
			}
		}
		log_trace() << "Adding float resource " << name << " = " << val << std::endl;
		add_resource(ShaderResource::create_primitive(name, val));
	}

	void ShaderResources::set_uint32(const std::string &name, uint32_t &val) {
		using namespace std::chrono_literals;
		for (auto &resource : _resources) {
			if (resource->name() == name) {
				log_every_t(util::TRACE, 1s) << "Updating uint32_t resource " << name << " = " << val << std::endl;
				if (auto err = resource->set_uint32(val).move_or()) {
					log_error() << "Could not set uint32_t: " << err.value() << std::endl;
				}
				return;
			}
		}
		log_trace() << "Adding uint32_t resource " << name << " = " << val << std::endl;
		add_resource(ShaderResource::create_primitive(name, val));
	}

	util::Result<vulkan::Uniform, BaseError> ShaderResources::create_prim_uniform() const {
		size_t uniform_s = 0;
		for (auto resource : get()) {
			uniform_s += _calc_alignment(resource->alignment(), uniform_s);
			uniform_s += resource->primitive_size();
		}
		// Structs need to be aligned to 16 bytes
		uniform_s += _calc_alignment(16, uniform_s);

		if (auto uniform = vulkan::Uniform::create(uniform_s, "Shader resource uniform buffer")) {
			update_prim_uniform(uniform.value());
			return uniform.move_value();
		} else {
			return uniform.error();
		}
	}

	size_t ShaderResources::update_prim_uniform(vulkan::Uniform &uniform) const {
		return update_prim_uniform(uniform.raw_value());
	}

	size_t ShaderResources::update_prim_uniform(void *data) const {
		size_t cur_offset = 0;
		for (auto resource : get()) {
			cur_offset += _calc_alignment(resource->alignment(), cur_offset);
			auto value = static_cast<char *>(data) + cur_offset;
			if (resource->is_primitive()) {
				memcpy(value, resource->data(), resource->primitive_size());
			} else if (auto texture = resource->as_texture()) {
				uint32_t id = texture.value()->id();
				memcpy(value, &id, sizeof(id));
			}
			cur_offset += resource->primitive_size();
		}
		cur_offset += _calc_alignment(16, cur_offset);
		return cur_offset;
	}

	bool ShaderResources::dirty_bits() const {
		bool res = false;
		for (auto &resource : _resources) {
			res |= resource->dirty_bit();
		}
		return res;
	}

	void ShaderResources::clear_dirty_bits() {
		for (auto &resource : _resources) {
			resource->clear_dirty_bit();
		}
	}

	size_t ShaderResources::_calc_alignment(size_t alignment, size_t cur_offset) {
		if (cur_offset % alignment) {
			return alignment - cur_offset % alignment;
		} else {
			return 0;
		}
	}

	size_t ShaderResources::_calc_range() const {
		size_t result = 0;
		for (auto resource : get()) {
			result += _calc_alignment(resource->alignment(), result);
			result += resource->primitive_size();
		}
		result += _calc_alignment(16, result);
		return result;
	}
}
