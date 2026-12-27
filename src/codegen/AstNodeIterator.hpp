#pragma once

#include <cstddef>
#include <cstdint>
#include <iterator>

namespace cg {
	class AstNode;
	class AstNodeIterator {
		public:
			using reference = AstNode&;
			using const_reference = const AstNode&;
			using difference_type = std::ptrdiff_t;
			
			using pointer = AstNode*;
			using const_pointer = const AstNode*;

		public:
			AstNodeIterator() = default;

			AstNodeIterator(AstNode *node);

			AstNodeIterator& operator++();

			AstNodeIterator operator++(int);

			reference operator[](uint32_t i);

			bool operator==(AstNodeIterator const &other) const;
			bool operator!=(AstNodeIterator const &other) const;

			reference operator*();
			const_reference operator*() const;

			pointer operator->();
			const_pointer operator->() const;


		private:
			AstNode *_node=nullptr;;
	};

	static_assert(std::input_or_output_iterator<AstNodeIterator>);
	static_assert(std::sentinel_for<AstNodeIterator, AstNodeIterator>);
};
