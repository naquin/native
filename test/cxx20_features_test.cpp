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

#include <string>
#include <string_view>
#include <unordered_map>

#if defined(__has_include) && __has_include(<format>)
#include <format>
#endif

using namespace native;

namespace {

template <typename A, typename B>
void expect_all_relationals(const A& a, const B& b, int cmp) {
    // cmp < 0 => a < b; cmp == 0 => a == b; cmp > 0 => a > b
    EXPECT_EQ(cmp == 0, a == b);
    EXPECT_EQ(cmp != 0, a != b);
    EXPECT_EQ(cmp < 0, a < b);
    EXPECT_EQ(cmp <= 0, a <= b);
    EXPECT_EQ(cmp > 0, a > b);
    EXPECT_EQ(cmp >= 0, a >= b);
}

std::size_t content_hash(const char* data, std::size_t size) {
    return native::hash(static_cast<const void*>(data), size * sizeof(char));
}

} // namespace

// ---------------------------------------------------------------------------
// Relational operators (C++17 and C++20/23 rewritten candidates)
// ---------------------------------------------------------------------------

TEST(cxx20_relationals, istring_and_friends) {
    const istring a("abc");
    const istring b("abd");
    const istring same("abc");
    const string_slice slice_a = a(0, a.size());
    const string_slice slice_b = b(0, b.size());
    const std::string std_a("abc");
    const std::string std_b("abd");
    const std::string_view view_a("abc");
    const std::string_view view_b("abd");
    const char* cstr_a = "abc";
    const char* cstr_b = "abd";

    expect_all_relationals(a, same, 0);
    expect_all_relationals(a, b, -1);
    expect_all_relationals(b, a, 1);

    expect_all_relationals(a, slice_a, 0);
    expect_all_relationals(a, slice_b, -1);
    expect_all_relationals(slice_a, a, 0);
    expect_all_relationals(slice_b, a, 1);

    expect_all_relationals(a, std_a, 0);
    expect_all_relationals(a, std_b, -1);
    expect_all_relationals(std_a, a, 0);
    expect_all_relationals(std_b, a, 1);

    expect_all_relationals(a, view_a, 0);
    expect_all_relationals(a, view_b, -1);
    expect_all_relationals(view_a, a, 0);
    expect_all_relationals(view_b, a, 1);

    expect_all_relationals(a, cstr_a, 0);
    expect_all_relationals(a, cstr_b, -1);
    expect_all_relationals(cstr_a, a, 0);
    expect_all_relationals(cstr_b, a, 1);

    expect_all_relationals(slice_a, slice_a, 0);
    expect_all_relationals(slice_a, slice_b, -1);
    expect_all_relationals(slice_a, std_a, 0);
    expect_all_relationals(slice_a, view_a, 0);
    expect_all_relationals(slice_a, cstr_a, 0);
    expect_all_relationals(std_a, slice_a, 0);
    expect_all_relationals(view_a, slice_a, 0);
    expect_all_relationals(cstr_a, slice_a, 0);
}

#if defined(__cpp_impl_three_way_comparison) &&                                \
    defined(__cpp_lib_three_way_comparison) &&                                 \
    __cpp_lib_three_way_comparison >= 201907L

TEST(cxx20_spaceship, strong_ordering_combinations) {
    const istring a("abc");
    const istring b("abd");
    const istring same("abc");
    const string_slice slice_a = a(0, a.size());
    const string_slice slice_b = b(0, b.size());
    const std::string std_a("abc");
    const std::string std_b("abd");
    const std::string_view view_a("abc");
    const std::string_view view_b("abd");
    const char* cstr_a = "abc";
    const char* cstr_b = "abd";

    EXPECT_EQ(std::strong_ordering::equal, a <= > same);
    EXPECT_EQ(std::strong_ordering::less, a <= > b);
    EXPECT_EQ(std::strong_ordering::greater, b <= > a);

    EXPECT_EQ(std::strong_ordering::equal, a <= > slice_a);
    EXPECT_EQ(std::strong_ordering::less, a <= > slice_b);
    EXPECT_EQ(std::strong_ordering::equal, slice_a <= > a);
    EXPECT_EQ(std::strong_ordering::greater, slice_b <= > a);

    EXPECT_EQ(std::strong_ordering::equal, a <= > std_a);
    EXPECT_EQ(std::strong_ordering::less, a <= > std_b);
    EXPECT_EQ(std::strong_ordering::equal, std_a <= > a);
    EXPECT_EQ(std::strong_ordering::greater, std_b <= > a);

    EXPECT_EQ(std::strong_ordering::equal, a <= > view_a);
    EXPECT_EQ(std::strong_ordering::less, a <= > view_b);
    EXPECT_EQ(std::strong_ordering::equal, view_a <= > a);
    EXPECT_EQ(std::strong_ordering::greater, view_b <= > a);

    EXPECT_EQ(std::strong_ordering::equal, a <= > cstr_a);
    EXPECT_EQ(std::strong_ordering::less, a <= > cstr_b);
    EXPECT_EQ(std::strong_ordering::equal, cstr_a <= > a);
    EXPECT_EQ(std::strong_ordering::greater, cstr_b <= > a);

    EXPECT_EQ(std::strong_ordering::equal, slice_a <= > slice_a);
    EXPECT_EQ(std::strong_ordering::less, slice_a <= > slice_b);
    EXPECT_EQ(std::strong_ordering::equal, slice_a <= > std_a);
    EXPECT_EQ(std::strong_ordering::equal, slice_a <= > view_a);
    EXPECT_EQ(std::strong_ordering::equal, slice_a <= > cstr_a);
    EXPECT_EQ(std::strong_ordering::equal, std_a <= > slice_a);
    EXPECT_EQ(std::strong_ordering::equal, view_a <= > slice_a);
    EXPECT_EQ(std::strong_ordering::equal, cstr_a <= > slice_a);

    // Empty vs non-empty
    const istring empty;
    EXPECT_EQ(std::strong_ordering::less, empty <= > a);
    EXPECT_EQ(std::strong_ordering::greater, a <= > empty);
    EXPECT_EQ(std::strong_ordering::equal, empty <= > std::string_view());
}

#endif // three-way comparison

// ---------------------------------------------------------------------------
// Transparent hashing
// ---------------------------------------------------------------------------

TEST(cxx20_transparent_hash, consistency_across_key_types) {
    const char buf[] = "xxhelloyy";
    const std::string_view sub(buf + 2, 5); // "hello", not NUL-terminated
    const istring s(sub);
    const istring lit = istring::literal("hello");
    const istring short_sso("hi");
    const istring long_s(
        "this string is definitely longer than the small-string buffer");
    const istring empty;

    const string_slice slice = s(0, s.size());
    const std::string std_s("hello");
    const char* cstr = "hello";

    const std::hash<istring> h_istr;
    const std::hash<string_slice> h_slice;
    const string_hash h_alias;

    // Expected value from the length-aware FNV path used by istring::hash().
    const std::size_t expected = content_hash(sub.data(), sub.size());
    EXPECT_EQ(expected, s.hash());
    EXPECT_EQ(expected, lit.hash());
    EXPECT_EQ(expected, h_istr(s));
    EXPECT_EQ(expected, h_istr(lit));
    EXPECT_EQ(expected, h_istr(slice));
    EXPECT_EQ(expected, h_istr(sub));
    EXPECT_EQ(expected, h_istr(std_s));
    EXPECT_EQ(expected, h_istr(cstr));
    EXPECT_EQ(expected, h_alias(s));
    EXPECT_EQ(expected, h_alias(sub));

    EXPECT_EQ(expected, h_slice(slice));
    EXPECT_EQ(expected, h_slice(s));
    EXPECT_EQ(expected, h_slice(sub));
    EXPECT_EQ(expected, h_slice(std_s));
    EXPECT_EQ(expected, h_slice(cstr));

    // Empty / SSO / long — every overload agrees with istring::hash().
    EXPECT_EQ(empty.hash(), h_istr(std::string_view()));
    EXPECT_EQ(empty.hash(), h_istr(""));
    EXPECT_EQ(empty.hash(), h_istr(std::string()));
    EXPECT_EQ(empty.hash(), h_slice(string_slice()));

    EXPECT_EQ(short_sso.hash(), h_istr(std::string_view("hi")));
    EXPECT_EQ(short_sso.hash(), h_istr("hi"));
    EXPECT_EQ(short_sso.hash(), h_slice(string_slice(short_sso)));

    EXPECT_EQ(long_s.hash(), h_istr(long_s.view()));
    EXPECT_EQ(long_s.hash(), h_istr(std::string(long_s.data(), long_s.size())));
    EXPECT_EQ(long_s.hash(), h_slice(string_slice(long_s)));

    // Non-NUL sub-slice must not walk past its length.
    const char padded[] = "hellXXXX";
    const std::string_view hell(padded, 4);
    const istring hell_s(hell);
    EXPECT_EQ(hell_s.hash(), h_istr(hell));
    EXPECT_EQ(hell_s.hash(), h_istr(string_slice(hell)));
    EXPECT_NE(hell_s.hash(), h_istr("hellXXXX"));
}

TEST(cxx20_transparent_hash, unordered_map_heterogeneous_lookup) {
    std::unordered_map<istring, int, std::hash<istring>, std::equal_to<>> map;
    map.emplace(istring("alpha"), 1);
    map.emplace(istring::literal("beta"), 2);
    map.emplace(istring("gamma-long-enough-for-dynamic"), 3);

    const std::string_view alpha_sv("alpha");
    const std::string beta_std("beta");
    const char* gamma_cstr = "gamma-long-enough-for-dynamic";
    const istring gamma_key(gamma_cstr);
    const string_slice gamma_slice = gamma_key(0, gamma_key.size());

    auto it_alpha = map.find(alpha_sv);
    ASSERT_NE(map.end(), it_alpha);
    EXPECT_EQ(1, it_alpha->second);

    auto it_beta = map.find(beta_std);
    ASSERT_NE(map.end(), it_beta);
    EXPECT_EQ(2, it_beta->second);

    auto it_gamma = map.find(gamma_cstr);
    ASSERT_NE(map.end(), it_gamma);
    EXPECT_EQ(3, it_gamma->second);

    auto it_gamma_slice = map.find(gamma_slice);
    ASSERT_NE(map.end(), it_gamma_slice);
    EXPECT_EQ(3, it_gamma_slice->second);

    EXPECT_EQ(map.end(), map.find(std::string_view("missing")));
    EXPECT_EQ(map.end(), map.find(string_slice(std::string_view("nope"))));

#if defined(__cpp_lib_generic_unordered_lookup) ||                             \
    (defined(__cplusplus) && __cplusplus >= 202002L)
    // C++20 unordered_map::contains with heterogeneous keys.
    EXPECT_TRUE(map.contains(alpha_sv));
    EXPECT_TRUE(map.contains(beta_std));
    EXPECT_TRUE(map.contains(gamma_slice));
    EXPECT_TRUE(map.contains(gamma_cstr));
    EXPECT_FALSE(map.contains(std::string_view("missing")));
#endif
}

// ---------------------------------------------------------------------------
// std::format
// ---------------------------------------------------------------------------

#if defined(__cpp_lib_format) && __cpp_lib_format >= 201907L

TEST(cxx20_format, istring_and_slice) {
    const istring s("hello");
    EXPECT_EQ("hello", std::format("{}", s));
    EXPECT_EQ("   hello", std::format("{:>8}", s));
    EXPECT_EQ("hel", std::format("{:.3}", s));
    EXPECT_EQ("", std::format("{}", istring()));

    const char buf[] = "xxworldyy";
    const string_slice slice(std::string_view(buf + 2, 5));
    EXPECT_EQ("world", std::format("{}", slice));
    EXPECT_EQ("   world", std::format("{:>8}", slice));
    EXPECT_EQ("wor", std::format("{:.3}", slice));
    EXPECT_EQ("", std::format("{}", string_slice()));
}

#endif // __cpp_lib_format
