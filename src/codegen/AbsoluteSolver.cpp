#include "AbsoluteSolver.hpp"

#include <glm/detail/qualifier.hpp>
#include <string>
#include <variant>
#include <vector>
#include <memory>

#include "util/FileLocation.hpp"
#include "Tokenizer.hpp"


#include "util/Util.hpp"
#include "util/log.hpp"
#include "util/PrintTools.hpp"
#include "util/NullStream.hpp"


namespace cg::abs {
	std::ostream &log_abs(util::FileLocation const &loc) {
		if (g_log_abs) {
			return log_trace(loc, "_ABS");
		} else {
			return util::null_stream;
		}
	}

	StackElement::StackElement() = default;

	StackElement::StackElement(StackElement const &other): _value(other._value) {}

	StackElement::StackElement(StackElement &&other): _value(std::move(other._value)) {}

	StackElement::StackElement(AstNode &node):
		_value(&node)
	{}

	StackElement &StackElement::operator=(StackElement const &other) {
		_value = other._value;
		return *this;
	}

	StackElement &StackElement::operator=(StackElement &&other) {
		_value = std::move(other._value);
		return *this;
	}

	StackElement::StackElement(uint32_t table_state):
		_value(table_state)
	{}

	bool StackElement::is_table_state() const {
		return std::holds_alternative<uint32_t>(_value);
	}

	uint32_t StackElement::table_state() const {
		log_assert(std::holds_alternative<uint32_t>(_value), "tablestate must hold uint32_t");
		return std::get<uint32_t>(_value);
	}

	bool StackElement::is_node() const {
		log_assert(std::holds_alternative<AstNode*>(_value), "tablestate must hold astnode");
		return std::holds_alternative<AstNode*>(_value);
	}

	AstNode const &StackElement::node() const {
		log_assert(std::holds_alternative<AstNode*>(_value), "tablestate must hold astnode");
		return *std::get<AstNode*>(_value);
	}

	AstNode &StackElement::node() {
		log_assert(std::holds_alternative<AstNode*>(_value), "tablestate must hold astnode");
		return *std::get<AstNode*>(_value);
	}


	std::ostream &StackElement::debug(std::ostream &os) const {
		if (is_table_state()) {
			return os << table_state();
		} else if (is_node()) {
			return os << node();
		} else {
			return os << "UNKNOWN";
		}
	}

	util::Result<AbsoluteSolver::Ptr, Error> AbsoluteSolver::create(
		CfgContext::Ptr &&context
	) {
		auto r = std::make_unique<AbsoluteSolver>();
		r->_ctx = std::move(context);

		for (auto &set : r->_ctx->cfg_rule_sets()) {
			for (auto &rule : set.rules()) {
				r->_rules.push_back(rule);
			}
			if (set == *r->_ctx->get_root()) {
				r->_root_rule = set.name();
			}
		}

		r->_table = AbsoluteTable(*r->_ctx);

		auto initial = r->_get_var(r->_ctx->get_root()->name());

		r->_add_state(initial);

		return r;
	}

	void AbsoluteSolver::print_table(
		std::ostream &os
	) {
		auto rule_strs = std::vector<std::string>();
		for (auto &set : _ctx->cfg_rule_sets()) {
			for (auto &rule : set.rules()) {
				rule_strs.push_back("<" + set.name() + "> -> " + rule.str(_ctx->tok_config()));
			}
		}
		os << util::plist_enumerated(rule_strs, true);

		return _table.print(os);
	}

	util::Result<AstNode*, Error> AbsoluteSolver::parse(
		util::StringRef const &str,
		ParserContext &parser_ctx
	) {
		log_trace() << "Starting AbsoluteSolver" << std::endl;
		auto &tokens = parser_ctx.get_tokens(str);
		log_trace() << "Token list is " << plist_tok(tokens, parser_ctx.tok_config()) << std::endl;
		log_assert(!tokens.empty(), "Tokens must be non-empty");
		uint32_t node_id=0;
		// uint32_t is the current state
		auto stack = std::vector<StackElement>();
		stack.push_back(0);
		auto t = tokens.begin();
		while (1) {
			log_assert(stack.back().is_table_state(), "Stack must end with a state");
			uint32_t cur_state_id = stack.back().table_state();
			int cur_t;
			if (t >= tokens.end()) {
				cur_t = int(Token::Type::Eof);
			} else {
				cur_t = t->type();
			}
			uint32_t action = _table.lookup_tok(cur_state_id, cur_t);
			if (action == 0) {
				return Error(
					ErrorType::INVALID_PARSE,
					std::format(
						"Unexpected token: {} at {}\n"
						"{}\n"
						"Currently parsing:\n"
						"{}",
						t->debug_str(parser_ctx.tok_config()), t->loc(),
						util::debug_file_loc(std::string(str.str()), t->loc()),
						_table.row_state(cur_state_id).str()
					)
				);
			}
			log_abs() << "state_" << cur_state_id << "["
				<< parser_ctx.tok_config().name_table[cur_t] << "] == "
				<< _table.action_str(action) << std::endl;

			if (action == AbsoluteTable::ACCEPT_ACTION) {
				//stack.push_back(parser_ctx.create_tok_node(*t));
				//stack.push_back(StackElement(action));
				// Reduce the root
				//log_debug() << "Before reduce: " << util::plist(stack) << std::endl;
				/*_reduce(
					stack,
					_root_rule,
					node_id,
					parser_ctx
				);
				log_debug() << "After reduce: " << util::plist(stack) << std::endl;
*/
				log_abs() << "Accepting" << std::endl;
				break;
			} else if (action & AbsoluteTable::REDUCE_MASK) {
				uint32_t production_rule_id = action & ~AbsoluteTable::REDUCE_MASK;
				if (_reduce(
					stack,
					production_rule_id,
					node_id,
					parser_ctx
				)->cfg_rule() == _root_rule) {
					break;
				}
			} else {
				if (cur_t == int(Token::Type::Eof)) {
					//return Error(ErrorType::UNEXPECTED_TOKEN, util::f("Reached EOF unexpectedly"));
				}
				//TODO: update source location
				stack.push_back(StackElement(
						parser_ctx.create_tok_node(*t)
				));
				log_abs() << "Added " << t->debug_str(parser_ctx.tok_config())
					<< " to stack. " << std::endl;
				stack.push_back(StackElement(action)); // push back the next state
				t++;
			}
		}
		if (stack.size() != 3) {
			log_trace() << "Stack is: " << util::plist(stack) << std::endl;
			return Error(ErrorType::INVALID_ABS_STACK, "Stack must contain 3 elements");
		}
		if (!stack[1].is_node()) {
			return Error(ErrorType::INVALID_ABS_STACK, "The second element must be a node");
		}
		return &stack[1].node();
	}

	CfgContext const &AbsoluteSolver::cfg() const {
		return *_ctx;
	}

	CfgContext &AbsoluteSolver::cfg() {
		return *_ctx;
	}

	AstNode *AbsoluteSolver::_reduce(
		std::vector<StackElement> &stack,
		uint32_t rule_id,
		uint32_t &node_id,
		ParserContext &parser_ctx
	){
		auto &rule = _get_rule(rule_id);
		log_assert(rule.leaves().size() <= stack.size() * 2 + 1, "Stack must contain enough elements for the rule");
		auto &new_node = parser_ctx.create_rule_node(_ctx->cfg_rule_sets()[rule.set_id()].name());
		for (uint32_t i = stack.size() - rule.leaves().size() * 2; i < stack.size(); i += 2) {
			new_node.add_child(stack[i].node());
		}
		for (uint32_t i = 0; i < rule.leaves().size(); i++) {
			stack.pop_back();
			stack.pop_back();
		}

		auto cur_state_id = stack.back().table_state();
		auto cur_rule_set = rule.set_id();
		auto next_state_id = _table.lookup_ruleset(cur_state_id, cur_rule_set);

		auto &os = log_abs();
		os << "Reducing using rule <" << new_node.cfg_rule() << "> <- ";
		rule.print_debug(os, parser_ctx.tok_config()) << std::endl;

		stack.push_back(StackElement(new_node));
		stack.push_back(StackElement(next_state_id));

		return &new_node;
	}

	uint32_t AbsoluteSolver::_add_state(TableState const &state_rule) {
		if (_table.contains_row(state_rule)) return _table.row_id(state_rule);

		auto new_state = _table.row(state_rule);
		auto new_state_id = _table.row_id(state_rule);

		auto unsorted_rules = _drill(state_rule);

		//Do not check a character. Instead reduce.
		//Right now, can only reduce if it is the only rule in a group
		auto end_rules = unsorted_rules.find_ends();
		if (end_rules.size() == 1) {
			if (end_rules.begin()->set().name() == _ctx->get_root()->name() && false) {
				//Always accept
				for (auto &s : new_state) {
					s = AbsoluteTable::ACCEPT_ACTION;
				}
			} else {
				for (auto &s : new_state) {
					s = _get_rule_id(*end_rules.begin()) | AbsoluteTable::REDUCE_MASK;
				}
			}
		} else if (end_rules.size() > 1) {
			log_fatal_error() << "Multiple end rules for state: " << state_rule
				<< " end rules: " << util::plist(end_rules) << std::endl;
		}

		//group by leaf type. We already handeled positions at the end a rule so we
		//don't need to handle that
		auto groups = _group_rules(unsorted_rules);
		for (auto &[leaf, rules] : groups) {
			
			log_assert(
				leaf.type() != CfgLeaf::Type::empty,
				"CfgContext must be simplified before using AbsoluteSolver"
			);

			auto next = rules.step();

			if (leaf.type() == CfgLeaf::Type::token) {
				_table.lookup_tok(state_rule, leaf.token_type()) = _add_state(next);
			} else {
				_table.lookup_ruleset(state_rule, _ctx->rule_id(leaf.var_name())) = _add_state(next);
			}
		}

		return new_state_id;
	}

	uint32_t AbsoluteSolver::_get_rule_id(RulePos const &pos) {
		// One indexed to keep things consistent with other references in this file
		uint32_t result = 1;
		uint32_t set_i=0;
		for (auto &set : _ctx->cfg_rule_sets()) {
			if (pos.set_index() > set_i) {
				set_i++;
				result += set.rules().size();
			} else {
				result += pos.rule_index();
				break;
			}
		}
		log_assert(_rules[result-1] == pos.rule(), "_rules does not match layout of cfg_rule_sets");
		return result;
	}

	CfgRule const &AbsoluteSolver::_get_rule(uint32_t id) {
		log_assert(id != 0, "Can't get rule for id 0");
		return _rules[id-1];
	}

	TableState AbsoluteSolver::_get_var(std::string const &str) {
		auto r = TableState();
		for (uint32_t i = 0; i < _ctx->cfg_rule_sets().size(); i++) {
			auto &set = _ctx->cfg_rule_sets()[i];
			if (set.name() == str) {
				for (uint32_t j = 0; j < set.rules().size(); j++) {
					r.add_rule(RulePos(i, j, 0, *_ctx));
				}
				return r;
			}
		}

		log_error() << "Couldn't find var of name " << str << std::endl;
		return {};
	}

	std::string AbsoluteSolver::_state_str(TableState const &state) const {
		auto r = std::string();
		for (auto &rule : state) {
			r += rule.str() + "\n";
		}
		return r;
	}

	void AbsoluteSolver::_drill(
		TableState const &start,
		TableState &children,
		bool is_root
	) {
		for (auto &rule : start) {
			if (rule.is_end()) {
				children.add_rule(rule);
				continue;
			}
			auto &leaf = rule.leaf();
			if (leaf.type() == CfgLeaf::Type::var) {
				if (!is_root) {
					children.add_rule(rule);
				}
				auto all_children = _get_var(leaf.var_name());
				auto unique_children = TableState();
				for (auto &pos : all_children) {
					if (!children.contains(pos)) {
						unique_children.add_rule(pos);
					}
				}

				_drill(unique_children, children, false);
			} else {
				children.add_rule(rule);
			}
		}
	}

	TableState AbsoluteSolver::_drill(TableState const &start) {
		auto r = TableState();
		_drill(start, r, false);
		return r;
	}

	std::vector<AbsoluteSolver::RuleGroup> AbsoluteSolver::_group_rules(
		TableState const &children
	) {
		auto r = std::vector<AbsoluteSolver::RuleGroup>();
		if (children.empty()) return r;
		for (auto &child : children) {
			if (child.is_end()) continue;
			auto &leaf = child.leaf();
			RuleGroup *matched = nullptr;
			for (auto &group : r) {
				if (group.leaf == leaf) {
					matched = &group;
				}
			}
			if (matched == nullptr) {
				r.push_back(RuleGroup());
				matched = &r[r.size() - 1];
				matched->leaf = leaf;
			}
			log_assert(matched, "matched must be initialized.");
			matched->rules.add_rule(child);
		}
		return r;
	}
}
