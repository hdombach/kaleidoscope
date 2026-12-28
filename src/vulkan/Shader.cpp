#include <string>

#include <vulkan/vulkan_core.h>
#include <shaderc/shaderc.hpp>

#include "Shader.hpp"
#include "util/file.hpp"
#include "util/format.hpp"
#include "graphics.hpp"

namespace vulkan {
	util::Result<Shader, Error> Shader::create(
		std::string const &code,
		std::string const &debug_name
	) {
		return _create(
			reinterpret_cast<uint32_t const *>(code.data()),
			code.size(),
			debug_name
		);
	}

	util::Result<Shader, Error> Shader::create(
		std::vector<uint32_t> const &code,
		std::string const &debug_name
	) {
		return _create(
			code.data(),
			code.size() * sizeof(uint32_t),
			debug_name
		);
	}

	util::Result<Shader, Error> Shader::from_env_file(
		std::string const &filename
	) {
		auto debug_name = std::filesystem::path(filename).filename();
		return create(util::readEnvFile(filename), debug_name);
	}

	util::Result<Shader, Error> Shader::from_source_code(
		const std::string &code,
		Type type,
		std::string const &debug_name
	) {
		auto compiler = shaderc::Compiler();
		auto options = shaderc::CompileOptions();

		options.SetOptimizationLevel(shaderc_optimization_level_size);

		shaderc_shader_kind kind;
		if (type == Type::Vertex) {
			kind = shaderc_glsl_vertex_shader;
		} else if (type == Type::Fragment) {
			kind = shaderc_glsl_fragment_shader;
		} else if (type == Type::Compute) {
			kind = shaderc_glsl_compute_shader;
		} else {
			return Error(ErrorType::INTERNAL, "Unknown shader type");
		}
		
		//TODO: not just fragment shader
		auto module = compiler.CompileGlslToSpv(code, kind, "codegen", options);

		if (module.GetCompilationStatus() != shaderc_compilation_status_success) {
			return Error(ErrorType::VULKAN, std::format("Shader compile error {}", module.GetErrorMessage()));
		}

		auto srv_code = std::vector<uint32_t>{module.begin(), module.end()};
		return create(srv_code, debug_name);
	}

	Shader::Shader(Shader &&other) {
		_shader_module = other._shader_module;
		other._shader_module = nullptr;
	}

	Shader& Shader::operator=(Shader&& other) {
		destroy();

		_shader_module = other._shader_module;
		other._shader_module = nullptr;

		return *this;
	}

	void Shader::destroy() {
		if (_shader_module) {
			vkDestroyShaderModule(Graphics::DEFAULT->device(), _shader_module, nullptr);
			_shader_module = nullptr;
		}
	}

	Shader::~Shader() {
		destroy();
	}

	bool Shader::has_value() const {
		return _shader_module != nullptr;
	}

	Shader::operator bool() const {
		return has_value();
	}

	VkShaderModule Shader::shader_module() const {
		return _shader_module;
	}

	util::Result<Shader, Error> Shader::_create(
		uint32_t const *code,
		size_t code_b,
		std::string const &debug_name
	) {
		auto s = Shader();
		auto createInfo = VkShaderModuleCreateInfo{};
		createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		createInfo.codeSize = code_b;
		createInfo.pCode = code;

		if (auto err = vkCreateShaderModule(
				Graphics::DEFAULT->device(),
				&createInfo,
				nullptr,
				&s._shader_module
		)) {
			return Error(
				ErrorType::MISC,
				std::format("Could not create shader {}", debug_name),
				VkError(err)
			);
		}

		Graphics::DEFAULT->set_debug_name(s._shader_module, debug_name);

		return {std::move(s)};
	}
}
