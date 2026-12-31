#pragma once

#include <chrono>
#include <map>
#include <ostream>
#include <iostream>
#include <source_location>
#include <format>
#include <print>

#include "FileLocation.hpp"
#include "format.hpp"
#include "Breakpoint.hpp"

#define DEFAULT_LOG_INFO true
#define DEFAULT_LOG_WARNING true
#define DEFAULT_LOG_ERROR true
#define DEFAULT_LOG_FATAL_ERROR true
#define DEFAULT_LOG_MEMORY true

namespace util {
	enum Importance: uint8_t {
		INFO         = 0b10000000,
		WARNING      = 0b01000000,
		ERROR        = 0b00100000,
		FATAL_ERROR  = 0b00010000,
		MEMORY       = 0b00001000,
		DEBUG        = 0b00000100,
		TRACE        = 0b00000010,
		ALL          = 0b11111110,
		NONE         = 0b00000000,
	};

	namespace color {
		[[maybe_unused]] static const char *RESET    = "\033[0m";
		[[maybe_unused]] static const char *BLACK    = "\033[30m";
		[[maybe_unused]] static const char *RED      = "\033[31m";
		[[maybe_unused]] static const char *GREEN    = "\033[32m";
		[[maybe_unused]] static const char *YELLOW   = "\033[33m";
		[[maybe_unused]] static const char *BLUE     = "\033[34m";
		[[maybe_unused]] static const char *MAGENTA  = "\033[35m";
		[[maybe_unused]] static const char *CYAN     = "\033[36m";
		[[maybe_unused]] static const char *WHILE    = "\033[37m";
	}

	template<typename ...Args>
	struct LogImplicitCtx {
		consteval LogImplicitCtx(
			const char *fmt,
			std::source_location loc = std::source_location::current()
		):
			fmt_str(fmt), loc(loc)
		{}

		std::format_string<Args...> fmt_str;
		std::source_location loc;
	};

	struct LogCtx {
		util::FileLocation loc;
		std::string tag_postfix;
	};

	extern uint8_t g_log_flags;

	template<typename ...Args>
	void log(Importance importance, LogCtx ctx, std::format_string<Args...>, Args&& ...args);

	struct TimePoint {
		std::chrono::time_point<std::chrono::steady_clock> value;
	};
}

using util::Importance;

template<typename ...Args>
void log_assert(
	bool test,
	util::LogImplicitCtx<std::type_identity_t<Args>...> ctx,
	Args&&... args
);

template<typename ...Args>
void log_info(util::LogImplicitCtx<std::type_identity_t<Args>...> ctx, Args&& ...args);

template<typename ...Args>
void log_warning(util::LogImplicitCtx<std::type_identity_t<Args>...> ctx, Args&& ...args);

template<typename ...Args>
void log_error(util::LogImplicitCtx<std::type_identity_t<Args>...>, Args&& ...args);

template<typename ...Args>
void log_fatal_error(util::LogImplicitCtx<std::type_identity_t<Args>...>, Args&& ...args);

template<typename ...Args>
void log_memory(util::LogImplicitCtx<std::type_identity_t<Args>...>, Args&& ...args);

template<typename ...Args>
void log_debug(util::LogImplicitCtx<std::type_identity_t<Args>...>, Args&& ...args);

template<typename ...Args>
void log_trace(util::LogImplicitCtx<std::type_identity_t<Args>...>, Args&& ...args);

template<typename ...Args>
void log_every_n(
	Importance importance,
	int n,
	util::LogImplicitCtx<std::type_identity_t<Args>...>,
	Args&& ...args
);

template<typename ...Args>
void log_every_t(
	Importance importance,
	std::chrono::milliseconds t,
	util::LogImplicitCtx<std::type_identity_t<Args>...>,
	Args&& ...args
);

inline util::TimePoint log_start_timer() {
	return {std::chrono::steady_clock::now()};
}

inline std::ostream& operator<<(std::ostream& os, util::TimePoint const &start) {
	auto now = std::chrono::steady_clock::now();
	auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - start.value);
	os << elapsed.count() << "ms";
	return os;
}

template<typename ...Args>
void util::log(
	util::Importance importance,
	LogCtx ctx,
	std::format_string<Args...> fmt,
	Args&& ...args
) {
	if (!(importance & g_log_flags)) {
		return;
	}

	if (importance & INFO) {
		std::print("[{}INFO", color::GREEN);
	} else if (importance & WARNING) {
		std::print("[{}WARNING", color::YELLOW);
	} else if (importance & ERROR) {
		std::print("[{}ERROR", color::RED);
	} else if (importance & FATAL_ERROR) {
		std::print("[{}FATAL ERROR", color::MAGENTA);
	} else if (importance & MEMORY) {
		std::print("[{}MEMORY", color::CYAN);
	} else if (importance & DEBUG) {
		std::print("[{}DEBUG", color::BLUE);
	} else if (importance & TRACE) {
		std::print("[{}TRACE", color::BLUE);
	}

	std::print("{}{} {}] ", ctx.tag_postfix, color::RESET, ctx.loc);
	std::println(fmt, std::forward<Args>(args)...);
}

template<>
struct std::formatter<util::TimePoint> {
	constexpr auto parse(std::format_parse_context const &ctx) {
		assert(ctx.begin() == ctx.end() || *ctx.begin() == '}');
		return ctx.begin();
	}

	template<class FormatContext>
	auto format(util::TimePoint time_point, FormatContext &ctx) const {
		auto now = std::chrono::steady_clock::now();
		auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - time_point.value);
		return std::format_to(ctx.out(), "{}ms", elapsed.count());
	}
};

template<typename ...Args>
void log_assert(
	bool test,
	util::LogImplicitCtx<std::type_identity_t<Args>...> ctx,
	Args&& ...args
) {
	if (!test) {
		util::breakpoint();
		log(util::Importance::FATAL_ERROR, {.loc = ctx.loc}, ctx.fmt_str, std::forward<Args>(args)...);
	}
}

template<typename ...Args>
void log_info(util::LogImplicitCtx<std::type_identity_t<Args>...> ctx, Args&& ...args) {
	log(util::Importance::INFO, {.loc = ctx.loc}, ctx.fmt_str, std::forward<Args>(args)...);
}

template<typename ...Args>
void log_warning(util::LogImplicitCtx<std::type_identity_t<Args>...> ctx, Args&& ...args) {
	log(util::Importance::WARNING, {.loc = ctx.loc}, ctx.fmt_str, std::forward<Args>(args)...);
}

template<typename ...Args>
void log_error(util::LogImplicitCtx<std::type_identity_t<Args>...> ctx, Args&& ...args) {
	log(util::Importance::ERROR, {.loc = ctx.loc}, ctx.fmt_str, std::forward<Args>(args)...);
}

template<typename ...Args>
void log_fatal_error(util::LogImplicitCtx<std::type_identity_t<Args>...> ctx, Args&& ...args) {
	log(util::Importance::FATAL_ERROR, {.loc = ctx.loc}, ctx.fmt_str, std::forward<Args>(args)...);
}

template<typename ...Args>
void log_memory(util::LogImplicitCtx<std::type_identity_t<Args>...> ctx, Args&& ...args) {
	log(util::Importance::MEMORY, {.loc = ctx.loc}, ctx.fmt_str, std::forward<Args>(args)...);
}

template<typename ...Args>
void log_debug(util::LogImplicitCtx<std::type_identity_t<Args>...> ctx, Args&& ...args) {
	log(util::Importance::DEBUG, {.loc = ctx.loc}, ctx.fmt_str, std::forward<Args>(args)...);
}

template<typename ...Args>
void log_trace(util::LogImplicitCtx<std::type_identity_t<Args>...> ctx, Args&& ...args) {
	log(util::Importance::TRACE, {.loc = ctx.loc}, ctx.fmt_str, std::forward<Args>(args)...);
}

template<typename ...Args>
void log_every_n(
	Importance importance,
	int n,
	util::LogImplicitCtx<std::type_identity_t<Args>...> ctx,
	Args&& ...args
) {
	static auto counts = std::map<util::FileLocation, size_t>();
	auto &count = counts[ctx.loc];
	if (count == 0) {
		log(importance, {.loc = ctx.loc}, ctx.fmt_str, std::forward<Args>(args)...);
	}
	count = (count + 1) % n;
}

template<typename ...Args>
void log_every_t(
	Importance importance,
	std::chrono::milliseconds t,
	util::LogImplicitCtx<std::type_identity_t<Args>...> ctx,
	Args && ...args
) {
	static auto times = std::map<util::FileLocation, util::TimePoint>();
	auto &time = times[ctx.loc]; // Defaults to 0 (will trigger print)
	auto now = std::chrono::steady_clock::now();
	if (t < (now.time_since_epoch() - time.value.time_since_epoch())) {
		time.value = now;
		log(importance, {.loc = ctx.loc}, ctx.fmt_str, std::forward<Args>(args)...);
	}
}
