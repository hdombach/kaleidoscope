#pragma once

#include <iostream>

namespace cg {
	enum class ErrorType {
		UNKNOWN,
		MISSING_AST_NODE,
		UNEXPECTED_TOKEN,
		SEMANTIC,
		RUNTIME_CG,
		INVALID_ABS_STACK,
		INTERNAL,
		MISC,
		INVALID_GRAMMAR,
		INVALID_PARSE,
		ASSERT,
	};
}
std::ostream &operator<<(std::ostream &os, cg::ErrorType t);

#include "util/BaseError.hpp"
namespace cg {
	using Error = TypedError<ErrorType>;
}

template<>
const char *cg::Error::type_str(cg::ErrorType t);

template<>
struct std::formatter<cg::ErrorType> {
	constexpr auto parse(std::format_parse_context const &ctx) {
		assert(ctx.begin() == ctx.end() || *ctx.begin() == '}');
		return ctx.begin();
	}

	template<class FormatContext>
	auto format(cg::ErrorType type, FormatContext &ctx) const {
		return std::format_to(ctx.out(), "{}", cg::Error::type_str(type));
	}
};

#define CG_ASSERT(stm, msg) \
if (!(stm)) {\
	return cg::Error(cg::ErrorType::ASSERT, msg); \
}

