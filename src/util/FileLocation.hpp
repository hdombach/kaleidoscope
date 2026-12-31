#pragma once

#include <cassert>
#include <cstdint>
#include <source_location>
#include <string>
#include <filesystem>
#include <ostream>

namespace util {
	/**
	 * @brief A location in either source file or code generated file
	 */
	struct FileLocation {
		std::uint32_t line=0;
		std::uint32_t column=0;
		std::string file_name;

		constexpr FileLocation() = default;

		constexpr FileLocation(
			std::uint32_t line,
			std::uint32_t column,
			std::string const &file_name
		): line(line), column(column), file_name(file_name) { }

		constexpr FileLocation(std::source_location const &loc):
			line(loc.line()), column(loc.column()), file_name(loc.file_name()) { }

		FileLocation& operator=(std::source_location const &loc) {
			line = loc.line();
			column = loc.column();
			file_name = loc.file_name();
			return *this;
		}

		void debug(std::ostream &os) const {
			os
				<< std::filesystem::path(file_name).filename().c_str()
				<< "(" << line << ":" << column << ")";
		}

		bool operator==(const FileLocation &other) const {
			return line == other.line && column == other.column && file_name == other.file_name;
		}
		bool operator!=(const FileLocation &other) const {
			return !(*this == other);
		}

		bool operator<(FileLocation const &other) const {
			if (file_name != other.file_name) {
				return file_name < other.file_name;
			}
			if (line != other.line) {
				return line < other.line;
			}
			if (column != other.column) {
				return column < other.column;
			}
			return false;
		}
	};
}

inline bool operator<(util::FileLocation const &lhs, util::FileLocation const &rhs) {
	if (lhs.line == rhs.line) {
		return lhs.column < rhs.column;
	} else {
		return lhs.line < rhs.line;
	}
}

inline bool operator>(util::FileLocation const &lhs, util::FileLocation const &rhs) {
	if (lhs.line == rhs.line) {
		return lhs.column > rhs.column;
	} else {
		return lhs.line > rhs.line;
	}
}

template<>
struct std::formatter<util::FileLocation> {
	constexpr auto parse(std::format_parse_context const &ctx) {
		assert(ctx.begin() == ctx.end() || *ctx.begin() == '}');
		return ctx.begin();
	}

	template<class FormatContext>
	auto format(util::FileLocation const &loc, FormatContext &ctx) const {
		return std::format_to(
			ctx.out(),
			"{}({}:{})",
			std::filesystem::path(loc.file_name).filename().c_str(),
			loc.line,
			loc.column
		);
	}
};

template<>
struct std::hash<util::FileLocation> {
	std::size_t operator()(util::FileLocation const &loc) const noexcept {
		auto h1 = std::hash<std::string>()(loc.file_name);
		auto h2 = std::hash<uint32_t>()(loc.column);
		auto h3 = std::hash<uint32_t>()(loc.line);
		return h1 ^ (h2 << 1) ^ (h3 < 2);
	}
};

inline std::ostream &operator<<(std::ostream &os, util::FileLocation const &file) {
	std::format_to(std::ostreambuf_iterator<char>(os), "{}", file);
	return os;
}

