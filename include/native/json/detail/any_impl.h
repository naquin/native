//
// Copyright (c) 2015 Mike Naquin. All rights reserved.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//

#pragma once

#include "native/detail/stream_type.h"
#include "native/json/parser.h"
#include "native/json/writer.h"
#include "native/string_builder.h"

#include <algorithm>
#include <iterator>
#include <sstream>
#include <utility>

namespace native {
namespace json {

template <typename String>
struct basic_any<String>::object_key_iterator {
    using iterator_category = std::forward_iterator_tag;
    using value_type = String;
    using difference_type = std::ptrdiff_t;
    using pointer = const value_type*;
    using reference = const value_type&;

    object_key_iterator(
        typename basic_any<String>::object::const_iterator element)
        : _element{element} {}

    reference operator*() const { return _element->first; }
    pointer operator->() const { return &_element->first; }

    object_key_iterator& operator++(int) {
        ++_element;
        return *this;
    }

    object_key_iterator operator++() {
        const auto result = *this;
        ++_element;
        return result;
    }

    bool operator==(const object_key_iterator& right) const {
        return _element == right._element;
    }

    bool operator!=(const object_key_iterator& right) const {
        return _element != right._element;
    }

private:
    typename basic_any<String>::object::const_iterator _element;
};

template <typename String>
struct basic_any<String>::object_value_iterator {
    using iterator_category = std::forward_iterator_tag;
    using value_type = basic_any;
    using difference_type = std::ptrdiff_t;
    using pointer = const value_type*;
    using reference = const value_type&;

    object_value_iterator(
        typename basic_any<String>::object::const_iterator element)
        : _element{element} {}

    reference operator*() const { return _element->second; }
    pointer operator->() const { return &_element->second; }

    object_value_iterator& operator++(int) {
        ++_element;
        return *this;
    }

    object_value_iterator operator++() {
        const auto result = *this;
        ++_element;
        return result;
    }

    bool operator==(const object_value_iterator& right) const {
        return _element == right._element;
    }

    bool operator!=(const object_value_iterator& right) const {
        return _element != right._element;
    }

private:
    typename basic_any<String>::object::const_iterator _element;
};

template <typename String>
struct basic_any<String>::object_item_iterator {
    using value_type = typename basic_any<String>::object::value_type;

    object_item_iterator(
        typename basic_any<String>::object::const_iterator element)
        : _element{element} {}

    const value_type& operator*() const { return *_element; }
    const value_type* operator->() const { return &(*_element); }

    object_item_iterator& operator++(int) {
        ++_element;
        return *this;
    }

    object_item_iterator operator++() {
        const auto result = *this;
        ++_element;
        return result;
    }

    bool operator==(const object_item_iterator& right) const {
        return _element == right._element;
    }

    bool operator!=(const object_item_iterator& right) const {
        return _element != right._element;
    }

private:
    typename basic_any<String>::object::const_iterator _element;
};

template <typename String>
template <typename Iterator>
struct basic_any<String>::object_range {
    using const_iterator = Iterator;
    using value_type = typename Iterator::value_type;

    object_range(const basic_any<String>::object* object = nullptr)
        : _object(object) {}

    Iterator begin() const { return _object->begin(); }

    Iterator end() const { return _object->end(); }

private:
    const basic_any<String>::object* _object;
};

template <typename String>
inline basic_any<String>::basic_any() noexcept
    : _data{nullptr} {}

template <typename String>
inline basic_any<String>::basic_any(std::nullptr_t) noexcept
    : _data{nullptr} {}

template <typename String>
basic_any<String>::basic_any(element_type type)
    : _data{nullptr} {
    switch (type) {
        case json_null:
            _data = nullptr;
            break;
        case json_bool:
            _data = false;
            break;
        case json_integer:
            _data = 0LL;
            break;
        case json_real:
            _data = 0.0L;
            break;
        case json_string:
            _data = string_type{};
            break;
        case json_array:
            _data = array{};
            break;
        case json_object:
            _data = object{};
            break;
    }
}

template <typename String>
inline basic_any<String>::basic_any(bool value)
    : _data{value} {}

template <typename String>
inline basic_any<String>::basic_any(short value)
    : _data{static_cast<long long>(value)} {}

template <typename String>
inline basic_any<String>::basic_any(unsigned short value)
    : _data{static_cast<long long>(value)} {}

template <typename String>
inline basic_any<String>::basic_any(int value)
    : _data{static_cast<long long>(value)} {}

template <typename String>
inline basic_any<String>::basic_any(unsigned value)
    : _data{static_cast<long long>(value)} {}

template <typename String>
inline basic_any<String>::basic_any(long value)
    : _data{static_cast<long long>(value)} {}

template <typename String>
inline basic_any<String>::basic_any(unsigned long value)
    : _data{static_cast<long long>(value)} {}

template <typename String>
inline basic_any<String>::basic_any(long long value)
    : _data{value} {}

template <typename String>
inline basic_any<String>::basic_any(unsigned long long value)
    : _data{static_cast<long long>(value)} {}

template <typename String>
inline basic_any<String>::basic_any(float value)
    : _data{static_cast<long double>(value)} {}

template <typename String>
inline basic_any<String>::basic_any(double value)
    : _data{static_cast<long double>(value)} {}

template <typename String>
inline basic_any<String>::basic_any(long double value)
    : _data{value} {}

template <typename String>
inline basic_any<String>::basic_any(const char* value)
    : basic_any{string_type{value}} {}

template <typename String>
inline basic_any<String>::basic_any(const string_type& value)
    : _data{value} {}

template <typename String>
inline basic_any<String>::basic_any(const array& value)
    : _data{value} {}

template <typename String>
inline basic_any<String>::basic_any(array&& value)
    : _data{std::move(value)} {}

template <typename String>
inline basic_any<String>::basic_any(const object& value)
    : _data{value} {}

template <typename String>
inline basic_any<String>::basic_any(object&& value)
    : _data{std::move(value)} {}

template <typename String>
inline element_type basic_any<String>::type() const {
    switch (_data.index()) {
        case 0:
            return json_null;
        case 1:
            return json_bool;
        case 2:
            return json_integer;
        case 3:
            return json_real;
        case 4:
            return json_string;
        case 5:
            return json_array;
        case 6:
            return json_object;
    }
    NATIVE_UNREACHABLE();
}

template <typename String>
inline bool basic_any<String>::is_null() const {
    return std::holds_alternative<std::nullptr_t>(_data);
}

template <typename String>
inline bool basic_any<String>::is_object() const {
    return std::holds_alternative<object>(_data);
}

template <typename String>
inline bool basic_any<String>::is_array() const {
    return std::holds_alternative<array>(_data);
}

template <typename String>
inline bool basic_any<String>::is_bool() const {
    return std::holds_alternative<bool>(_data);
}

template <typename String>
inline bool basic_any<String>::is_double() const {
    return std::holds_alternative<long double>(_data);
}

template <typename String>
inline bool basic_any<String>::is_int() const {
    return std::holds_alternative<long long>(_data);
}

template <typename String>
inline bool basic_any<String>::is_string() const {
    return std::holds_alternative<string_type>(_data);
}

template <typename String>
inline bool basic_any<String>::is_number() const {
    return is_int() || is_double();
}

template <typename String>
inline typename basic_any<String>::array& basic_any<String>::_array() {
    if (auto* value = std::get_if<array>(&_data)) {
        return *value;
    }
    _throw_invalid_type();
}

template <typename String>
inline const typename basic_any<String>::array&
basic_any<String>::_array() const {
    if (const auto* value = std::get_if<array>(&_data)) {
        return *value;
    }
    _throw_invalid_type();
}

template <typename String>
inline typename basic_any<String>::object& basic_any<String>::_object() {
    if (auto* value = std::get_if<object>(&_data)) {
        return *value;
    }
    _throw_invalid_type();
}

template <typename String>
inline const typename basic_any<String>::object&
basic_any<String>::_object() const {
    if (const auto* value = std::get_if<object>(&_data)) {
        return *value;
    }
    _throw_invalid_type();
}

template <typename String>
String basic_any<String>::string_value() const {
    return std::visit(
        [](const auto& value) -> string_type {
            using T = std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<T, std::nullptr_t> ||
                          std::is_same_v<T, array> ||
                          std::is_same_v<T, object>) {
                return string_type{};
            } else if constexpr (std::is_same_v<T, string_type>) {
                return value;
            } else {
                return to<string_type>(value);
            }
        },
        _data);
}

template <typename String>
long double basic_any<String>::double_value() const {
    return std::visit(
        [this](const auto& value) -> long double {
            using T = std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<T, std::nullptr_t>) {
                return 0.0;
            } else if constexpr (std::is_same_v<T, string_type>) {
                return to<long double>(value);
            } else if constexpr (std::is_same_v<T, bool> ||
                                 std::is_same_v<T, long long> ||
                                 std::is_same_v<T, long double>) {
                return static_cast<long double>(value);
            } else {
                _throw_invalid_type();
            }
        },
        _data);
}

template <typename String>
long long basic_any<String>::int_value() const {
    return std::visit(
        [this](const auto& value) -> long long {
            using T = std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<T, std::nullptr_t>) {
                return 0;
            } else if constexpr (std::is_same_v<T, string_type>) {
                return to<long long>(value);
            } else if constexpr (std::is_same_v<T, bool> ||
                                 std::is_same_v<T, long long>) {
                return static_cast<long long>(value);
            } else if constexpr (std::is_same_v<T, long double>) {
                return to<long long>(value);
            } else {
                _throw_invalid_type();
            }
        },
        _data);
}

template <typename String>
bool basic_any<String>::bool_value() const {
    return std::visit(
        [this](const auto& value) -> bool {
            using T = std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<T, std::nullptr_t>) {
                return false;
            } else if constexpr (std::is_same_v<T, bool>) {
                return value;
            } else if constexpr (std::is_same_v<T, long long> ||
                                 std::is_same_v<T, long double> ||
                                 std::is_same_v<T, string_type>) {
                return to<bool>(value);
            } else {
                _throw_invalid_type();
            }
        },
        _data);
}

template <typename String>
bool basic_any<String>::empty() const {
    return std::visit(
        [](const auto& value) -> bool {
            using T = std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<T, std::nullptr_t>) {
                return true;
            } else if constexpr (std::is_same_v<T, bool> ||
                                 std::is_same_v<T, long long> ||
                                 std::is_same_v<T, long double>) {
                return false;
            } else {
                return value.empty();
            }
        },
        _data);
}

template <typename String>
std::size_t basic_any<String>::size() const {
    return std::visit(
        [this](const auto& value) -> std::size_t {
            using T = std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<T, string_type> ||
                          std::is_same_v<T, array> ||
                          std::is_same_v<T, object>) {
                return value.size();
            } else {
                _throw_invalid_type();
            }
        },
        _data);
}

//
// array
//
template <typename String>
inline typename basic_any<String>::const_iterator
basic_any<String>::begin() const {
    return _array().begin();
}

template <typename String>
inline typename basic_any<String>::const_iterator
basic_any<String>::end() const {
    return _array().end();
}

template <typename String>
basic_any<String>& basic_any<String>::front() {
    return _array().front();
}

template <typename String>
const basic_any<String>& basic_any<String>::front() const {
    return _array().front();
}

template <typename String>
basic_any<String>& basic_any<String>::back() {
    return _array().back();
}

template <typename String>
const basic_any<String>& basic_any<String>::back() const {
    return _array().back();
}

template <typename String>
inline basic_any<String>& basic_any<String>::operator[](std::size_t i) {
    return _array()[i];
}

template <typename String>
inline const basic_any<String>&
basic_any<String>::operator[](std::size_t i) const {
    return _array()[i];
}

template <typename String>
void basic_any<String>::push_back(const basic_any<String>& value) {
    _array().push_back(value);
}

template <typename String>
void basic_any<String>::emplace_back(basic_any<String>&& value) {
    // vector::emplace_back returns a reference since C++17; keep this
    // void method from returning that reference.
    _array().emplace_back(std::move(value));
}

template <typename String>
void basic_any<String>::pop_back() {
    _array().pop_back();
}

template <typename String>
void basic_any<String>::resize(std::size_t n,
                               const basic_any<String>& defaultValue) {
    _array().resize(n, defaultValue);
}

template <typename String>
typename basic_any<String>::const_iterator
basic_any<String>::erase(const_iterator it) {
    return _array().erase(it);
}

template <typename String>
typename basic_any<String>::const_iterator
basic_any<String>::erase(const_iterator first, const_iterator last) {
    return _array().erase(first, last);
}

//
// object access
//
template <typename String>
basic_any<String>& basic_any<String>::operator[](const String& key) {
    return _object()[key];
}

template <typename String>
const basic_any<String>&
basic_any<String>::operator[](const String& key) const {
    const auto it = _object().find(key);
    if (it == _object().end()) {
        throw std::out_of_range(
            "basic_any<String>::operator[] key out of range");
    }
    return it->second;
}

template <typename String>
typename basic_any<String>::object::const_iterator
basic_any<String>::find(const String& key) const {
    auto it = _object().find(key);
    if (it == _object().end()) {
        return typename object::const_iterator{};
    }
    return it;
}

template <typename String>
std::size_t basic_any<String>::erase(const String& key) {
    return _object().erase(key);
}

template <typename String>
typename basic_any<String>::object::const_iterator
basic_any<String>::erase(typename object::const_iterator it) {
    return _object().erase(it);
}

template <typename String>
typename basic_any<String>::template object_range<
    typename basic_any<String>::object_key_iterator>
basic_any<String>::keys() const {
    return object_range<object_key_iterator>{&_object()};
}

template <typename String>
typename basic_any<String>::template object_range<
    typename basic_any<String>::object_value_iterator>
basic_any<String>::values() const {
    return object_range<object_value_iterator>{&_object()};
}

template <typename String>
typename basic_any<String>::template object_range<
    typename basic_any<String>::object_item_iterator>
basic_any<String>::items() const {
    return object_range<object_item_iterator>{&_object()};
}

//
// operators
//
template <typename String>
bool basic_any<String>::operator==(const basic_any<String>& right) const {
    return _data == right._data;
}

template <typename String>
inline bool
basic_any<String>::operator!=(const basic_any<String>& right) const {
    return !(*this == right);
}

template <typename String>
bool basic_any<String>::operator<(const basic_any<String>& right) const {
    if (type() != right.type()) {
        return type() < right.type();
    }

    // Compare values for ordered alternatives. Null and object are not ordered
    // relative to each other (historical behavior). Do not use variant's
    // operator< — nullptr_t and unordered_map are not less-than comparable.
    switch (type()) {
        case json_null:
            return false;
        case json_bool:
            return std::get<bool>(_data) < std::get<bool>(right._data);
        case json_integer:
            return std::get<long long>(_data) <
                   std::get<long long>(right._data);
        case json_real:
            return std::get<long double>(_data) <
                   std::get<long double>(right._data);
        case json_string:
            return std::get<string_type>(_data) <
                   std::get<string_type>(right._data);
        case json_array:
            return std::get<array>(_data) < std::get<array>(right._data);
        case json_object:
            return false;
    }
    NATIVE_UNREACHABLE();
}

template <typename String>
inline bool basic_any<String>::operator>(const basic_any<String>& right) const {
    return right < *this;
}

template <typename String>
inline bool
basic_any<String>::operator<=(const basic_any<String>& right) const {
    return !(right < *this);
}

template <typename String>
inline bool
basic_any<String>::operator>=(const basic_any<String>& right) const {
    return !(*this < right);
}

template <typename String>
[[noreturn]] void basic_any<String>::_throw_invalid_type() const {
    throw std::logic_error("invalid type");
}

template <typename String>
template <typename Writer>
void basic_any<String>::_dump(Writer& writer, bool sort_keys) const {
    std::visit(
        [&](const auto& value) {
            using T = std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<T, std::nullptr_t>) {
                writer.append(nullptr);
            } else if constexpr (std::is_same_v<T, bool> ||
                                 std::is_same_v<T, long long> ||
                                 std::is_same_v<T, long double> ||
                                 std::is_same_v<T, string_type>) {
                writer.append(value);
            } else if constexpr (std::is_same_v<T, array>) {
                writer.open_array();
                for (const auto& element : value) {
                    element._dump(writer, sort_keys);
                }
                writer.close_array();
            } else if constexpr (std::is_same_v<T, object>) {
                writer.open_object();
                if (sort_keys) {
                    std::vector<const typename object::value_type*> items;
                    items.reserve(value.size());
                    for (const auto& element : value) {
                        items.push_back(&element);
                    }

                    std::sort(items.begin(), items.end(),
                              [](const typename object::value_type* left,
                                 const typename object::value_type* right) {
                                  return left->first < right->first;
                              });
                    for (const auto& element : items) {
                        writer.key(element->first);
                        element->second._dump(writer, sort_keys);
                    }
                } else {
                    for (const auto& element : value) {
                        writer.key(element.first);
                        element.second._dump(writer, sort_keys);
                    }
                }
                writer.close_object();
            }
        },
        _data);
}

template <typename String>
void basic_any<String>::dump(std::ostream& ostr, bool sort_keys,
                             std::size_t indent) const {
    writer<std::ostream> writer{ostr, indent};
    _dump(writer, sort_keys);
}

template <typename String>
String basic_any<String>::dump(bool sort_keys, std::size_t indent) const {
    using stream_type = typename ::native::detail::stream_type<String>::type;
    stream_type ostr;
    writer<stream_type> writer{ostr, indent};
    _dump(writer, sort_keys);
    return ostr.str();
}

template <typename String>
void basic_any<String>::dump(std::string& str, bool sort_keys,
                             std::size_t indent) const {
    std::ostringstream ostr;
    writer<std::ostringstream> writer{ostr, indent};
    _dump(writer, sort_keys);
    str = ostr.str();
}

template <typename String>
struct basic_any<String>::handler {
public:
    using char_type = char;

    handler(basic_any<String>& self)
        : _root{self} {}

    template <typename T>
    void value(T&& value) {
        auto& target = _stack.empty() ? _root : _stack.back().second;

        switch (target.type()) {
            case json_null:
            case json_bool:
            case json_integer:
            case json_real:
            case json_string:
                target = value;
                break;
            case json_array:
                target.push_back(value);
                break;
            case json_object:
                target[_key] = value;
                break;
        }
    }

    void value(const char_type* val, std::size_t length) {
        value(string_type{val, length});
    }

    data_type start_array() {
        _stack.emplace_back(string_type{_key, _key_length},
                            basic_any{json_array});
        return type_unknown;
    }

    void end_array() {
        auto val = std::move(_stack.back());
        _stack.pop_back();
        _key = val.first.data();
        _key_length = val.first.size();
        value(std::move(val.second));
    }

    void start_object() {
        _stack.emplace_back(string_type{_key, _key_length},
                            basic_any{json_object});
    }

    void end_object() { end_array(); }

    data_type key(const char_type* key, std::size_t length) {
        _key = key;
        _key_length = length;
        return type_unknown;
    }

private:
    basic_any<String>& _root;
    std::vector<std::pair<string_type, basic_any<String>>> _stack;
    const char_type* _key = nullptr;
    std::size_t _key_length = 0;
};

template <typename any_type, typename IStream>
any_type parse_stream(IStream& istr) {
    any_type result;
    typename any_type::handler handler{result};
    parser{}.parse_stream(istr, handler);
    return result;
}

template <typename any_type>
any_type parse(const typename any_type::string_type& str) {
    any_type result;
    typename any_type::handler handler{result};
    parser{}.parse(str, handler);
    return result;
}

template <typename any_type, typename Ch>
any_type parse(const Ch* str, std::size_t length) {
    any_type result;
    typename any_type::handler handler{result};
    parser{}.parse(str, length, handler);
    return result;
}

template <typename any_type, typename Ch, std::size_t Size>
any_type parse(const Ch (&str)[Size]) {
    any_type result;
    typename any_type::handler handler{result};
    parser{}.parse(str, Size, handler);
    return result;
}

template <typename any_type, typename Ch>
any_type parse(std::basic_string_view<Ch> str) {
    any_type result;
    typename any_type::handler handler{result};
    parser{}.parse(str.data(), str.size(), handler);
    return result;
}

} // namespace json
} // namespace native
