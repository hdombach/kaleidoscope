#pragma once

#include <algorithm>
#include <cctype>
#include <sstream>
#include <string>
#include <memory>
#include <array>
#include <glm/fwd.hpp>

#include <execinfo.h>

#include "format.hpp"
#include "util/FileLocation.hpp"
#include "util/lines_iterator.hpp"
#include "util/log.hpp"
#include "util/result.hpp"
#include "util/BaseError.hpp"

namespace util {
	template<typename Contains, typename Element>
	bool contains(Contains const &container, Element const &element) {
		return std::find(container.begin(), container.end(), element) != container.end();
	}

	inline bool replace_substr(
			std::string &str,
			std::string const substr,
			std::string const replace)
	{
		auto start = str.find(substr);
		if (start == std::string::npos) return false;
		str.erase(start, substr.size());
		str.insert(start, replace);
		return true;
	}

	template<typename Base, typename Derived>
		std::unique_ptr<Base> cast(std::unique_ptr<Derived> &&ptr) {
			return std::unique_ptr<Base>(static_cast<Base *>(ptr.release()));
		}

	inline std::string add_strnum(std::string const &str) {
		std::string result = str;
		size_t i = 0;
		size_t line = 2;
		result.insert(0, "1\t");
		while (result[i]) {
			if (result[i] == '\n') {
				std::format_to(std::inserter(result, result.begin()+i+1), "{}\t", line);
				line++;
			}
			i++;
		}
		return result;
	}

	inline void indent(std::string &str, std::string const &indent_str) {
		size_t i = 0;
		str.insert(0, indent_str);
		while (str[i]) {
			if (str[i] == '\n') {
				str.insert(i+1, indent_str);
			}
			i++;
		}
	}

	inline std::string indented(std::string const &str, std::string const &indent_str) {
		std::string res = str;
		indent(res, indent_str);
		return res;
	}

	inline std::array<float, 3> as_array(glm::vec3 v) {
		return {v.x, v.y, v.z};
	}
	inline glm::vec3 as_vec(std::array<float, 3> a) {
		return {a[0], a[1], a[2]};
	}

	inline std::string escape_str(std::string const &str) {
		auto res = std::string();
		for (auto c : str) {
			switch (c) {
				case '\x03':
					res += "^C";
					break;
				case '\a':
					res += "\\a";
					break;
				case '\b':
					res += "\\b";
					break;
				case '\t':
					res += "\\t";
					break;
				case '\n':
					res += "\\n";
					break;
				case '\v':
					res += "\\v";
					break;
				case '\f':
					res += "\\f";
					break;
				case '\r':
					res += "\\r";
					break;
				case '"':
					res += "\\\"";
					break;
				case '\\':
					res += "\\\\";
					break;
				case 127:
					res += "0x7f";
					break;
				default:
					res += c;
			}
		}
		return res;
	}

	inline util::Result<std::string, BaseError> unescape_str(std::string const &str) {
		auto s = std::string();
		auto c = str.c_str();

		if (*c != '"') {
			return BaseError("String literal must start with '\"'");
		}
		c++;
		while (*c != '"') {
			if (*c == '\0') {
				return BaseError("Unexpected end to string sequence");
			}

			if (*c == '\\') {
				c++;
				switch (*c) {
					case '"':
						s += '"';
						break;
					case 't':
						s += '\t';
						break;
					case 'n':
						s += '\n';
						break;
					default:
						return BaseError(std::format("Unknown string escape sequence: \\{}", *c));
				}
			} else {
				s += *c;
			}
			c++;
		}
		return s;

	}

	inline std::string get_str_line(std::string const &str) {
		auto res = std::string();
		for (auto c : str) {
			if (c == '\n') break;
			res += c;
		}
		return res;
	}

	inline std::string trim(std::string const &str) {
		if (str.empty()) return str;
		auto begin = str.data();
		auto end = str.data()+str.size()-1;
		while (end >= str.data() && std::isspace(*end)) {
			end--;
		}
		while (*begin && std::isspace(*end)) {
			begin++;
		}
		return {begin, end+1};
	}

	template<typename T>
		inline std::string trim(T const &t) {
			auto ss = std::stringstream();
			ss << t;
			return trim(ss.str());
		}

	inline std::string abbrev(std::string const &str, size_t length = 16) {
		std::string res;
		if (str.size() >= 16) {
			res = std::string{str.begin(), str.begin() + 12} + " ...";
		} else {
			res = str;
		}
		return util::escape_str(res);
	}

	inline std::string abbrev_diff(
		std::string const &lhs,
		std::string const &rhs,
		size_t length = 16
	) {
		if (lhs == rhs) return abbrev(lhs, length);
		size_t i;
		for (i = 0; i < lhs.size(); i++) {
			if (lhs[i] != rhs[i]) break;
		}
		if (length > i) {
			i = 0;
		} else {
			i = i - length;
		}
		return std::format(
			"{:?} != {:?}",
			abbrev({lhs.begin() + i, lhs.end()}, length),
			abbrev({rhs.begin() + i, rhs.end()}, length)
		);
	}

	inline std::string debug_file_loc(
		std::string const &str,
		util::FileLocation const &loc
	) {
		uint32_t i = 1;
		auto msg = std::string();
		for (auto line : get_lines(str)) {
			if (i > loc.line-4) {
				msg += std::string(line) + "\n";
			}
			if (i == loc.line) {
				for (uint32_t c = 0; c < std::max(loc.column, 1u)-1; c++) {
					if (line[c] == '\t') {
						msg += "\t";
					} else {
						msg += " ";
					}
				}
				msg += "^";
				return msg;
			}
			i++;
		}
		if (msg.empty()) {
			msg = "Error loading line preview.";
		}
		return msg;
	}

	/**
	 * @brief Tests whether a ptr exists
	 */
	struct ptr_exists {
		template<typename T>
		bool operator()(T const *ptr) {
			return ptr;
		}
	};

	/**
	 * @brief Tests the element with a bool operator overload
	 */
	struct has_value {
		template<typename T>
		bool operator()(T const &v) const {
			return static_cast<bool>(v);
		}
	};

	/**
	 * @brief Peforms a move operation on a ptr
	 */
	template<typename T>
		T* move_ptr(T *&ptr) {
			T *temp = ptr;
			ptr = nullptr;
			return temp;
		}

	// nop that you can easily tag from in a debugger
	inline void breakpoint() {}
}
