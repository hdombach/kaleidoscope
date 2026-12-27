#include "AstNodeIterator.hpp"
#include "AstNode.hpp"

namespace cg {
	AstNodeIterator::AstNodeIterator(AstNode *node): _node(node) {}

	AstNodeIterator& AstNodeIterator::operator++() {
		_node = _node->_sibling_next;
		return *this;
	}

	AstNodeIterator AstNodeIterator::operator++(int) {
		auto r = *this;
		++(*this);
		return r;
	}

	AstNodeIterator::reference AstNodeIterator::operator[](uint32_t i) {
		auto r = *this;
		while (i > 0) {
			r++;
			i--;
		}
		return *r;
	}

	bool AstNodeIterator::operator==(AstNodeIterator const &other) const {
		return _node == other._node;
	}

	bool AstNodeIterator::operator!=(AstNodeIterator const &other) const {
		return !(*this == other);
	}

	AstNodeIterator::reference AstNodeIterator::operator*() { return *_node; }
	AstNodeIterator::const_reference AstNodeIterator::operator*() const { return *_node; }

	AstNodeIterator::pointer AstNodeIterator::operator->() { return _node; }
	AstNodeIterator::const_pointer AstNodeIterator::operator->() const { return _node; }
}
