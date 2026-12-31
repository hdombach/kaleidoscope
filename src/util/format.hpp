#pragma once

#include <glm/ext.hpp>

#include <sstream>
#include <ostream>
#include <filesystem>

namespace util {
}

inline std::ostream& operator<<(std::ostream& os, glm::vec4 const &v) {
	return os << "[" << v.x << "," << v.y << "," << v.z << "," << v.w << "]";
}

inline std::ostream& operator<<(std::ostream& os, glm::vec3 const &v) {
	return os << "[" << v.x << "," << v.y << "," << v.z << "]";
}

inline std::ostream& operator<<(std::ostream& os, glm::vec2 const &v) {
	return os << "[" << v.x << "," << v.y << "]";
}

inline std::ostream& operator<<(std::ostream& os, glm::mat4 const &m) {
	return os << "[" << m[0][0] << "," << m[0][1] << "," << m[0][2] << "," << m[0][3]
		<< "," << m[1][0] << "," << m[1][1] << "," << m[1][2] << "," << m[1][3]
		<< "," << m[2][0] << "," << m[2][1] << "," << m[2][2] << "," << m[2][3]
		<< "," << m[3][0] << "," << m[3][1] << "," << m[3][2] << "," << m[3][3]
		<< "]";
}

template<>
struct std::formatter<std::filesystem::path> {
	constexpr auto parse(std::format_parse_context const &ctx) {
		assert(ctx.begin() == ctx.end() || *ctx.begin() == '}');
		return ctx.begin();
	}

	template<class FormatContext>
	auto format(std::filesystem::path const &path, FormatContext &ctx) const {
		return std::format_to(ctx.out(), "{}", path.c_str());
	}
};

template<>
struct std::formatter<glm::vec4> {
	constexpr auto parse(std::format_parse_context const &ctx) {
		assert(ctx.begin() == ctx.end() || *ctx.begin() == '}');
		return ctx.begin();
	}

	template<class FormatContext>
	auto format(glm::vec4 v, FormatContext &ctx) const {
		return std::format_to(ctx.out(), "[{},{},{},{}]", v.x, v.y, v.z, v.w);
	}
};

template<>
struct std::formatter<glm::vec3> {
	constexpr auto parse(std::format_parse_context const &ctx) {
		assert(ctx.begin() == ctx.end() || *ctx.begin() == '}');
		return ctx.begin();
	}

	template<class FormatContext>
	auto format(glm::vec3 v, FormatContext &ctx) const {
		return std::format_to(ctx.out(), "[{},{},{}]", v.x, v.y, v.z);
	}
};
