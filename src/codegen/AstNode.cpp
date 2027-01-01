#include "AstNode.hpp"
#include "TemplTokenizer.hpp"
#include "util/Util.hpp"
#include "util/log.hpp"
#include "util/PrintTools.hpp"
#include "AstNodeIterator.hpp"

namespace cg {
	Token _default_token;
	AstNode::AstNode():
		_type(Type::None),
		_id(0),
		_token(&_default_token),
		_sibling_prev(nullptr),
		_sibling_next(nullptr),
		_child_head(nullptr),
		_child_tail(nullptr)
	{}

	AstNode::AstNode(AstNode const &other):
		_type(other._type),
		_id(other._id),
		_cfg_rule(other._cfg_rule),
		_token(other._token),
		_parser_ctx(other._parser_ctx),
		_sibling_prev(other._sibling_prev),
		_sibling_next(other._sibling_next),
		_child_head(other._child_head),
		_child_tail(other._child_tail)
	{}

	AstNode::AstNode(AstNode &&other):
		_type(other._type),
		_id(other._id),
		_cfg_rule(std::move(other._cfg_rule)),
		_token(other._token),
		_parser_ctx(util::move_ptr(other._parser_ctx)),
		_sibling_prev(other._sibling_prev),
		_sibling_next(other._sibling_next),
		_child_head(other._child_head),
		_child_tail(other._child_tail)
	{
		other._type = Type::None;
		other._id = 0;
		other._token = &_default_token;
		other._sibling_prev = nullptr;
		other._sibling_next = nullptr;
		other._child_head = nullptr;
		other._child_tail = nullptr;
	}

	AstNode &AstNode::operator=(AstNode const &other) {
		_type = other._type;
		_id = other._id;
		_cfg_rule = other._cfg_rule;
		_token = other._token;
		_parser_ctx = other._parser_ctx;
		_sibling_prev = other._sibling_prev;
		_sibling_next = other._sibling_next;
		_child_head = other._child_head;
		_child_tail = other._child_tail;
		return *this;
	}

	AstNode &AstNode::operator=(AstNode &&other) {
		_type = other._type;
		_id = other._id;
		_cfg_rule = std::move(other._cfg_rule);
		_token = other._token;
		_parser_ctx = util::move_ptr(other._parser_ctx);
		_sibling_prev = other._sibling_prev;
		_sibling_next = other._sibling_next;
		_child_head = other._child_head;
		_child_tail = other._child_tail;

		other._type = Type::None;
		other._id = 0;
		other._token = &_default_token;
		other._sibling_prev = nullptr;
		other._sibling_next = nullptr;
		other._child_head = nullptr;
		other._child_tail = nullptr;
		return *this;
	}

	AstNode AstNode::create_rule(
		uint32_t id,
		std::string const &cfg_name,
		ParserContext const &parser_ctx
	) {
		AstNode r;
		r._type = Type::Rule;
		r._id = id;
		r._cfg_rule = cfg_name;
		r._parser_ctx = &parser_ctx;
		return r;
	}

	AstNode AstNode::create_tok(
		uint32_t id,
		Token const &token,
		ParserContext const &parser_ctx
	) {
		AstNode r;
		r._type = Type::Leaf;
		r._id = id;
		r._token = &token;
		r._parser_ctx = &parser_ctx;
		return r;
	}

	bool AstNode::has_value() const {
		return _type != Type::None;
	}

	AstNodeIterator AstNode::begin() {
		return AstNodeIterator(_child_head);
	}

	ConstAstNodeIterator AstNode::begin() const {
		return ConstAstNodeIterator(_child_head);
	}

	AstNodeIterator AstNode::end() {
		return AstNodeIterator(nullptr);
	}

	ConstAstNodeIterator AstNode::end() const {
		return ConstAstNodeIterator(nullptr);
	}

	void AstNode::add_child(AstNode &node) {
		log_assert(_type == Type::Rule, "Can't add a child to an AstNode which is not a rule.");

		if (_child_head) {
			_child_tail->_sibling_next = &node;
			node._sibling_prev = _child_tail;
			_child_tail = &node;
		} else {
			_child_head = &node;
			_child_tail = &node;
		}
	}

	util::Result<AstNode const *, Error> AstNode::child_with_cfg(std::string const &name) const {
		for (auto &child : *this) {
			if (child._cfg_rule == name) {
				return &child;
			}
		}
		return Error(ErrorType::MISSING_AST_NODE, std::format("AstNode {} does not contain child with name \"{}\"", *this, name));
	}

	std::vector<AstNode const *> AstNode::children_with_cfg(std::string const &name) const {
		auto result = std::vector<AstNode const *>();
		for (auto &child : *this) {
			if (child._cfg_rule == name) {
				result.push_back(&child);
			}
		}
		return result;
	}

	std::vector<AstNode const *> AstNode::children_with_tok(int type) const {
		auto result = std::vector<AstNode const *>();
		for (auto &child : *this) {
			if (child.tok().type() == type) {
				result.push_back(&child);
			}
		}
		return result;
	}

	util::Result<AstNode const *, Error> AstNode::child_with_tok(int type) const {
		for (auto &child : *this) {
			if (child.type() == Type::Leaf && child.tok().type() == type) {
				return &child;
			}
		}
		return Error(ErrorType::MISSING_AST_NODE, std::format("AstNode {} does not contain child with type {}", str(), type));
	}

	Token const &AstNode::tok() const {
		log_assert(_type == Type::Leaf, "Can only call tok for leaf AstNodes");
		return *_token;
	}

	std::string AstNode::consumed_all() const {
		auto s = std::string();
		if (_type == Type::Rule) {
			for (auto &c : *this) {
				s += c.consumed_all();
			}
		} else {
			s = tok().content();
		}
		return s;
	}

	size_t AstNode::leaf_count() const {
		if (_type == Type::Leaf) return 1;
		size_t result = 0;
		for (auto &child : *this) {
			result += child.leaf_count();
		}
		return result;
	}

	size_t AstNode::child_count() const {
		size_t i = 0;
		auto n = _child_head;
		while (n) {
			n = n->_sibling_next;
			i++;
		}
		return i;
	}

	util::FileLocation AstNode::location() const {
		if (_type == Type::Leaf) {
			return _token->loc();
		} else {
			log_assert(_child_head, "Rule AstNode must have children");
			return _child_head->location();
		}
	}

	void AstNode::compress(std::set<std::string> const &cfg_names) {
		auto n = begin();
		while (n != end()) {
			n->compress(cfg_names);
			if (n->type() == Type::Rule) {
				auto f = std::find(
					cfg_names.begin(),
					cfg_names.end(),
					n->cfg_rule()
				);
				if (f == cfg_names.end()) {
					//Replace current n with all its children
					//Dont' bother deleting astnode. it will just be unused.
					if (n->_sibling_prev == nullptr) {
						_child_head = n->_child_head;
					} else {
						n->_sibling_prev->_sibling_next = n->_child_head;
						n->_child_head->_sibling_prev = n->_sibling_prev;
					}
					if (n->_sibling_next == nullptr) {
						_child_tail = n->_child_tail;
					} else {
						n->_sibling_next->_sibling_prev = n->_child_tail;
						n->_child_tail->_sibling_next = n->_sibling_next;
					}
				}
			}
			n++;
		}
	}

	void AstNode::trim() {
		for (auto &child : *this) {
			child.trim();
			if (!child.tok().exists() && child.begin() == child.end()) {
				if (child._sibling_next) {
					child._sibling_next = child._sibling_next->_sibling_next;
					child._sibling_next->_sibling_prev = &child;
				}
			}
		}
	}

	AstNode AstNode::trimmed() const {
		auto r = *this;
		r.trim();
		return r;
	}

	std::string AstNode::str() const {
		auto str = std::string();
		format_debug(std::back_inserter(str));
		return str;
	}

	std::string AstNode::str_src() const {
		auto str = std::string();
		format_src(std::back_inserter(str));
		return str;
	}

	std::string AstNode::str_pre_order() const {
		auto str = std::string();
		format_pre_order(std::back_inserter(str));
		return str;
	}

	ParserContext::ParserContext(Token::Config const &tok_config):
		_tok_config(&tok_config)
	{ }

	void ParserContext::destroy() {
		_node_id = 0;
		_node_count = 0;
		_items.clear();
		_node_bank.clear();
	}

	std::vector<Token> const &ParserContext::get_tokens(util::StringRef str) {
		log_assert(_tok_config, "Tok config must be initiallized before calling get_tokens");
		auto &item = _items[str.location().file_name];
		if (item.source.empty()) {
			item.source = str.str();
			if (_tok_config->templ) {
				item.tokens = tokenize_templ({item.source.c_str(), str.location().file_name.c_str()});
			} else {
				item.tokens = tokenize({item.source.c_str(), str.location().file_name.c_str()}, *_tok_config);
			}
		}
		return item.tokens;
	}

	AstNode &ParserContext::create_tok_node(Token const &token) {
		auto &n = create_node();
		n = AstNode::create_tok(++_node_id, token, *this);
		return n;
	}

	AstNode &ParserContext::create_rule_node(std::string const &cfg_name) {
		auto &n = create_node();
		n = AstNode::create_rule(++_node_id, cfg_name, *this);
		return n;
	}

	AstNode &ParserContext::create_node() {
		while (_node_count >= _node_bank.size() * 100) {
			_node_bank.push_back(std::vector<AstNode>(100));
		}
		auto &n = _node_bank[_node_count / 100][_node_count % 100];
		_node_count++;
		return n;
	}

	Token::Config const &ParserContext::tok_config() const {
		return *_tok_config;
	}

}
