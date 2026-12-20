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

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

using namespace native;

namespace {

istring heap_string() {
    // Longer than SSO (small_data::max_size) so storage is dynamic/shared.
    return istring(
        "the quick brown fox jumps over the lazy dog and keeps going");
}

string_slice non_nul_slice() {
    static const char buf[] = {'x', 'x', 'h', 'e', 'l', 'l', 'o', 'y', 'y'};
    return string_slice(buf + 2, 5); // "hello" without trailing NUL
}

} // namespace

// -----------------------------------------------------------------------------
// Predicates
// -----------------------------------------------------------------------------

TEST(string_ops_predicates, starts_with_ends_with_contains_istring) {
    const istring empty;
    const istring single("x");
    const istring sso("hello");
    const istring heap = heap_string();

    EXPECT_TRUE(empty.starts_with(""));
    EXPECT_TRUE(empty.ends_with(""));
    EXPECT_TRUE(empty.contains(""));
    EXPECT_FALSE(empty.starts_with('x'));
    EXPECT_FALSE(empty.contains('x'));

    EXPECT_TRUE(single.starts_with('x'));
    EXPECT_TRUE(single.ends_with('x'));
    EXPECT_TRUE(single.contains('x'));
    EXPECT_FALSE(single.starts_with("xy"));

    EXPECT_TRUE(sso.starts_with("he"));
    EXPECT_TRUE(sso.starts_with(std::string_view("hel")));
    EXPECT_TRUE(sso.starts_with(std::string("hello")));
    EXPECT_TRUE(sso.starts_with(istring("hello")));
    EXPECT_TRUE(sso.ends_with("lo"));
    EXPECT_TRUE(sso.ends_with('o'));
    EXPECT_TRUE(sso.contains("ell"));
    EXPECT_TRUE(sso.contains('e'));
    EXPECT_FALSE(sso.contains("xyz"));
    EXPECT_FALSE(sso.starts_with("HELLO"));

    EXPECT_TRUE(heap.starts_with("the quick"));
    EXPECT_TRUE(heap.ends_with("going"));
    EXPECT_TRUE(heap.contains("fox jumps"));
}

TEST(string_ops_predicates, starts_with_ends_with_contains_slice) {
    const string_slice s = non_nul_slice();
    EXPECT_EQ(s, "hello");
    EXPECT_TRUE(s.starts_with("he"));
    EXPECT_TRUE(s.starts_with('h'));
    EXPECT_TRUE(s.ends_with("lo"));
    EXPECT_TRUE(s.ends_with('o'));
    EXPECT_TRUE(s.contains("ell"));
    EXPECT_TRUE(s.contains(std::string_view("ll")));
    EXPECT_FALSE(s.contains("xx"));

    // Embedded NUL in a non-NUL-terminated slice.
    const char raw[] = {'a', '\0', 'b', 'c'};
    const string_slice with_nul(raw, 4);
    EXPECT_TRUE(with_nul.contains('\0'));
    EXPECT_TRUE(with_nul.starts_with('a'));
    EXPECT_TRUE(with_nul.ends_with("bc"));
    EXPECT_TRUE(with_nul.contains(std::string_view(raw + 1, 2))); // "\0b"
}

// -----------------------------------------------------------------------------
// Trim
// -----------------------------------------------------------------------------

TEST(string_ops_trim, strip_default_and_custom) {
    EXPECT_EQ(istring("  hi\t\n").strip(), "hi");
    EXPECT_EQ(istring("hi").strip(), "hi");
    EXPECT_EQ(istring("").strip(), "");
    EXPECT_EQ(istring("   ").strip(), "");
    EXPECT_EQ(istring("\f\vxx\r").strip(), "xx");

    EXPECT_EQ(istring("xxhelloxx").strip('x'), "hello");
    EXPECT_EQ(istring("abacab").strip(std::string_view("ab")), "c");
    EXPECT_EQ(istring("..hi..").strip("."), "hi");

    EXPECT_EQ(istring("  hi  ").lstrip(), "hi  ");
    EXPECT_EQ(istring("  hi  ").rstrip(), "  hi");
    EXPECT_EQ(istring("xxhiyy").lstrip('x'), "hiyy");
    EXPECT_EQ(istring("xxhiyy").rstrip('y'), "xxhi");

    const istring heap = heap_string();
    EXPECT_EQ(heap.strip(), heap); // no whitespace to trim → same content
}

TEST(string_ops_trim, strip_on_slice) {
    const char buf[] = {' ', ' ', 'a', 'b', ' ', '\t'};
    const string_slice s(buf, 6);
    EXPECT_EQ(s.strip(), "ab");
    EXPECT_EQ(s.lstrip(), "ab \t");
    EXPECT_EQ(s.rstrip(), "  ab");

    // strip returns a sub-slice into the same buffer (non-allocating).
    const string_slice trimmed = s.strip();
    EXPECT_EQ(trimmed.data(), buf + 2);
    EXPECT_EQ(trimmed.size(), 2u);
}

// -----------------------------------------------------------------------------
// removeprefix / removesuffix
// -----------------------------------------------------------------------------

TEST(string_ops_affix, removeprefix_removesuffix) {
    EXPECT_EQ(istring("foobar").removeprefix("foo"), "bar");
    EXPECT_EQ(istring("foobar").removeprefix("baz"), "foobar");
    EXPECT_EQ(istring("foobar").removeprefix('f'), "oobar");
    EXPECT_EQ(istring("foobar").removesuffix("bar"), "foo");
    EXPECT_EQ(istring("foobar").removesuffix("baz"), "foobar");
    EXPECT_EQ(istring("foobar").removesuffix('r'), "fooba");
    EXPECT_EQ(istring("").removeprefix("x"), "");
    EXPECT_EQ(istring("x").removeprefix("x"), "");

    const string_slice s = non_nul_slice();
    EXPECT_EQ(s.removeprefix("he"), "llo");
    EXPECT_EQ(s.removesuffix("lo"), "hel");
    EXPECT_EQ(s.removeprefix("nope"), "hello");
}

// -----------------------------------------------------------------------------
// replace
// -----------------------------------------------------------------------------

TEST(string_ops_replace, basic_and_edges) {
    EXPECT_EQ(istring("one two one").replace("one", "ONE"), "ONE two ONE");
    EXPECT_EQ(istring("one two one").replace("one", "ONE", 1), "ONE two one");
    EXPECT_EQ(istring("aaa").replace("aa", "b"), "ba"); // non-overlapping
    EXPECT_EQ(istring("aaa").replace("aa", "b", 1), "ba");
    EXPECT_EQ(istring("hello").replace("x", "y"), "hello"); // no match → *this

    // Empty old_str: Python-style insertions.
    EXPECT_EQ(istring("abc").replace("", "-"), "-a-b-c-");
    EXPECT_EQ(istring("abc").replace("", "-", 2), "-a-bc");
    EXPECT_EQ(istring("").replace("", "x"), "x");

    EXPECT_EQ(istring("ab").replace('a', 'z'), "zb");
    EXPECT_EQ(istring("ababa").replace(std::string("ab"), std::string("X")),
              "XXa");

    const istring heap = heap_string();
    EXPECT_EQ(heap.replace("missing", "x"), heap);

    // Slice replace allocates an istring.
    EXPECT_EQ(non_nul_slice().replace("ll", "LL"), "heLLo");
    EXPECT_EQ(istring("a\0b", 3).replace(std::string_view("\0", 1),
                                         std::string_view("X", 1)),
              istring("aXb"));
}

// -----------------------------------------------------------------------------
// join
// -----------------------------------------------------------------------------

TEST(string_ops_join, member_and_free) {
    EXPECT_EQ(istring(",").join(std::vector<const char*>{}), "");
    EXPECT_EQ(istring(",").join(std::vector<const char*>{"a"}), "a");
    EXPECT_EQ(istring(",").join(std::vector<const char*>{"a", "b", "c"}),
              "a,b,c");

    const std::vector<istring> istrings = {istring("x"), istring("y")};
    EXPECT_EQ(istring("-").join(istrings), "x-y");

    const std::vector<std::string_view> views = {"p", "q"};
    EXPECT_EQ(istring(":").join(views), "p:q");

    const std::vector<std::string> stds = {"1", "2", "3"};
    EXPECT_EQ(istring("").join(stds), "123");

    const std::vector<string_slice> slices = {string_slice("aa"),
                                              string_slice("bb")};
    EXPECT_EQ(istring("/").join(slices), "aa/bb");

    EXPECT_EQ(join(std::string_view(","), std::vector<const char*>{"a", "b"}),
              "a,b");
    EXPECT_EQ(join(istring("|"), std::vector<std::string>{"u", "v"}), "u|v");
    EXPECT_EQ(join(",", std::vector<istring>{istring("m"), istring("n")}),
              "m,n");
}

// -----------------------------------------------------------------------------
// split + maxsplit
// -----------------------------------------------------------------------------

TEST(string_ops_split, maxsplit_on_slice_and_istring) {
    const istring s("one two three four");

    auto all = s.split(' ');
    ASSERT_EQ(all.size(), 4u);
    EXPECT_EQ(all[0], "one");
    EXPECT_EQ(all[3], "four");

    auto zero = s.split(' ', 0);
    ASSERT_EQ(zero.size(), 1u);
    EXPECT_EQ(zero[0], s);

    auto one = s.split(' ', 1);
    ASSERT_EQ(one.size(), 2u);
    EXPECT_EQ(one[0], "one");
    EXPECT_EQ(one[1], "two three four");

    auto two = s.split(' ', 2);
    ASSERT_EQ(two.size(), 3u);
    EXPECT_EQ(two[0], "one");
    EXPECT_EQ(two[1], "two");
    EXPECT_EQ(two[2], "three four");

    auto unlimited = s.split(' ', istring::npos);
    EXPECT_EQ(unlimited.size(), 4u);

    // Empty separator → whole string as one element (historical).
    auto empty_sep = s.split("");
    ASSERT_EQ(empty_sep.size(), 1u);
    EXPECT_EQ(empty_sep[0], s);
    EXPECT_EQ(s.split(std::string_view{}, 5).size(), 1u);

    // Multi-char separator + maxsplit.
    const istring t("a::b::c::d");
    auto parts = t.split("::", 2);
    ASSERT_EQ(parts.size(), 3u);
    EXPECT_EQ(parts[0], "a");
    EXPECT_EQ(parts[1], "b");
    EXPECT_EQ(parts[2], "c::d");

    // Slice split with maxsplit; non-NUL buffer.
    const char buf[] = {'a', '-', 'b', '-', 'c'};
    const string_slice sl(buf, 5);
    auto sliced = sl.split('-', 1);
    ASSERT_EQ(sliced.size(), 2u);
    EXPECT_EQ(sliced[0], "a");
    EXPECT_EQ(sliced[1], "b-c");
}

TEST(string_ops_split, embedded_nul_and_no_match) {
    const istring s("a\0b\0c", 5);
    auto parts = s.split(std::string_view("\0", 1));
    ASSERT_EQ(parts.size(), 3u);
    EXPECT_EQ(parts[0], "a");
    EXPECT_EQ(parts[1], "b");
    EXPECT_EQ(parts[2], "c");

    // Keep the owning istring alive — split returns non-owning slices.
    const istring abc("abc");
    auto none = abc.split('-');
    ASSERT_EQ(none.size(), 1u);
    EXPECT_EQ(none[0], "abc");
}

TEST(string_ops_split, trailing_separator_and_empty) {
    // Trailing separator → empty remainder (Python-compatible; no throw).
    {
        const istring s("a,");
        auto parts = s.split(',');
        ASSERT_EQ(parts.size(), 2u);
        EXPECT_EQ(parts[0], "a");
        EXPECT_EQ(parts[1], "");
        EXPECT_TRUE(parts[1].empty());
    }
    {
        const istring s(",a");
        auto parts = s.split(',');
        ASSERT_EQ(parts.size(), 2u);
        EXPECT_EQ(parts[0], "");
        EXPECT_EQ(parts[1], "a");
    }
    {
        const istring s(",");
        auto parts = s.split(',');
        ASSERT_EQ(parts.size(), 2u);
        EXPECT_EQ(parts[0], "");
        EXPECT_EQ(parts[1], "");
    }
    {
        const istring empty;
        auto parts = empty.split(',');
        ASSERT_EQ(parts.size(), 1u);
        EXPECT_EQ(parts[0], "");
        EXPECT_TRUE(parts[0].empty());
    }

    // maxsplit with trailing / empty remainders.
    {
        const istring s("a,b,");
        auto one = s.split(',', 1);
        ASSERT_EQ(one.size(), 2u);
        EXPECT_EQ(one[0], "a");
        EXPECT_EQ(one[1], "b,");

        auto two = s.split(',', 2);
        ASSERT_EQ(two.size(), 3u);
        EXPECT_EQ(two[0], "a");
        EXPECT_EQ(two[1], "b");
        EXPECT_EQ(two[2], "");
    }

    // Same behavior on string_slice (non-NUL buffer).
    {
        const char buf[] = {'a', ',', 'b', ','};
        const string_slice sl(buf, 4);
        auto parts = sl.split(',');
        ASSERT_EQ(parts.size(), 3u);
        EXPECT_EQ(parts[0], "a");
        EXPECT_EQ(parts[1], "b");
        EXPECT_EQ(parts[2], "");
    }
}

TEST(string_ops_replace, empty_old_huge_finite_max_count) {
    // Finite but huge max_count must not overflow reserve(); still inserts at
    // most size()+1 times.
    constexpr std::size_t huge = SIZE_MAX - 1;
    EXPECT_EQ(istring("ab").replace("", "x", huge), "xaxbx");
    EXPECT_EQ(istring("").replace("", "x", huge), "x");
    EXPECT_EQ(istring("abc").replace("", "-", huge), "-a-b-c-");
}

TEST(string_ops_split, rvalue_istring_split_deleted) {
    // istring::split returns non-owning slices; rvalue overloads are deleted.
    // Detect via SFINAE / is_invocable (cannot take the address of = delete).
    auto call_split =
        [](auto&& s) -> decltype(std::forward<decltype(s)>(s).split(',')) {
        return std::forward<decltype(s)>(s).split(',');
    };

    static_assert(std::is_invocable_v<decltype(call_split), const istring&>);
    static_assert(std::is_invocable_v<decltype(call_split), istring&>);
    static_assert(!std::is_invocable_v<decltype(call_split), const istring&&>);
    static_assert(!std::is_invocable_v<decltype(call_split), istring&&>);

    // Lvalue call still works at runtime.
    const istring owned("a,b");
    auto parts = owned.split(',');
    ASSERT_EQ(parts.size(), 2u);
    EXPECT_EQ(parts[0], "a");
    EXPECT_EQ(parts[1], "b");
}
