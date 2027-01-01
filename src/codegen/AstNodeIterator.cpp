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

	AstNodeIterator::reference AstNodeIterator::operator[](uint32_t i) const {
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

	AstNodeIterator::reference AstNodeIterator::operator*() const { return *_node; }

	AstNodeIterator::pointer AstNodeIterator::operator->() const { return _node; }

	ConstAstNodeIterator::ConstAstNodeIterator(AstNode const *node): _node(node) {}

	ConstAstNodeIterator& ConstAstNodeIterator::operator++() {
		_node = _node->_sibling_next;
		return *this;
	}

	ConstAstNodeIterator ConstAstNodeIterator::operator++(int) {
		auto r = *this;
		++(*this);
		return r;
	}

	ConstAstNodeIterator::reference ConstAstNodeIterator::operator[](uint32_t i) {
		auto r = *this;
		while (i > 0) {
			r++;
			i--;
		}
		return *r;
	}

	bool ConstAstNodeIterator::operator==(ConstAstNodeIterator const &other) const {
		return _node == other._node;
	}

	bool ConstAstNodeIterator::operator!=(ConstAstNodeIterator const &other) const {
		return !(*this == other);
	}

	ConstAstNodeIterator::reference ConstAstNodeIterator::operator*() const { return *_node; }

	ConstAstNodeIterator::pointer ConstAstNodeIterator::operator->() const { return _node; }
}
