#pragma once

#include <chrono>
#include <ostream>
#include <iostream>
#include <source_location>

#include "FileLocation.hpp"
#include "format.hpp"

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

	std::ostream& log(
		Importance importance,
		util::FileLocation loc=std::source_location::current(),
		std::string const &tag_postfix=""
	);

	struct TimePoint {
		std::chrono::time_point<std::chrono::steady_clock> value;
	};
}

using util::Importance;

void log_assert(
	bool test,
	std::string const &desc,
	util::FileLocation loc=std::source_location::current()
);

template<typename ...Args>
void log_assert(bool test, util::LogImplicitCtx<std::type_identity_t<Args>...> ctx, Args&&... args);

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

std::ostream &log_assert(
	bool test,
	util::FileLocation=std::source_location::current()
);

#define log_every_n(...) \
	static uint32_t __counter = 0; \
	_log_every_n(__counter, __VA_ARGS__)\


std::ostream &_log_every_n(
	uint32_t &counter,
	Importance importance,
	uint32_t n,
	util::FileLocation loc=std::source_location::current(),
	std::string const &tag_postfix=""
);

#define log_every_t(...) \
	static util::TimePoint __time = {std::chrono::steady_clock::now()}; \
	_log_every_t(__time, __VA_ARGS__)\


std::ostream &_log_every_t(
	util::TimePoint &time,
	Importance importance,
	std::chrono::milliseconds t,
	util::FileLocation loc=std::source_location::current(),
	std::string const &tag_postfix=""
);

/**
 * @brief General information that appears in verbose mode
 */
inline std::ostream& log_info(
	util::FileLocation loc=std::source_location::current(),
	std::string const &tag_postfix=""
) {
	return log(util::Importance::INFO, loc);
}
/**
 * @brief Information about potentially incorrect state
 */
inline std::ostream& log_warning(
	util::FileLocation loc=std::source_location::current(),
	std::string const &tag_postfix=""
) {
	return log(util::Importance::WARNING, loc);
}
/**
 * @brief When there is an error
 */
inline std::ostream& log_error(
	util::FileLocation loc=std::source_location::current(),
	std::string const &tag_postfix=""
) {
	return log(util::Importance::ERROR, loc);
}
/**
 * @brief An error that cannot be recovered from
 */
inline std::ostream& log_fatal_error(
	util::FileLocation loc=std::source_location::current(),
	std::string const &tag_postfix=""
) {
	return log(util::Importance::FATAL_ERROR, loc);
}
/**
 * @brief Used for debugging memory related issues
 */
inline std::ostream& log_memory(
	util::FileLocation loc=std::source_location::current(),
	std::string const &tag_postfix=""
) {
	return log(util::Importance::MEMORY, loc);
}
/**
 * @brief Only used for debugging. Should be removed when problem is fixed.
 */
inline std::ostream& log_debug(
	util::FileLocation loc=std::source_location::current(),
	std::string const &tag_postfix=""
) {
	return log(util::Importance::DEBUG, loc);
}
/**
 * @brief The most verbse level of logging.
 */
inline std::ostream& log_trace(
	util::FileLocation loc=std::source_location::current(),
	std::string const &tag_postfix=""
) {
	return log(util::Importance::TRACE, loc, tag_postfix);
}
/**
 * @brief Start a timer that can be used when logging
 */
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
	std::println(fmt, std::forward<Args...>(args...));
}

template<typename ...Args>
void log_assert(
	bool test,
	util::LogImplicitCtx<std::type_identity_t<Args>...> ctx,
	Args&& ...args
) {
	if (!test) {
		//util::breakpoint();
		log(util::Importance::FATAL_ERROR, {.loc = ctx.loc}, ctx.fmt_str, std::forward(args...));
	}
}

template<typename ...Args>
void log_info(util::LogImplicitCtx<std::type_identity_t<Args>...> ctx, Args&& ...args) {
	log(util::Importance::INFO, {.loc = ctx.loc}, ctx.fmt_str, std::forward<Args...>(args...));
}

template<typename ...Args>
void log_warning(util::LogImplicitCtx<std::type_identity_t<Args>...> ctx, Args&& ...args) {
	log(util::Importance::WARNING, {.loc = ctx.loc}, ctx.fmt_str, std::forward<Args...>(args...));
}

template<typename ...Args>
void log_error(util::LogImplicitCtx<std::type_identity_t<Args>...> ctx, Args&& ...args) {
	log(util::Importance::ERROR, {.loc = ctx.loc}, ctx.fmt_str, std::forward<Args...>(args...));
}

template<typename ...Args>
void log_fatal_error(util::LogImplicitCtx<std::type_identity_t<Args>...> ctx, Args&& ...args) {
	log(util::Importance::FATAL_ERROR, {.loc = ctx.loc}, ctx.fmt_str, std::forward<Args...>(args...));
}

template<typename ...Args>
void log_memory(util::LogImplicitCtx<std::type_identity_t<Args>...> ctx, Args&& ...args) {
	log(util::Importance::MEMORY, {.loc = ctx.loc}, ctx.fmt_str, std::forward<Args...>(args...));
}

template<typename ...Args>
void log_debug(util::LogImplicitCtx<std::type_identity_t<Args>...> ctx, Args&& ...args) {
	log(util::Importance::DEBUG, {.loc = ctx.loc}, ctx.fmt_str, std::forward<Args...>(args...));
}

template<typename ...Args>
void log_trace(util::LogImplicitCtx<std::type_identity_t<Args>...> ctx, Args&& ...args) {
	log(util::Importance::TRACE, {.loc = ctx.loc}, ctx.fmt_str, std::forward<Args...>(args...));
}


