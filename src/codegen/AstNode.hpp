#pragma once

#include <vector>
#include <set>
#include <map>
#include <ranges>
#include <format>

#include "util/FileLocation.hpp"
#include "util/Util.hpp"
#include "util/result.hpp"
#include "Tokenizer.hpp"
#include "TemplTokenizer.hpp"
#include "Error.hpp"
#include "AstNodeIterator.hpp"

namespace cg {
	/**
	 * @brief Abstract syntax tree
	 *
	 * Can either correspond to a rule or a string literal.
	 * A rule will contain children corresponding to the CFG leaf nodes.
	 * A string literal contains the string that is consumed.
	 */

	class AstNodeIterator;
	class ParserContext;
	class AstNode {
		public:
			enum class Type {
				None,
				Rule,
				Leaf
			};
		public:
			AstNode();

			AstNode(AstNode const &other);
			AstNode(AstNode &&other);

			AstNode &operator=(AstNode const &other);
			AstNode &operator=(AstNode &&other);
			/**
			 * @brief Create an astnode based on a rule
			 */
			static AstNode create_rule(
				uint32_t id,
				std::string const &cfg_name,
				ParserContext const &parser_ctx
			);
			/**
			 * @brief Create an astnode containg a string literal
			 */
			static AstNode create_tok(
				uint32_t id,
				Token const &token,
				ParserContext const &parser_ctx
			);

			Type type() const { return _type; }
			uint32_t id() const { return _id; }

			bool has_value() const;
			operator bool() const { return has_value(); }

			AstNodeIterator begin();
			AstNodeIterator end();
			auto children() { return std::ranges::subrange{begin(), end()}; }
			ConstAstNodeIterator begin() const;
			ConstAstNodeIterator end() const;
			auto children() const { return std::ranges::subrange{begin(), end()}; }

			void add_child(AstNode &node);

			util::Result<AstNode const*, Error> child_with_cfg(std::string const &name) const;

			std::vector<AstNode const*> children_with_cfg(std::string const &name) const;
			std::vector<AstNode const*> children_with_tok(int type) const;

			util::Result<AstNode const*, Error> child_with_tok(int type) const;

			/**
			 * @brief The rule that was used to generate this node
			 * Undefined behavior if this node is not of type rule
			 */
			std::string const &cfg_rule() const { return _cfg_rule; }

			Token const &tok() const;
			/**
			 * @brief Returns the characters that were used to generate this and any child nodes
			 */
			std::string consumed_all() const;

			/**
			 * @brief The number of leaf nodes
			 */
			size_t leaf_count() const;

			size_t child_count() const;

			util::FileLocation location() const;

			/**
			 * @brief Combines all nodes that aren't in the list of provided cfg's
			 */
			void compress(std::set<std::string> const &cfg_names);

			/**
			 * @brief Trims nodes that do not have children or consumed tokens
			 */
			void trim();
			/**
			 * @brief Trims node that do not have children or consumed tokens
			 */
			AstNode trimmed() const;

			template<typename I> I format_debug(I i) const;
			template<typename I> I format_pre_order(I i) const;
			template<typename I> I format_src(I i) const;
			template<typename I> I format_dot(I i, std::string const &name) const;

			/**
			 * @brief Debug string
			 */
			std::string str() const;
			/**
			 * @brief Source code representation
			 */
			std::string str_src() const;
			/**
			 * @brief Pre-order representation
			 */
			std::string str_pre_order() const;

		private:
			friend class AstNodeIterator;
			friend class ConstAstNodeIterator;
			Type _type = Type::None;
			uint32_t _id = 0;
			std::string _cfg_rule;
			Token const *_token=nullptr;
			ParserContext const *_parser_ctx = nullptr;

			// Use linked list to reduce number of reallocations.
			// All AstNodes are reserved in a pool in ParserContext to reduce fragmantation.
			AstNode *_sibling_prev=nullptr;
			AstNode *_sibling_next=nullptr;
			AstNode *_child_head=nullptr;
			AstNode *_child_tail=nullptr;

		private:
			template<typename I> I _format_dot_attributes(I i) const;
			template<typename I> I _format_dot_paths(I i) const;
	};

	/**
	 * @brief The result of a parse along with resources that need to have the same
	 * scope.
	 * This makes sure points to assets like the file source code remain valid
	 */
	class ParserContext {
		public:
			ParserContext() = default;
			ParserContext(Token::Config const &tok_config);

			void destroy();

			std::vector<Token> const &get_tokens(util::StringRef str);
			AstNode &create_tok_node(Token const &token);
			AstNode &create_rule_node(std::string const &cfg_name);
			AstNode &create_node();

			Token::Config const &tok_config() const;

		private:
			struct FileItem {
				std::string source;
				std::vector<Token> tokens;
			};

			/**
			 * @brief The next available uid
			 */
			uint32_t _node_id=0;
			/**
			 * @brief The current number of allocated nodes
			 */
			uint32_t _node_count = 0;
			/**
			 * @brief The size of a single node bank
			 */
			[[maybe_unused]] uint32_t _bank_count=100;
			/**
			 * @brief The parsed tokens across all files
			 */
			std::map<std::string, FileItem> _items;
			/**
			 * @brief The allocated nodes
			 */
			std::vector<std::vector<AstNode>> _node_bank;

			Token::Config const *_tok_config = nullptr;

	};

}

template<>
struct std::formatter<cg::AstNode> {
	constexpr auto parse(std::format_parse_context const &ctx) {
		assert(ctx.begin() == ctx.end() || *ctx.begin() == '}');
		return ctx.begin();
	}

	template<class FormatContext>
	auto format(cg::AstNode const &node, FormatContext &ctx) const {
		return node.format_debug(ctx.out());
	}
};

template<typename I>
I cg::AstNode::format_debug(I i) const {
	auto str = std::string();
	if (_type == Type::Leaf) {
		if (tok().type() == int(Token::Type::Eof)) {
			str = "EOF";
		} else {
			str = util::escape_str(tok().content());
		}
	} else if (_type == Type::Rule) {
		str = _cfg_rule;
	}

	if (begin() == end()) {
		i = std::format_to(i, "\"{}\"", str);
	} else {
		i = std::format_to(i, "{{\"{}\": {}}}", str, children());
	}
	return i;
}

inline std::ostream &operator<<(std::ostream &os, cg::AstNode const &node) {
	node.format_debug(std::ostream_iterator<char>(os));
	return os;
}

template<typename I>
I cg::AstNode::format_pre_order(I i) const {
	if (_type == Type::Leaf) {
		i = std::format_to(i, "{} ", _parser_ctx->tok_config().name_table[tok().type()]);
	} else {
		i = std::format_to(i, "{} ", _cfg_rule);
	}
	for (auto &child : *this) {
		i = child.format_pre_order(i);
	}
	return i;
}

template<typename I>
I cg::AstNode::format_src(I i) const {
	if (_type == Type::Leaf) {
		i = std::format_to(i, "{}", tok().content());
	} else {
		for (auto &child : *this) {
			i = child.format_src(i);
		}
	}
	return i;
}

template<typename I>
I cg::AstNode::format_dot(I i, std::string const &name) const {
	i = std::format_to(i, "digraph graphname {{\n");
	if (!_cfg_rule.empty()) {
		i = std::format_to(i, "label=\"{}\"\n", name);
	}
	i = _format_dot_attributes(i);
	i = _format_dot_paths(i);
	i = std::format_to(i, "}}");
	return i;
}

template<typename I>
I cg::AstNode::_format_dot_attributes(I i) const {
	i = std::format_to(i, "ast_{} [label=", id());
	if (_type == Type::Rule) {
		log_assert(!_cfg_rule.empty(), "A rule AstNode must have a valid cfg name");
		i = std::format_to(i, "\"<{}>\"", _cfg_rule);
	} else if (_type == Type::Leaf) {
		log_assert(begin() == end(), "A string AstNode must have no children");
		i = std::format_to(i, "{:?}", '"' + _token->content() + '"');
	} else {
		i = std::format_to(i, "\"none\"");
	}

	i = std::format_to(i, "];\n");

	for (auto const &child : *this) {
		i = child._format_dot_attributes(i);
	}
	return i;
}

template<typename I>
I cg::AstNode::_format_dot_paths(I i) const {
	for (auto const &child : *this) {
		i = std::format_to(i, "ast_{} -> ast_{};\n", id(), child.id());
		i = child._format_dot_paths(i);
	}
	return i;
}
