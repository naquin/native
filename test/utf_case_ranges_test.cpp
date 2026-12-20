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

#include "test.h"

#include "native/istring.h"
#include "native/string_slice.h"
#include "native/utf.h"

#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#if defined(__cpp_lib_ranges) && __cpp_lib_ranges >= 201911L
#include <algorithm>
#include <ranges>
#endif

using namespace native;

namespace {

istring heap_string() {
    return istring(
        "The Quick Brown Fox Jumps Over The Lazy Dog And Keeps Going");
}

string_slice non_nul_slice() {
    static const char buf[] = {'x', 'x', 'H', 'e', 'L', 'L', 'o', 'y', 'y'};
    return string_slice(buf + 2, 5); // "HeLLo" without trailing NUL
}

std::vector<char32_t> collect_codepoints(std::string_view s) {
    std::vector<char32_t> out;
    for (char32_t cp : utf8_codepoints(s)) {
        out.push_back(cp);
    }
    return out;
}

} // namespace

// -----------------------------------------------------------------------------
// ASCII case helpers
// -----------------------------------------------------------------------------

TEST(utf_ascii_case, char_helpers_preserve_non_ascii) {
    EXPECT_EQ(ascii_to_lower('A'), 'a');
    EXPECT_EQ(ascii_to_lower('Z'), 'z');
    EXPECT_EQ(ascii_to_lower('a'), 'a');
    EXPECT_EQ(ascii_to_lower('0'), '0');
    EXPECT_EQ(ascii_to_lower(' '), ' ');
    EXPECT_EQ(ascii_to_upper('a'), 'A');
    EXPECT_EQ(ascii_to_upper('z'), 'Z');
    EXPECT_EQ(ascii_to_upper('A'), 'A');

    // High bytes (signed char / UTF-8) must be unchanged — never <cctype> UB.
    EXPECT_EQ(ascii_to_lower(static_cast<char>(0xC3)), static_cast<char>(0xC3));
    EXPECT_EQ(ascii_to_upper(static_cast<char>(0xA9)), static_cast<char>(0xA9));
    EXPECT_EQ(ascii_to_lower(static_cast<char>(0xFF)), static_cast<char>(0xFF));
}

// -----------------------------------------------------------------------------
// to_lower / to_upper
// -----------------------------------------------------------------------------

TEST(utf_case, empty_and_identity) {
    EXPECT_EQ(istring().to_lower(), "");
    EXPECT_EQ(istring().to_upper(), "");
    EXPECT_EQ(istring("already").to_lower(), "already");
    EXPECT_EQ(istring("ALREADY").to_upper(), "ALREADY");

    // Fast path on heap istring: return *this shares the dynamic buffer (no
    // reallocation). SSO copies keep distinct inline buffers by design.
    const istring heap_lower = heap_string().to_lower();
    const istring heap_upper = heap_string().to_upper();
    EXPECT_EQ(heap_lower.to_lower().data(), heap_lower.data());
    EXPECT_EQ(heap_upper.to_upper().data(), heap_upper.data());
}

TEST(utf_case, mixed_ascii_digits_punctuation) {
    EXPECT_EQ(istring("AbC-123_XyZ!").to_lower(), "abc-123_xyz!");
    EXPECT_EQ(istring("AbC-123_XyZ!").to_upper(), "ABC-123_XYZ!");
    EXPECT_EQ(to_lower(std::string_view("MiXeD")), "mixed");
    EXPECT_EQ(to_upper(std::string_view("MiXeD")), "MIXED");
}

TEST(utf_case, utf8_bytes_preserved) {
    // "Café" — é is C3 A9; ASCII letters fold, UTF-8 bytes untouched.
    const istring cafe("Caf\xC3\xA9");
    EXPECT_EQ(cafe.to_lower(), "caf\xC3\xA9");
    EXPECT_EQ(cafe.to_upper(), "CAF\xC3\xA9");

    // Greek "ΑΒΓ" (UTF-8) mixed with ASCII — only ASCII changes.
    const istring mixed("Hello \xCE\x91\xCE\x92\xCE\x93 World");
    EXPECT_EQ(mixed.to_lower(), "hello \xCE\x91\xCE\x92\xCE\x93 world");
    EXPECT_EQ(mixed.to_upper(), "HELLO \xCE\x91\xCE\x92\xCE\x93 WORLD");

    // Emoji + CJK preserved.
    const istring emoji("ABC \xF0\x9F\x98\x80 \xE6\x97\xA5");
    EXPECT_EQ(emoji.to_lower(), "abc \xF0\x9F\x98\x80 \xE6\x97\xA5");
}

TEST(utf_case, sso_heap_and_slice) {
    const istring sso("AbCd");
    EXPECT_EQ(sso.to_lower(), "abcd");
    EXPECT_EQ(sso.to_upper(), "ABCD");

    const istring heap = heap_string();
    EXPECT_EQ(heap.to_lower(),
              "the quick brown fox jumps over the lazy dog and keeps going");
    EXPECT_NE(heap.to_upper().data(), heap.data());
    EXPECT_EQ(heap.to_upper(),
              "THE QUICK BROWN FOX JUMPS OVER THE LAZY DOG AND KEEPS GOING");

    const string_slice slice = non_nul_slice();
    EXPECT_EQ(slice, "HeLLo");
    EXPECT_EQ(slice.to_lower(), "hello");
    EXPECT_EQ(slice.to_upper(), "HELLO");
    EXPECT_EQ(to_lower(slice), "hello");
    EXPECT_EQ(to_upper(slice), "HELLO");
}

TEST(utf_case, free_helpers_match_members) {
    const istring s("TeSt");
    EXPECT_EQ(to_lower(s), s.to_lower());
    EXPECT_EQ(to_upper(s), s.to_upper());
    EXPECT_EQ(to_lower(s.view()), s.to_lower());
}

// -----------------------------------------------------------------------------
// utf8_codepoints view
// -----------------------------------------------------------------------------

TEST(utf8_codepoints_view, iterator_traits_and_concepts) {
    using It = utf8_codepoint_view::iterator;
    using Traits = std::iterator_traits<It>;

    // Legacy C++17 category: prvalue operator* → input_iterator_tag.
    static_assert(
        std::is_same_v<Traits::iterator_category, std::input_iterator_tag>);
    static_assert(std::is_same_v<Traits::value_type, char32_t>);
    static_assert(std::is_same_v<Traits::reference, char32_t>);
    static_assert(std::is_same_v<Traits::difference_type, std::ptrdiff_t>);

#if defined(__cpp_lib_ranges) && __cpp_lib_ranges >= 201911L
    static_assert(
        std::is_same_v<It::iterator_concept, std::forward_iterator_tag>);
    static_assert(std::ranges::forward_range<utf8_codepoint_view>);
    static_assert(std::forward_iterator<It>);
#endif
}

TEST(utf8_codepoints_view, empty_and_ascii) {
    EXPECT_TRUE(utf8_codepoints("").empty());
    EXPECT_EQ(collect_codepoints(""), std::vector<char32_t>{});

    EXPECT_EQ(collect_codepoints("abc"),
              (std::vector<char32_t>{'a', 'b', 'c'}));

    // Range-based for (C++17, no <ranges> required).
    std::string rebuilt;
    for (char32_t cp : utf8_codepoints(std::string_view("Hi"))) {
        rebuilt.push_back(static_cast<char>(cp));
    }
    EXPECT_EQ(rebuilt, "Hi");
}

TEST(utf8_codepoints_view, multibyte_scripts_and_emoji) {
    // Latin-1 supplement: U+00E9 é
    EXPECT_EQ(collect_codepoints("\xC3\xA9"), (std::vector<char32_t>{0xE9}));

    // Greek: Α Β Γ
    EXPECT_EQ(collect_codepoints("\xCE\x91\xCE\x92\xCE\x93"),
              (std::vector<char32_t>{0x391, 0x392, 0x393}));

    // CJK: 日 (U+65E5)
    EXPECT_EQ(collect_codepoints("\xE6\x97\xA5"),
              (std::vector<char32_t>{0x65E5}));

    // Emoji: 😀 (U+1F600)
    EXPECT_EQ(collect_codepoints("\xF0\x9F\x98\x80"),
              (std::vector<char32_t>{0x1F600}));

    // Mixed
    EXPECT_EQ(collect_codepoints("a\xC3\xA9\xF0\x9F\x98\x80"),
              (std::vector<char32_t>{'a', 0xE9, 0x1F600}));
}

TEST(utf8_codepoints_view, non_nul_subslice_and_string_types) {
    const char buf[] = {'x', 'x', '\xC3', '\xA9', 'y', 'y'};
    const std::string_view mid(buf + 2, 2); // "é"
    EXPECT_EQ(collect_codepoints(mid), (std::vector<char32_t>{0xE9}));

    const istring s("a\xE6\x97\xA5");
    EXPECT_EQ(collect_codepoints(s.view()),
              (std::vector<char32_t>{'a', 0x65E5}));
    // Implicit conversion from istring / string_slice via string_view.
    EXPECT_EQ(collect_codepoints(s), (std::vector<char32_t>{'a', 0x65E5}));
    EXPECT_EQ(collect_codepoints(string_slice(s)),
              (std::vector<char32_t>{'a', 0x65E5}));
}

TEST(utf8_codepoints_view, malformed_overlong_truncated) {
    // Lone continuation byte.
    EXPECT_EQ(collect_codepoints("\x80"), (std::vector<char32_t>{0xFFFD}));

    // Invalid lead / overlong C0 80 for U+0000.
    EXPECT_EQ(collect_codepoints("\xC0\x80"),
              (std::vector<char32_t>{0xFFFD, 0xFFFD}));

    // Truncated 2-byte sequence: lead only.
    EXPECT_EQ(collect_codepoints("\xC3"), (std::vector<char32_t>{0xFFFD}));

    // Truncated 3-byte / 4-byte.
    EXPECT_EQ(collect_codepoints("\xE6\x97"),
              (std::vector<char32_t>{0xFFFD, 0xFFFD}));
    EXPECT_EQ(collect_codepoints("\xF0\x9F\x98"),
              (std::vector<char32_t>{0xFFFD, 0xFFFD, 0xFFFD}));

    // Surrogate half encoded as UTF-8 (ED A0 80 = U+D800) → replacement.
    EXPECT_EQ(collect_codepoints("\xED\xA0\x80"),
              (std::vector<char32_t>{0xFFFD}));

    // Overlong 2-byte for ASCII 'A' (C1 81) — C1 rejected as lead.
    EXPECT_EQ(collect_codepoints("\xC1\x81"),
              (std::vector<char32_t>{0xFFFD, 0xFFFD}));

    // Code unit past U+10FFFF (F4 90 80 80).
    EXPECT_EQ(collect_codepoints("\xF4\x90\x80\x80"),
              (std::vector<char32_t>{0xFFFD}));

    // Mixed valid + invalid still terminates.
    EXPECT_EQ(collect_codepoints("A\x80"
                                 "B"),
              (std::vector<char32_t>{'A', 0xFFFD, 'B'}));
}

#if defined(__cpp_lib_ranges) && __cpp_lib_ranges >= 201911L

TEST(utf8_codepoints_view, ranges_concepts_and_adaptors) {
    static_assert(std::ranges::view<utf8_codepoint_view>);
    static_assert(std::ranges::forward_range<utf8_codepoint_view>);
    static_assert(std::ranges::borrowed_range<utf8_codepoint_view>);

    const istring text("aBc\xC3\xA9XY");
    auto view = utf8_codepoints(text.view());

    std::vector<char32_t> ascii_letters;
    for (char32_t cp : view | std::views::filter([](char32_t c) {
                           return c <= 0x7F && ((c >= 'A' && c <= 'Z') ||
                                                (c >= 'a' && c <= 'z'));
                       })) {
        ascii_letters.push_back(cp);
    }
    EXPECT_EQ(ascii_letters, (std::vector<char32_t>{'a', 'B', 'c', 'X', 'Y'}));

    std::vector<char32_t> uppered;
    for (char32_t cp : view | std::views::transform([](char32_t c) {
                           return c <= 0x7F
                                      ? static_cast<char32_t>(ascii_to_upper(
                                            static_cast<char>(c)))
                                      : c;
                       }) | std::views::take(4)) {
        uppered.push_back(cp);
    }
    EXPECT_EQ(uppered, (std::vector<char32_t>{'A', 'B', 'C', 0xE9}));
}

#endif // __cpp_lib_ranges
