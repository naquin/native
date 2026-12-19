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

#include <iosfwd>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>

namespace native {

template <typename Ch>
struct basic_string_core;

template <typename Ch>
class basic_istring;

template <typename Ch>
class basic_string_slice;

template <typename Ch>
class basic_string_builder;

class string_base;

template <class T>
struct is_string_class {
    static constexpr bool value =
        std::is_base_of_v<string_base, T> || std::is_same_v<T, std::string> ||
        std::is_same_v<T, std::u16string> ||
        std::is_same_v<T, std::u32string> || std::is_same_v<T, std::wstring> ||
        std::is_same_v<T, std::string_view> ||
        std::is_same_v<T, std::u16string_view> ||
        std::is_same_v<T, std::u32string_view> ||
        std::is_same_v<T, std::wstring_view>;
};

template <class T>
inline constexpr bool is_string_class_v = is_string_class<T>::value;

class string_base {
public:
    void throw_out_of_range() const;
};

inline void string_base::throw_out_of_range() const {
    throw std::out_of_range("native::string_base");
}

} // namespace native
