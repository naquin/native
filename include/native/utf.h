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
#include "native/detail/ascii_case.h"

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <stdexcept>
#include <string_view>
#include <type_traits>

#if defined(__cpp_lib_ranges) && __cpp_lib_ranges >= 201911L
#include <ranges>
#endif

namespace native {

// ---------------------------------------------------------------------------
// Locale-independent ASCII case helpers
// ---------------------------------------------------------------------------
//
// Scope: Basic Latin A-Z / a-z only. Bytes with the high bit set (UTF-8 lead
// and continuation units) and all non-ASCII wide code units are left unchanged,
// so valid multi-byte UTF-8 sequences are never corrupted.
//
// This is NOT a Unicode case fold / titlecase / locale-aware mapping — there
// are no ICU tables and no special cases (e.g. Turkish İ, German ß, Greek Σ).
// Use these for ASCII identifiers, protocols, and mixed UTF-8 text where only
// the ASCII subset should change case.
//
// Implementation is the shared detail::ascii_case_map helper (also used by
// istring / string_slice to_lower / to_upper). Cast through make_unsigned_t
// so signed char values outside 0..127 are never treated with <cctype>-style
// classifiers (those are UB on negative char).
template <typename Ch>
[[nodiscard]] constexpr Ch ascii_to_lower(Ch c) noexcept {
    return detail::ascii_case_map(c, detail::ascii_case::lower);
}

template <typename Ch>
[[nodiscard]] constexpr Ch ascii_to_upper(Ch c) noexcept {
    return detail::ascii_case_map(c, detail::ascii_case::upper);
}

// ---------------------------------------------------------------------------
// Bounded UTF-8 decode (replacement character on error)
// ---------------------------------------------------------------------------

struct utf8_decode_result {
    char32_t codepoint;
    std::size_t size; // bytes consumed; always >= 1 for a non-empty range
};

// Decode one UTF-8 codepoint from [first, last). Never reads past last.
// Ill-formed sequences yield U+FFFD. Truncated / bad-continuation cases
// advance by one byte; well-shaped but invalid codepoints (overlong lead
// constraints, surrogates, > U+10FFFF) consume the full subsequence so
// iteration always terminates without reading past last.
[[nodiscard]] inline utf8_decode_result
utf8_decode_next(const char* first, const char* last) noexcept {
    const auto avail = static_cast<std::size_t>(last - first);
    if (avail == 0) {
        return {0, 0};
    }

    const auto b0 = static_cast<unsigned char>(first[0]);
    if (b0 <= 0x7Fu) {
        return {static_cast<char32_t>(b0), 1};
    }

    const auto is_cont = [](unsigned char b) noexcept {
        return (b & 0xC0u) == 0x80u;
    };

    // Lone continuation, overlong lead C0-C1, or lead past F4.
    if (b0 < 0xC2u || b0 > 0xF4u) {
        return {0xFFFDu, 1};
    }

    if (b0 <= 0xDFu) {
        if (avail < 2 || !is_cont(static_cast<unsigned char>(first[1]))) {
            return {0xFFFDu, 1};
        }
        const char32_t cp =
            (static_cast<char32_t>(b0 & 0x1Fu) << 6) |
            static_cast<char32_t>(static_cast<unsigned char>(first[1]) & 0x3Fu);
        return {cp, 2};
    }

    if (b0 <= 0xEFu) {
        if (avail < 3 || !is_cont(static_cast<unsigned char>(first[1])) ||
            !is_cont(static_cast<unsigned char>(first[2]))) {
            return {0xFFFDu, 1};
        }
        const auto b1 = static_cast<unsigned char>(first[1]);
        // Well-formed byte shape but overlong (E0) or surrogate (ED): one
        // U+FFFD consuming the full 3-byte subsequence.
        if ((b0 == 0xE0u && b1 < 0xA0u) || (b0 == 0xEDu && b1 > 0x9Fu)) {
            return {0xFFFDu, 3};
        }
        const char32_t cp =
            (static_cast<char32_t>(b0 & 0x0Fu) << 12) |
            (static_cast<char32_t>(b1 & 0x3Fu) << 6) |
            static_cast<char32_t>(static_cast<unsigned char>(first[2]) & 0x3Fu);
        return {cp, 3};
    }

    // 4-byte: F0-F4
    if (avail < 4 || !is_cont(static_cast<unsigned char>(first[1])) ||
        !is_cont(static_cast<unsigned char>(first[2])) ||
        !is_cont(static_cast<unsigned char>(first[3]))) {
        return {0xFFFDu, 1};
    }
    const auto b1 = static_cast<unsigned char>(first[1]);
    // Overlong (F0) or above U+10FFFF (F4): one U+FFFD for the 4-byte shape.
    if ((b0 == 0xF0u && b1 < 0x90u) || (b0 == 0xF4u && b1 > 0x8Fu)) {
        return {0xFFFDu, 4};
    }
    const char32_t cp =
        (static_cast<char32_t>(b0 & 0x07u) << 18) |
        (static_cast<char32_t>(b1 & 0x3Fu) << 12) |
        (static_cast<char32_t>(static_cast<unsigned char>(first[2]) & 0x3Fu)
         << 6) |
        static_cast<char32_t>(static_cast<unsigned char>(first[3]) & 0x3Fu);
    return {cp, 4};
}

// ---------------------------------------------------------------------------
// Zero-allocation UTF-8 codepoint view (C++17 range-for + C++20 ranges)
// ---------------------------------------------------------------------------
//
// Iterates decoded char32_t codepoints over any UTF-8 byte sequence, including
// non-NUL-terminated std::string_view sub-slices. The view is non-owning
// (borrowed): the underlying bytes must outlive iteration.
//
class utf8_codepoint_view
#if defined(__cpp_lib_ranges) && __cpp_lib_ranges >= 201911L
    : public std::ranges::view_interface<utf8_codepoint_view>
#endif
{
public:
    class iterator {
    public:
#if defined(__cpp_lib_ranges) && __cpp_lib_ranges >= 201911L
        // C++20 concepts: multipass + cached codepoint → forward_range.
        using iterator_concept = std::forward_iterator_tag;
#endif
        // C++17 legacy traits: operator*() returns a prvalue, so this is an
        // input iterator under the classic requirements (forward requires a
        // real reference). Prefer iterator_concept under C++20+.
        using iterator_category = std::input_iterator_tag;
        using value_type = char32_t;
        using difference_type = std::ptrdiff_t;
        using pointer = const char32_t*;
        using reference = char32_t;

        iterator() noexcept = default;

        reference operator*() const noexcept { return codepoint_; }
        pointer operator->() const noexcept { return &codepoint_; }

        iterator& operator++() noexcept {
            pos_ += size_;
            decode();
            return *this;
        }

        iterator operator++(int) noexcept {
            iterator tmp = *this;
            ++(*this);
            return tmp;
        }

        friend bool operator==(const iterator& a, const iterator& b) noexcept {
            return a.pos_ == b.pos_;
        }

        friend bool operator!=(const iterator& a, const iterator& b) noexcept {
            return !(a == b);
        }

    private:
        friend class utf8_codepoint_view;

        iterator(const char* pos, const char* end) noexcept
            : pos_(pos)
            , end_(end) {
            decode();
        }

        void decode() noexcept {
            if (pos_ >= end_) {
                pos_ = end_;
                codepoint_ = 0;
                size_ = 0;
                return;
            }
            const utf8_decode_result r = utf8_decode_next(pos_, end_);
            codepoint_ = r.codepoint;
            size_ = r.size;
        }

        const char* pos_ = nullptr;
        const char* end_ = nullptr;
        char32_t codepoint_ = 0;
        std::size_t size_ = 0;
    };

    using const_iterator = iterator;

    constexpr utf8_codepoint_view() noexcept = default;

    constexpr explicit utf8_codepoint_view(std::string_view bytes) noexcept
        : data_(bytes) {}

    [[nodiscard]] iterator begin() const noexcept {
        return iterator(data_.data(), data_.data() + data_.size());
    }

    [[nodiscard]] iterator end() const noexcept {
        const char* e = data_.data() + data_.size();
        return iterator(e, e);
    }

    [[nodiscard]] constexpr bool empty() const noexcept {
        return data_.empty();
    }

    [[nodiscard]] constexpr std::string_view data() const noexcept {
        return data_;
    }

private:
    std::string_view data_{};
};

[[nodiscard]] inline utf8_codepoint_view
utf8_codepoints(std::string_view bytes) noexcept {
    return utf8_codepoint_view(bytes);
}

// UTF-8 encoding
// http://en.wikipedia.org/wiki/UTF-8
// http://tools.ietf.org/html/rfc3629
//
// Bits
//    First     Last       Byte 1   Byte 2   Byte 3   Byte 4   Byte 5   Byte 6
// 7  U+0000    U+007F     0xxxxxxx
// 11 U+0080    U+07FF     110xxxxx 10xxxxxx
// 16 U+0800    U+FFFF     1110xxxx 10xxxxxx 10xxxxxx
// 21 U+10000   U+1FFFFF   11110xxx 10xxxxxx 10xxxxxx 10xxxxxx
// 26 U+200000  U+3FFFFFF  111110xx 10xxxxxx 10xxxxxx 10xxxxxx 10xxxxxx
// 31 U+4000000 U+7FFFFFFF 1111110x 10xxxxxx 10xxxxxx 10xxxxxx 10xxxxxx 10xxxxxx
struct utf8 {
    using char_type = char;

    template <typename OStream>
    static void encode(OStream& ostr, char32_t codepoint) {
        static_assert(sizeof(typename OStream::char_type) == 1, "");

        if (codepoint <= 0x7f) {
            ostr.put(codepoint & 0xff);
        } else if (codepoint <= 0x7ff) {
            ostr.put(0xc0 | ((codepoint >> 6) & 0xff));
            ostr.put(0x80 | ((codepoint & 0x3f)));
        } else if (codepoint <= 0xffff) {
            ostr.put(0xe0 | ((codepoint >> 12) & 0xff));
            ostr.put(0x80 | ((codepoint >> 6) & 0x3f));
            ostr.put(0x80 | (codepoint & 0x3f));
        } else if (codepoint <= 0x10ffff) {
            ostr.put(0xf0 | ((codepoint >> 18) & 0xff));
            ostr.put(0x80 | ((codepoint >> 12) & 0x3f));
            ostr.put(0x80 | ((codepoint >> 6) & 0x3f));
            ostr.put(0x80 | (codepoint & 0x3f));
        } else {
            throw std::runtime_error("invalid utf-8 codepoint");
        }
    }

    template <typename IStream>
    static char32_t decode(IStream& istr) {
        static_assert(sizeof(typename IStream::char_type) == 1, "");

        static const std::uint32_t byte_1_map[] = {
            //      0, 1, 2, 3, 4, 5, 6, 7, 8, 9, a, b, c, d, e, f
            /* 0 */ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
            /* 1 */ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
            /* 2 */ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
            /* 3 */ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
            /* 4 */ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
            /* 5 */ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
            /* 6 */ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
            /* 7 */ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
            /* 8 */ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            /* 9 */ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            /* a */ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            /* b */ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            /* c */ 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
            /* d */ 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
            /* e */ 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
            /* f */ 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6,
        };

        static const std::uint8_t byte_1_mask[] = {
            0,    // invalid
            0xff, // 1
            0x3f, // 2
            0x1f, // 3
            0x0f, // 4
            0x07, // 5
            0x03, // 6
        };

        const auto first_byte = static_cast<std::uint8_t>(istr.get());
        const auto num_bytes = byte_1_map[first_byte];

        const auto read_byte = [](IStream& istr) {
            const auto ch = static_cast<std::uint8_t>(istr.get());
            if ((ch & 0xc0) != 0x80) {
                throw std::runtime_error("invalid utf-8 sequence");
            }
            return ch;
        };

        char32_t codepoint = first_byte & byte_1_mask[num_bytes];
        switch (num_bytes) {
            case 6:
                codepoint = (codepoint << 6) | (read_byte(istr) & 0x3fu);
                [[fallthrough]];
            case 5:
                codepoint = (codepoint << 6) | (read_byte(istr) & 0x3fu);
                [[fallthrough]];
            case 4:
                codepoint = (codepoint << 6) | (read_byte(istr) & 0x3fu);
                [[fallthrough]];
            case 3:
                codepoint = (codepoint << 6) | (read_byte(istr) & 0x3fu);
                [[fallthrough]];
            case 2:
                codepoint = (codepoint << 6) | (read_byte(istr) & 0x3fu);
                [[fallthrough]];
            case 1:
                return codepoint;
            default:
                throw std::runtime_error("invalid utf-8 sequence");
        }
    }
};

// UTF-16 encoding
// http://en.wikipedia.org/wiki/UTF-16
// http://tools.ietf.org/html/rfc2781
struct utf16 {
    using char_type = char16_t;

    static_assert(sizeof(char_type) >= 2,
                  "UTF-16 needs at least 2 byte character");

    template <typename OStream>
    static void encode(OStream& ostr, char32_t codepoint) {
        if (codepoint < 0x10000) {
            if (codepoint >= 0xd800 && codepoint <= 0xdfff) {
                throw std::runtime_error("invalid utf-16 codepoint");
            }
            ostr.put(static_cast<char_type>(codepoint));
        } else if (codepoint <= 0x10ffff) {
            ostr.put(static_cast<char_type>((codepoint >> 10) + 0xd7c0));
            ostr.put((codepoint & 0x3ff) + 0xdc00);
        } else {
            throw std::runtime_error("invalid utf-16 codepoint");
        }
    }

    template <typename IStream>
    static char32_t decode(IStream& istr) {
        static_assert(sizeof(typename IStream::char_type) == 2, "");
        const char_type first_code_unit = istr.get();
        if (first_code_unit < 0xd800 || first_code_unit > 0xdfff) {
            return first_code_unit;
        } else if (first_code_unit <= 0xdbff) {
            const char_type second_code_unit = istr.get();
            if (second_code_unit < 0xdc00 || second_code_unit > 0xdfff) {
                throw std::runtime_error("invalid utf-16 sequence");
            }
            return (first_code_unit << 10) + second_code_unit - 0x35fdc00;
        } else {
            throw std::runtime_error("invalid utf-16 sequence");
        }
    }
};

// UTF-32 encoding.
struct utf32 {
    using char_type = char32_t;

    template <typename OStream>
    static void encode(OStream& ostr, char32_t codepoint) {
        if (codepoint > 0x10ffff) {
            throw std::runtime_error("invalid utf-32 sequence");
        }
        ostr.put(codepoint);
    }

    template <typename IStream>
    static char32_t decode(IStream& istr) {
        static_assert(sizeof(typename IStream::char_type) == 4, "");
        char_type ch = istr.get();
        if (ch > 0x10ffff) {
            throw std::runtime_error("invalid utf-32 sequence");
        }

        return ch;
    }
};

// deduce encoding type...
template <typename T>
struct encoding;

template <>
struct encoding<char> {
    using type = utf8;
};

template <>
struct encoding<char16_t> {
    using type = utf16;
};

template <>
struct encoding<char32_t> {
    using type = utf32;
};

} // namespace native

#if defined(__cpp_lib_ranges) && __cpp_lib_ranges >= 201911L
template <>
inline constexpr bool
    std::ranges::enable_borrowed_range<native::utf8_codepoint_view> = true;
#endif
