#pragma once

#include <concepts>
#include <vector>
#include "Object.hpp"
#include "util/log.hpp"
#include "util/Util.hpp"
#include "util/UIDList.hpp"

namespace serial {
	template<typename T>
	class Vector: public Object {
		public:
			using Container = std::vector<T>;

			using reference = Container::reference;
			using const_reference = Container::const_reference;

			using iterator = Container::iterator;
			using const_iterator = Container::const_iterator;

			using size_type = Container::size_type;

			static const uint32_t TYPE_ID = 1;

			class TRemove: public Transaction {
				public:
					TRemove(size_type id): _id(id) {}

					static Ptr create(size_type id) {
						return std::make_unique(id);
					}

					Ptr apply(Object &obj) {
						log_assert(obj.type_id() == TYPE_ID, std::format("Expecting object of type Vector buf got ", obj.type_str()));
						Vector<T> &vobj = obj;

						vobj._ignore_start();
						auto element = std::move(vobj[_id]);
						vobj.remove(_id);
						vobj._ignore_end();

						return TInsert::create(_id, std::move(element));
					}

				private:
					size_type _id = 0;
			};

			class TInsert: public Transaction {
				public:
					TInsert(size_type idx, T &&value):
						_idx(idx),
						_value(std::move(value))
					{}

					static Ptr create(size_type idx, T &&value) {
						return std::make_unique(idx, std::move(value));
					}

					Ptr apply(Object &obj) {
						log_assert(
							obj.type_id() == TYPE_ID,
							std::format("Expecting object of type Vector but got {}", obj.type_str())
						);
						Vector<T> &vobj = obj;

						vobj._ignore_start();
						vobj.insert(_idx, std::move(_value));
						vobj._ignore_end();

						return TRemove::create(_idx);
					}

				private:
					size_type _idx;
					T _value;
			};

		public:
			Vector() = default;
			Vector(std::vector<T> const &v): _v(v) {};
			Vector(std::vector<T> &&v): _v(v) {};

			Vector(Vector const &other) {
				_v = other._v;
				size_t idx = 0;
				for (auto &child : _v) {
					if constexpr (std::derived_from<T, Object>) {
						_adopt_child(child);
						_set_idx(child, idx);
					}
					idx++;
				}
			}

			Vector(Vector &&other) {
				_v = std::move(other._v);
				size_t idx = 0;
				for (auto &child : _v) {
					if constexpr (std::derived_from<T, Object>) {
						_adopt_child(child);
						_set_idx(child, idx);
					}
					idx++;
				}
			}

			Vector &operator=(Vector const &other) {
				_v = other._v;
				size_t idx = 0;
				for (auto &child : _v) {
					if constexpr (std::derived_from<T, Object>) {
						_adopt_child(child);
						_set_idx(child, idx);
					}
					idx++;
				}
				return *this;
			}

			Vector &operator=(Vector &&other) {
				_v = std::move(other._v);
				size_t idx = 0;
				for (auto &child : _v) {
					if constexpr (std::derived_from<T, Object>) {
						_adopt_child(child);
						_set_idx(child, idx);
					}
					idx++;
				}
				return *this;
			}

			bool has_value() const {
				return !_v.empty();
			}

			uint32_t type_id() const { return TYPE_ID; }
			const char *type_str() const { return "Vector"; }

			Object *compound_property(uint32_t idx) {
				if constexpr (std::derived_from<T, Object>) {
					if (idx >= _v.size()) {
						return nullptr;
					}
					return static_cast<Object*>(&_v[idx]);
				}
				return nullptr;
			}

			reference operator[](size_type pos) { return _v[pos]; }
			const_reference operator[](size_type pos) const { return _v[pos]; }

			reference front() { return _v.front(); }
			const_reference front() const { return _v.front(); }

			reference back() { return _v.back(); }
			const_reference back() const { return _v.back(); }

			iterator begin() { return _v.begin(); }
			const_iterator begin() const { return _v.begin(); }

			iterator end() { return _v.end(); }
			const_iterator end() const { return _v.end(); }

			void push_back(T &&value) {
				insert(_v.size(), std::move(value));

				if constexpr (std::is_base_of_v<Object, T>) {
					_adopt_child(_v.back());
					_set_idx(_v.back(), _v.size() - 1);
				}
			}

			void pop_back() {
				remove(_v.size() - 1);
			}

			void remove(size_t idx) {
				log_assert(idx >= 0 && idx < _v.size(), std::format("Remove idx {} is not within bounds", idx));

				_implicit_start();
				_add_transaction(TInsert::create(idx, std::move(_v[idx])));
				_v.erase(_v.begin() + idx);
				_implicit_end();
			}

			void insert(size_t idx, T &&value) {
				log_assert(idx >= 0 && idx <= _v.size(), std::format("Insert idx {} is not within bounds", idx));

				_implicit_start();
				_add_transaction(TRemove::create(idx));
				_v.insert(_v.begin() + idx, std::move(value));
				_implicit_end();
			}

		private:
			Container _v;
	};

	template<std::derived_from<Object> T>
	class UIDList: public Object {
		public:
			static const uint32_t TYPE_ID = 2;

			class TRemove: public Transaction {
				public:
					TRemove(size_t id): _id(id) {}

					static Ptr create(size_t id) {
						return std::make_unique<TRemove>(id);
					}

					Ptr apply(Object &obj) {
						log_assert(obj.type_id() == TYPE_ID, std::format("Expecting object of type UIDList but got {}", obj.type_str()));

						UIDList<T> &cast_obj = obj;

						cast_obj._ignore_start();
						auto element = std::move(cast_obj[_id]);
						cast_obj._list.remove(_id);
						cast_obj._ignore_end();

						return TInsert::create(_id, std::move(element));
					}

				private:
					size_t _id = 0;
			};

			class TInsert: public Transaction {
				public:
					TInsert(size_t id, T &&value): _id(id), _value(std::move(value)) {}

					static Ptr create(size_t id, T &&value) {
						return new TInsert(id, std::move(value));
					}

					Ptr apply(Object &obj) {
						log_assert(obj.type_id() == TYPE_ID, std::format("Expecting object of type UIDList but got {}", obj.type_str()));
						UIDList<T> &cast_obj = obj;

						auto id = Container::IdTrait()(_value);

						cast_obj._ignore_start();
						cast_obj.insert(std::move(_value));
						cast_obj._ignore_end();

						return TRemove::create(id);
					}

				private:
					size_t _id;
					T _value;
			};

		public:
			using Container = ::util::UIDList<T>;
			using Element = Container::Element;
			using iterator = Container::iterator;
			using const_iterator = Container::const_iterator;

		public:
			UIDList() = default;

			UIDList(UIDList const &other) {
				_list = other._list;
				int idx = 0;
				for (auto &child : _list) {
					if constexpr (std::derived_from<T, Object>) {
						_adopt_child(child);
						_set_idx(child, idx);
					}
					idx++;
				}
			}

			UIDList(UIDList &&other) {
				_list = std::move(other._list);
				int idx = 0;
				for (auto &child : _list) {
					if constexpr (std::derived_from<T, Object>) {
						_adopt_child(child);
						_set_idx(child, idx);
					}
					idx++;
				}
			}

			UIDList &operator=(UIDList const &other) {
				_list = other._list;
				int idx = 0;
				for (auto &child : _list) {
					if constexpr (std::derived_from<T, Object>) {
						_adopt_child(child);
						_set_idx(child, idx);
					}
					idx++;
				}
				return *this;
			}

			UIDList &operator=(UIDList &&other) {
				_list = std::move(other._list);
				int idx = 0;
				for (auto &child : _list) {
					if constexpr (std::derived_from<T, Object>) {
						_adopt_child(child);
						_set_idx(child, idx);
					}
					idx++;
				}
				return *this;
			}

			bool has_value() const {
				return !_list.empty();
			}

			uint32_t type_id() const { return TYPE_ID; }
			const char *type_str() const { return "UIDList"; }

			iterator begin() {
				return _list.begin();
			}

			Object *compound_property(uint32_t idx) {
				if constexpr(std::derived_from<T, Object>) {
					if (!_list.contains(idx)) {
						return nullptr;
					}
					return static_cast<Object*>(&_list[idx]);
				} else {
					return nullptr;
				}
			}

			iterator end() {
				return _list.end();
			}

			const_iterator begin() const {
				return _list.begin();
			}
			const_iterator end() const {
				return _list.end();
			}

			Element &operator[](uint32_t id) { return _list[id]; }
			Element const &operator[](uint32_t id) const { return _list[id]; }

			uint32_t get_id() const {
				return _list.get_id();
			}

			bool insert(T &&element) {
				_implicit_start();
				auto id = Container::IdTrait()(element);
				auto r = _list.insert(std::move(element));
				_implicit_end();

				_add_transaction(TRemove::create(id));

				return r;
			}

			void remove(uint32_t id) {
				_implicit_start();
				//TODO: make sure uidlist can resuse id
				auto e = std::move(_list[id]);
				_add_transaction(TInsert(id, std::move(e)));
				_implicit_end();
			}

		private:
			Container _list;
	};
}
