#pragma once

#include <cstddef>
#include <cstdint>
#include <iterator>

namespace cg {
	class AstNode;
	class AstNodeIterator {
		public:
			using value_type = AstNode;
			using reference = AstNode&;
			using difference_type = std::ptrdiff_t;
			
			using pointer = AstNode*;

		public:
			AstNodeIterator() = default;

			AstNodeIterator(AstNodeIterator const &other) = default;
			AstNodeIterator& operator=(AstNodeIterator const &other) = default;

			AstNodeIterator(AstNode *node);

			AstNodeIterator& operator++();

			AstNodeIterator operator++(int);

			reference operator[](uint32_t i) const;

			bool operator==(AstNodeIterator const &other) const;
			bool operator!=(AstNodeIterator const &other) const;

			reference operator*() const;

			pointer operator->() const;


		private:
			AstNode *_node=nullptr;;
	};

	class ConstAstNodeIterator {
		public:
			using value_type = AstNode;
			using reference = AstNode const &;
			using difference_type = std::ptrdiff_t;

			using pointer = AstNode const *;

		public:
			ConstAstNodeIterator() = default;

			ConstAstNodeIterator(ConstAstNodeIterator const &other) = default;
			ConstAstNodeIterator& operator=(ConstAstNodeIterator const &other) = default;

			ConstAstNodeIterator(AstNode const *node);

			ConstAstNodeIterator& operator++();

			ConstAstNodeIterator operator++(int);

			reference operator[](uint32_t i);

			bool operator==(ConstAstNodeIterator const &other) const;
			bool operator!=(ConstAstNodeIterator const &other) const;

			reference operator*() const;

			pointer operator->() const;

		private:
			AstNode const *_node=nullptr;
	};

	static_assert(std::input_or_output_iterator<AstNodeIterator>);
	static_assert(std::sentinel_for<AstNodeIterator, AstNodeIterator>);

	static_assert(std::input_or_output_iterator<ConstAstNodeIterator>);
	static_assert(std::sentinel_for<ConstAstNodeIterator, ConstAstNodeIterator>);

};
