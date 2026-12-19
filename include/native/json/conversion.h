//
// Copyright (c) 2013 Mike Naquin. All rights reserved.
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

#include "native/config.h"

#include "native/string_base.h"

#include "native/json/input_streams.h"

#include "native/detail/implicit_cast.h"
#include "native/detail/integers.h"
#include "native/detail/number_parse.h"
#include "native/detail/real.h"

#include <string>
#include <type_traits>

namespace native {
namespace json {

// integer to integer
template <typename T, typename U>
std::enable_if_t<std::is_integral_v<U> && std::is_integral_v<T>, T>
to(U value) {
    // no range check
    return static_cast<T>(value);
}

// real to real
template <typename T, typename U>
std::enable_if_t<std::is_floating_point_v<U> && std::is_floating_point_v<T>, T>
to(U value) {
    // no range check
    return implicit_cast<T>(value);
}

// integer to real
template <typename T, typename U>
std::enable_if_t<std::is_integral_v<U> && std::is_floating_point_v<T>, T>
to(U value) {
    // no range check
    return implicit_cast<T>(value);
}

// real to integer
template <typename T, typename U>
std::enable_if_t<std::is_floating_point_v<U> && std::is_integral_v<T>, T>
to(U value) {
    // no range check
    return implicit_cast<T>(value);
}

// integer to string
template <typename T, typename U>
std::enable_if_t<is_string_class_v<T> && std::is_integral_v<U>, T> to(U value) {
    // TODO: optimize
    return std::to_string(value);
}

// real to string
template <typename T, typename U>
std::enable_if_t<is_string_class_v<T> && std::is_floating_point_v<U>, T>
to(U value) {
    // TODO: optimize
    return std::to_string(value);
}

// bool to string
template <typename T>
std::enable_if_t<is_string_class_v<T>, T> to(bool value) {
    return value ? "true" : "false";
}

// string to string
template <typename T, typename U>
const std::enable_if_t<is_string_class_v<T> && is_string_class_v<U>, T>&
to(const U& value) {
    return value;
}

// char array to string
template <typename T>
std::enable_if_t<is_string_class_v<T>, T> to(const char* value) {
    return value;
}

// string to bool
template <typename T, typename U>
std::enable_if_t<std::is_same_v<T, bool> && is_string_class_v<U>, T>
to(const U& value) {
    if (value.empty()) {
        return false;
    } else {
        return value[0] == 't'; // lazy
    }
}

// string to integer
template <typename T, typename U>
std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<T, bool> &&
                     is_string_class_v<U>,
                 T>
to(const U& value) {
    ::native::detail::number_parse<T> p;
    auto stream = make_parser_range_iterator(value.begin(), value.end());
    p.to_buffer(stream);
    return ::native::detail::string_to_integer<T>(p);
}

// string to real
template <typename T, typename U>
std::enable_if_t<std::is_floating_point_v<T> && is_string_class_v<U>, T>
to(const U& value) {
    ::native::detail::number_parse<T> p;
    auto stream = make_parser_range_iterator(value.begin(), value.end());
    p.to_buffer(stream);
    return ::native::detail::string_to_real<T>(p);
}

namespace detail {
template <typename T>
std::enable_if_t<is_string_class_v<T>, T> append_to() {
    return T{};
}

template <typename T, typename U>
std::enable_if_t<is_string_class_v<T>, T> append_to(U&& value) {
    return to<T>(value);
}

template <typename T, typename U, typename... Args>
std::enable_if_t<is_string_class_v<T>, T> append_to(U&& value, Args&&... args) {
    return to<T>(value) + append_to<T>(std::forward<Args>(args)...);
}
} // namespace detail

template <typename T, typename U, typename... Args>
std::enable_if_t<is_string_class_v<T>, T> to(U&& value, Args&&... args) {
    return detail::append_to<T>(std::forward<U>(value),
                                std::forward<Args>(args)...);
}

} // namespace json
} // namespace native
