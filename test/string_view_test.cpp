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

#include "native/hash.h"
#include "native/istring.h"
#include "native/json.h"
#include "native/string_builder.h"
#include "native/string_slice.h"

#include <cstring>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>

using namespace native;

namespace {

// Prefer the dedicated const char* overloads over string_view conversions.
template <typename String>
void expect_literal_overload_prefers_pointer() {
    String s("hello");
    const char* p = "hello";
    EXPECT_EQ(s, "hello");
    EXPECT_EQ("hello", s);
    EXPECT_EQ(s, p);
    EXPECT_EQ(p, s);
    EXPECT_EQ(0, s.compare("hello"));
    EXPECT_EQ(1u, s.find("ell"));
}

} // namespace

TEST(string_view_slice, construct_assign_view) {
    const char buffer[] = "xxhellonul";
    // Non-null-terminated sub-view into a larger buffer ("hello").
    std::string_view sv(buffer + 2, 5);

    string_slice slice(sv);
    EXPECT_EQ(5u, slice.size());
    EXPECT_EQ("hello", slice);
    EXPECT_EQ(sv, slice.view());
    EXPECT_EQ(sv, static_cast<std::string_view>(slice));

    string_slice assigned;
    assigned = sv;
    EXPECT_EQ(slice, assigned);

    string_slice from_pos(sv, 1, 3);
    EXPECT_EQ("ell", from_pos);

    std::string_view empty;
    string_slice empty_slice(empty);
    EXPECT_TRUE(empty_slice.empty());
    EXPECT_EQ(0u, empty_slice.size());
    EXPECT_EQ(empty, empty_slice.view());
}

TEST(string_view_slice, comparisons_and_search) {
    const char buffer[] = "prefix-foo-suffix";
    std::string_view foo(buffer + 7, 3);

    string_slice slice(foo);
    EXPECT_EQ(slice, foo);
    EXPECT_EQ(foo, slice);
    EXPECT_NE(slice, std::string_view("bar"));
    EXPECT_LT(slice, std::string_view("zoo"));
    EXPECT_GT(std::string_view("zoo"), slice);

    EXPECT_EQ(1u, slice.find(std::string_view("oo")));
    EXPECT_EQ(string_slice::npos, slice.find(std::string_view("zz")));

    // Embedded NUL in the needle view.
    const char with_nul[] = {'f', '\0', 'o'};
    std::string_view nul_needle(with_nul, 3);
    const char haystack_buf[] = {'x', 'f', '\0', 'o', 'y'};
    string_slice hay(haystack_buf, 5);
    EXPECT_EQ(1u, hay.find(nul_needle));

    expect_literal_overload_prefers_pointer<string_slice>();

    // Overload resolution: literals / pointers / std::string still work.
    std::string std_foo("foo");
    EXPECT_EQ(slice, std_foo);
    EXPECT_EQ(0, slice.compare(std_foo));
}

TEST(string_view_slice, ostream) {
    std::string_view sv("stream");
    string_slice slice(sv);
    std::ostringstream oss;
    oss << slice;
    EXPECT_EQ("stream", oss.str());
}

TEST(string_view_istring, construct_assign_view) {
    const char buffer[] = "@@world!!";
    std::string_view sv(buffer + 2, 5);

    istring s(sv);
    EXPECT_EQ("world", s);
    EXPECT_EQ(sv, s.view());
    EXPECT_EQ(sv, static_cast<std::string_view>(s));

    istring assigned;
    assigned = sv;
    EXPECT_EQ(s, assigned);
    EXPECT_EQ(s, assigned.assign(std::string_view("world")));

    istring from_pos(sv, 1, 3);
    EXPECT_EQ("orl", from_pos);

    istring empty(std::string_view{});
    EXPECT_TRUE(empty.empty());
    EXPECT_EQ(std::string_view{}, empty.view());

    // literal() stays array-only (compile-time / static lifetime).
    auto lit = istring::literal("static");
    EXPECT_EQ(std::string_view("static"), lit.view());
    EXPECT_EQ(lit.hash(), istring(std::string_view("static")).hash());
}

TEST(string_view_istring, comparisons_hash_search) {
    istring s("alpha");
    std::string_view alpha("alpha");
    std::string_view beta("beta");

    EXPECT_EQ(s, alpha);
    EXPECT_EQ(alpha, s);
    EXPECT_NE(s, beta);
    EXPECT_LT(s, beta);
    EXPECT_GT(beta, s);

    EXPECT_EQ(hash(s), hash(alpha));
    EXPECT_EQ(2u, s.find(std::string_view("ph")));
    EXPECT_EQ(istring::npos, s.find(std::string_view("zz")));

    // Embedded NUL in owned istring content vs view needle.
    istring with_nul("a\0b", 3);
    const char needle_buf[] = {'a', '\0', 'b'};
    EXPECT_EQ(0u, with_nul.find(std::string_view(needle_buf, 3)));
    EXPECT_EQ(std::string_view(needle_buf, 3), with_nul.view());

    expect_literal_overload_prefers_pointer<istring>();

    const char* p = "alpha";
    std::string std_alpha("alpha");
    EXPECT_EQ(s, p);
    EXPECT_EQ(s, std_alpha);
    EXPECT_EQ(0, s.compare(std_alpha));
}

TEST(string_view_istring, ostream) {
    istring s(std::string_view("out"));
    std::ostringstream oss;
    oss << s;
    EXPECT_EQ("out", oss.str());
}

TEST(string_view_builder, construct_append_view) {
    const char buffer[] = ">>append<<";
    std::string_view sv(buffer + 2, 6);

    string_builder constructed(sv);
    EXPECT_EQ("append", constructed.view());
    EXPECT_EQ(sv, static_cast<std::string_view>(constructed));

    string_builder sb;
    sb << std::string_view("foo");
    sb.write(std::string_view("bar"));
    sb << sv;
    EXPECT_EQ("foobarappend", sb.view());
    EXPECT_EQ("foobarappend", sb.slice());

    // Empty view append is a no-op and safe with nullptr data().
    sb.write(std::string_view{});
    EXPECT_EQ("foobarappend", sb.str());

    string_builder from_pos(sv, 1, 3);
    EXPECT_EQ("ppe", from_pos.view());
}

TEST(string_view_builder, comparisons) {
    string_builder sb(std::string_view("xyz"));
    EXPECT_EQ(sb, std::string_view("xyz"));
    EXPECT_EQ(std::string_view("xyz"), sb);
    EXPECT_NE(sb, std::string_view("xy"));
}

TEST(string_view_json, parse_view) {
    const char buffer[] = R"json(xx{"foo": 42, "bar": "hi"}trail)json";
    // Slice covers only the object; surrounding text must be ignored.
    const auto* start = std::strstr(buffer, "{");
    ASSERT_NE(nullptr, start);
    const auto* end = std::strstr(start, "}") + 1;
    std::string_view json(start, static_cast<std::size_t>(end - start));

    auto value = json::parse(json);
    EXPECT_TRUE(value.is_object());
    EXPECT_EQ(42, value["foo"].int_value());
    EXPECT_EQ("hi", value["bar"].string_value());

    // Object lookup via temporary istring from string_view.
    EXPECT_EQ(42, value[istring(std::string_view("foo"))].int_value());
}

TEST(string_view_json, parse_empty_and_invalid_outside_slice) {
    EXPECT_THROW((void)json::parse(std::string_view{}),
                 json::expected_object_or_array);

    // Trailing garbage outside the view must not be parsed.
    const char padded[] = R"json({"ok":true} NOT JSON)json";
    std::string_view only_object(padded, 11); // {"ok":true}
    auto value = json::parse(only_object);
    EXPECT_TRUE(value["ok"].bool_value());

    // Same bytes with the trailing junk included should fail.
    EXPECT_THROW((void)json::parse(std::string_view(padded)),
                 json::json_exception);
}

TEST(string_view_json, any_from_view) {
    json::any value{std::string_view("hello")};
    EXPECT_TRUE(value.is_string());
    EXPECT_EQ("hello", value.string_value());
}

TEST(string_view_trait, is_string_class) {
    static_assert(is_string_class_v<std::string_view>);
    static_assert(is_string_class_v<std::wstring_view>);
    static_assert(is_string_class_v<istring>);
    static_assert(is_string_class_v<string_slice>);
    static_assert(!is_string_class_v<const char*>);
    static_assert(std::is_convertible_v<istring, std::string_view>);
    static_assert(std::is_convertible_v<string_slice, std::string_view>);
    static_assert(std::is_convertible_v<string_builder, std::string_view>);
    static_assert(std::is_convertible_v<std::string_view, istring>);
    static_assert(std::is_convertible_v<std::string_view, string_slice>);
}
