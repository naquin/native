//
// Copyright (c) 2026 Mike Naquin. All rights reserved.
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

#include "native/string_base.h"

#include <algorithm>
#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace native {
namespace detail {

// Default ASCII whitespace set used by strip / lstrip / rstrip.
template <typename Ch>
inline std::basic_string_view<Ch> ascii_whitespace_view() noexcept {
    static const Ch value[] = {static_cast<Ch>(' '),  static_cast<Ch>('\t'),
                               static_cast<Ch>('\n'), static_cast<Ch>('\r'),
                               static_cast<Ch>('\f'), static_cast<Ch>('\v')};
    return std::basic_string_view<Ch>(value, 6);
}
// Convert string-like values to basic_string_view<Ch> for join / replace.
template <typename Ch, typename T>
constexpr auto make_view(const T& s) noexcept
    -> std::enable_if_t<is_string_class_v<T>, std::basic_string_view<Ch>> {
    return std::basic_string_view<Ch>(s.data(), s.size());
}

template <typename Ch>
constexpr std::basic_string_view<Ch> make_view(const Ch* s) noexcept {
    return std::basic_string_view<Ch>(s);
}

template <typename Ch>
constexpr std::basic_string_view<Ch>
make_view(std::basic_string_view<Ch> s) noexcept {
    return s;
}

template <typename Traits>
inline bool starts_with_data(const typename Traits::char_type* data,
                             std::size_t size,
                             const typename Traits::char_type* prefix,
                             std::size_t n) noexcept {
    return n <= size && Traits::compare(data, prefix, n) == 0;
}

template <typename Traits>
inline bool ends_with_data(const typename Traits::char_type* data,
                           std::size_t size,
                           const typename Traits::char_type* suffix,
                           std::size_t n) noexcept {
    return n <= size && Traits::compare(data + (size - n), suffix, n) == 0;
}

template <typename Traits>
inline bool contains_data(const typename Traits::char_type* data,
                          std::size_t size,
                          const typename Traits::char_type* needle,
                          std::size_t n) noexcept {
    if (n == 0) {
        return true;
    }
    if (n > size) {
        return false;
    }
    const auto* end = data + size;
    const auto* r = std::search(data, end, needle, needle + n, Traits::eq);
    return r != end;
}

template <typename Traits>
inline bool contains_char(const typename Traits::char_type* data,
                          std::size_t size,
                          typename Traits::char_type c) noexcept {
    return Traits::find(data, size, c) != nullptr;
}

// Compute [first, last) bounds after stripping characters in `set`.
template <typename Traits>
inline void
strip_bounds(const typename Traits::char_type* data, std::size_t size,
             const typename Traits::char_type* set, std::size_t set_n,
             std::size_t& first, std::size_t& last) noexcept {
    first = 0;
    last = size;
    while (first < last && Traits::find(set, set_n, data[first]) != nullptr) {
        ++first;
    }
    while (last > first &&
           Traits::find(set, set_n, data[last - 1]) != nullptr) {
        --last;
    }
}

template <typename Traits>
inline void lstrip_bound(const typename Traits::char_type* data,
                         std::size_t size,
                         const typename Traits::char_type* set,
                         std::size_t set_n, std::size_t& first) noexcept {
    first = 0;
    while (first < size && Traits::find(set, set_n, data[first]) != nullptr) {
        ++first;
    }
}

template <typename Traits>
inline void rstrip_bound(const typename Traits::char_type* data,
                         std::size_t size,
                         const typename Traits::char_type* set,
                         std::size_t set_n, std::size_t& last) noexcept {
    last = size;
    while (last > 0 && Traits::find(set, set_n, data[last - 1]) != nullptr) {
        --last;
    }
}

// Split `self` by separator of length `sep_n`, locating matches with `find_at`
// (called as find_at(pos) -> index or npos). `maxsplit == npos` means
// unlimited; `maxsplit == 0` or empty separator yields a single element.
template <typename Slice, typename FindAt>
std::vector<Slice> split_with_maxsplit(const Slice& self, FindAt find_at,
                                       typename Slice::size_type sep_n,
                                       typename Slice::size_type maxsplit) {
    using size_type = typename Slice::size_type;
    std::vector<Slice> result;
    if (sep_n == 0 || maxsplit == 0) {
        result.push_back(self);
        return result;
    }

    size_type start = 0;
    size_type splits = 0;
    for (;;) {
        if (splits >= maxsplit) {
            result.push_back(Slice(self, start, self.size() - start));
            break;
        }
        const size_type end = find_at(start);
        if (end == Slice::npos) {
            result.push_back(Slice(self, start, self.size() - start));
            break;
        }
        result.push_back(Slice(self, start, end - start));
        start = end + sep_n;
        ++splits;
    }
    return result;
}

// Replace occurrences of `old_str` with `new_str`, at most `max_count` times
// (npos = unlimited). Empty `old_str` inserts `new_str` between characters
// (Python-compatible). Non-overlapping, left-to-right.
template <typename Ch>
std::basic_string<Ch>
replace_to_std(std::basic_string_view<Ch> self,
               std::basic_string_view<Ch> old_str,
               std::basic_string_view<Ch> new_str,
               typename std::basic_string<Ch>::size_type max_count) {
    using size_type = typename std::basic_string<Ch>::size_type;
    constexpr size_type npos = std::basic_string_view<Ch>::npos;

    std::basic_string<Ch> out;
    if (max_count == 0) {
        out.assign(self.data(), self.size());
        return out;
    }

    if (old_str.empty()) {
        // Insert new_str at the start, after each character, and at the end,
        // limited by max_count insertions.
        size_type remaining = max_count;
        out.reserve(self.size() + (remaining == npos
                                       ? (self.size() + 1) * new_str.size()
                                       : remaining * new_str.size()));
        if (remaining > 0) {
            out.append(new_str.data(), new_str.size());
            --remaining;
        }
        for (size_type i = 0; i < self.size(); ++i) {
            out.push_back(self[i]);
            if (remaining > 0) {
                out.append(new_str.data(), new_str.size());
                --remaining;
            }
        }
        return out;
    }

    size_type pos = 0;
    size_type replaced = 0;
    out.reserve(self.size());
    while (replaced < max_count) {
        const size_type found = self.find(old_str, pos);
        if (found == npos) {
            break;
        }
        out.append(self.data() + pos, found - pos);
        out.append(new_str.data(), new_str.size());
        pos = found + old_str.size();
        ++replaced;
    }
    out.append(self.data() + pos, self.size() - pos);
    return out;
}

template <typename Ch, typename Range>
std::basic_string<Ch> join_to_std(std::basic_string_view<Ch> sep,
                                  const Range& range) {
    std::basic_string<Ch> out;
    auto it = std::begin(range);
    const auto end = std::end(range);
    if (it == end) {
        return out;
    }

    {
        const auto first = make_view<Ch>(*it);
        out.append(first.data(), first.size());
        ++it;
    }
    for (; it != end; ++it) {
        out.append(sep.data(), sep.size());
        const auto part = make_view<Ch>(*it);
        out.append(part.data(), part.size());
    }
    return out;
}

// Locale-independent ASCII case mapping for string transforms.
// Only Basic Latin A-Z / a-z are remapped; all other code units (including
// UTF-8 lead/continuation bytes) are preserved unchanged. Never uses
// <cctype> (avoids UB on signed char / non-ASCII bytes).
enum class ascii_case { lower, upper };

template <typename Ch>
constexpr Ch ascii_case_map(Ch c, ascii_case which) noexcept {
    using U = std::make_unsigned_t<Ch>;
    const U u = static_cast<U>(c);
    if (which == ascii_case::lower) {
        if (u >= static_cast<U>('A') && u <= static_cast<U>('Z')) {
            return static_cast<Ch>(u +
                                   (static_cast<U>('a') - static_cast<U>('A')));
        }
    } else {
        if (u >= static_cast<U>('a') && u <= static_cast<U>('z')) {
            return static_cast<Ch>(u -
                                   (static_cast<U>('a') - static_cast<U>('A')));
        }
    }
    return c;
}

template <typename Ch>
inline bool ascii_case_needs_change(std::basic_string_view<Ch> s,
                                    ascii_case which) noexcept {
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (ascii_case_map(s[i], which) != s[i]) {
            return true;
        }
    }
    return false;
}

template <typename Ch>
inline std::basic_string<Ch> ascii_case_convert(std::basic_string_view<Ch> s,
                                                ascii_case which) {
    std::basic_string<Ch> out(s.size(), Ch{});
    for (std::size_t i = 0; i < s.size(); ++i) {
        out[i] = ascii_case_map(s[i], which);
    }
    return out;
}

} // namespace detail
} // namespace native
