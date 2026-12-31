# pragma once

#include <vector>
#include <cassert>

#include "util/result.hpp"
#include "CfgContext.hpp"

namespace cg::abs {
	/**
	 * @brief A reference to a position inside a rule production
	 */
	class RulePos {
		public:
			friend std::formatter<RulePos>;
		public:
			/**
			 * @brief Creates an empty RulePos
			 */
			RulePos() = default;
			/**
			 * @brief Creates a RulePos with an index into a production rule
			 * @param[in] set The rule set index in the context
			 * @param[in] rule The rule index in the rule set
			 * @param[in] offset The leaf index in the rule
			 * @param[in] context The context the position is indexing into
			 */
			RulePos(
				uint32_t set,
				uint32_t rule,
				uint32_t offset,
				CfgContext const &context
			);

			/**
			 * @brief Gets the corresponding rule set in the provided CfgContext
			 */
			CfgRuleSet const &set() const;
			/**
			 * @brief Gets the raw index for the set
			 */
			uint32_t set_index() const;
			/**
			 * @brief Gets the corresponding rule in the provided CfgContext
			 */
			CfgRule const &rule() const;
			/**
			 * @brief Gets the raw index for the rule
			 */
			uint32_t rule_index() const;
			/**
			 * @brief Gets the corresponding leaf in the provided CfgContext
			 */
			CfgLeaf const &leaf() const;
			/**
			 * @brief Gets the raw index for the leaf
			 */
			uint32_t leaf_index() const;

			/**
			 * @brief Gets the next leaf for the corresponding rule.
			 */
			RulePos next_leaf() const;

			/**
			 * @brief The string representation
			 */
			std::string str() const;

			/**
			 * @brief Is the position referencing the end of the rule
			 * If yes, this RulePos does not have a valid leaf associated with it
			 */
			bool is_end() const;

			bool operator<(RulePos const &rhs) const;
			bool operator==(RulePos const &rhs) const;
			bool operator>(RulePos const &rhs) const;

		private:
			/**
			 * @brief The referenced RuleSet
			 */
			uint32_t _set=0;
			/**
			 * @brief The referenced rule inside the rule set
			 */
			uint32_t _rule=0;
			/**
			 * @brief The offset in the rule
			 */
			uint32_t _offset=0;
			CfgContext const *_ctx=nullptr;
	};

	/**
	 * @brief The state of a table row consisting of a group of rules positions
	 */
	class TableState {
		public:
			using Container = std::set<RulePos>;
			using iterator = Container::iterator;
			using const_iterator = Container::const_iterator;

			friend std::formatter<TableState>;

			/**
			 * @brief Creates an empty TableState
			 */
			TableState() = default;

			iterator begin();
			iterator end();
			const_iterator begin() const;
			const_iterator end() const;

			/**
			 * @brief Adds a new rule
			 */
			void add_rule(RulePos const &pos);
		
			/**
			 * @brief Does the TableState contain a RulePos
			 */
			bool contains(RulePos const &pos) const;

			/**
			 * @brief Is the TableState empty
			 */
			bool empty() const;

			/**
			 * @brief A string representation of a TableState
			 */
			std::string str() const;

			/**
			 * @brief Does the TableState contain a position at the end of a rule
			 */
			bool contains_end() const;

			std::set<RulePos> find_ends() const;

			/**
			 * @brief Creates a new TableState with every RulePos incrimented by one
			 */
			TableState step();

			bool operator==(TableState const &other) const;
		private:
			Container _rules;
	};

	/**
	 * @brief Table for quickly parsing a file
	 */
	class AbsoluteTable {
		public:
			using Row = std::ranges::subrange<uint32_t *, uint32_t *>;
			/**
			 * @brief An entry in the table
			 * 
			 * Consists of the following actions
			 * - Invalid operation: 0
			 * - Consume a token. Value is index into table (starts at 1)
			 * - Reduce a rule. Is masked with REDUCE_MASK. Starts counting from 1.
			 */
			using Entry = uint32_t;

			static const uint32_t ACCEPT_ACTION = 0xffffffff;
			static const uint32_t REDUCE_MASK = 0x80000000;

			AbsoluteTable() = default;
			AbsoluteTable(CfgContext const &ctx);

			/**
			 * @brief Prints a debug table
			 * @param[in] os: ostream to print to
			 */
			void print(std::ostream &os);

			/**
			 * @brief Returns a row for a corresponding table_state.
			 * If the row doesn't exist yet, create a new row
			 * @param[in] table_state
			 */
			Row row(TableState const &table_state);

			uint32_t row_id(TableState const &table_state);

			/**
			 * @brief Returns a row for a corresponding state id
			 * @param[in] table_state
			 */
			Row row(Entry const &state_id);

			/**
			 * @brief does a row exist for a table_state yet
			 * @param[in] table_state
			 * @returns bool
			 */
			bool contains_row(TableState const &table_state);

			/**
			 * @brief Looks up a cell for a corresponding row and character
			 * @param[in] row
			 * @param[in] c
			 * @returns id of the new state
			 */
			Entry &lookup_tok(TableState const &row, uint32_t t);

			/**
			 * @brief Looks up a cell for a corresponding row and token
			 * @param[in] state_id
			 * @param[in] c
			 * @returns id of the new state
			 */
			Entry &lookup_tok(uint32_t state_id, uint32_t t);

			/**
			 * @brief Gets the next state for a given set
			 * @param[in] index of row
			 */
			Entry &lookup_ruleset(TableState const &row, uint32_t ruleset);

			/**
			 * @brief Looks up a cell for a corresponding row and ruleset id
			 * @param[in] state_id
			 * @param[in] c
			 * @returns id of the new state
			 */
			Entry &lookup_ruleset(uint32_t state_id, uint32_t ruleset);

			/**
			 * @brief Gets the string representation of an action
			 * @param[in] uint32_t action 
			 * @returns String representation
			 */
			std::string action_str(uint32_t action) const;

			/**
			 * @brief Gets the state for a current state id
			 */
			TableState const &row_state(uint32_t state_id) const;

		private:
			CfgContext const *_ctx = nullptr;
			uint32_t _token_size;
			uint32_t _ruleset_size;
			std::vector<uint32_t> _states;
			std::vector<TableState> _table_states;

			uint32_t _state_size() const;
	};
}

template<>
struct std::formatter<cg::abs::RulePos> {
	constexpr auto parse(std::format_parse_context const &ctx) {
		assert(ctx.begin() == ctx.end() || *ctx.begin() == '}');
		return ctx.begin();
	}

	template<class FormatContext>
	auto format(cg::abs::RulePos const &rhs, FormatContext &ctx) const {
		auto i = ctx.out();
		auto &r = rhs.rule();
		uint32_t ix = 0;
		for (auto &leaf : r.leaves()) {
			if (ix == rhs._offset) {
				i = std::format_to(i, "|");
			} else {
				i = std::format_to(i, " ");
			}
			//leaf TODO
			i = std::format_to(i, "{}", leaf.str(rhs._ctx->tok_config()));
			ix++;
		}
		if (rhs._offset >= r.leaves().size()) {
			i = std::format_to(i, "|");
		}
		return i;
	};
};

template<>
struct std::formatter<cg::abs::TableState> {
	constexpr auto parse(std::format_parse_context const &ctx) {
		assert(ctx.begin() == ctx.end() || *ctx.begin() == '}');
		return ctx.begin();
	}

	template<class FormatContext>
	auto format(cg::abs::TableState const &rhs, FormatContext &ctx) const {
		auto i = ctx.out();
		for (auto &rule : rhs._rules) {
			i = std::format_to(i, "{}\n", rule);
		}
		return i;
	}
};
