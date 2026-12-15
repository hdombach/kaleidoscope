#pragma once

#include <string>

#include <vulkan/vulkan_core.h>

#include "util/result.hpp"
#include "Error.hpp"

namespace vulkan {
	class Shader {
		public:
			enum class Type {
				Fragment,
				Vertex,
				Compute,
			};

			Shader() = default;
			static util::Result<Shader, Error> create(
				std::string const &code,
				std::string const &debug_name
			);
			static util::Result<Shader, Error> create(
				std::vector<uint32_t> const &code,
				std::string const &debug_name
			);
			static util::Result<Shader, Error> from_env_file(
				std::string const &filename
			);

			static util::Result<Shader, Error> from_source_code(
				std::string const &code,
				Type type,
				std::string const &debug_name
			);

			Shader(const Shader& other) = delete;
			Shader(Shader &&other);
			Shader& operator=(const Shader& other) = delete;
			Shader& operator=(Shader&& other);

			void destroy();
			~Shader();

			bool has_value() const;
			operator bool() const;

			VkShaderModule shader_module() const;
		private:
			Shader(const uint32_t *code, size_t code_s, std::string const &debug_name);
			static util::Result<Shader, Error> _create(
				uint32_t const *code,
				size_t code_b,
				std::string const &debug_name
			);

		private:
			VkShaderModule _shader_module = nullptr;
	};
}
