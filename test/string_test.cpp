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

#include "string_test.h"
#include "test.h"

#include "native/istring.h"
#include "native/string_builder.h"
#include "native/string_conversion.h"

#include <cstddef>
#include <sstream>
#include <type_traits>
#include <unordered_map>

using namespace native;
using std::to_string;

TEST(string, compare) { test_string_compare<istring>(); }

TEST(string, constructors) {
    test_string_constructors<istring>();

    istring ctor2(5, 'a');
    istring ctor3c(string_slice(ctor2), 1);
    istring ctor7c((string_slice(ctor2)));

    EXPECT_EQ("aaaaa", ctor2);
    EXPECT_EQ("aaaa", ctor3c);
    EXPECT_EQ(ctor2, ctor7c);
}

TEST(string, assignment_operators) {
    test_string_assignment_operators<istring>();

    string_slice slice_expected("lions");
    istring s = slice_expected;
    EXPECT_EQ(slice_expected, s);
}

TEST(string, iterators) { test_string_iterators<istring>(); }

TEST(string, literal) {
    auto literal = istring::literal("literal");
    istring literalCopy = literal;

    EXPECT_EQ("literal", literal);
    EXPECT_EQ("literal", literalCopy);
    EXPECT_EQ(literal, literalCopy);
    EXPECT_EQ(literalCopy, literal);
}

TEST(string, attributes) {
    test_string_attributes<istring>();
    istring s("foobar");
    EXPECT_EQ(0, strcmp("foobar", s.c_str()));
}

TEST(string, slice) {
    istring s("foobar");

    auto slice = s(1, 2);
    EXPECT_EQ("oo", slice);

    slice = s(3, 6);
    EXPECT_EQ("bar", slice);
}

TEST(string, hash) {
    istring short_s("foobar");
    EXPECT_EQ("foobar"_hash, short_s.hash());

    istring dynamic_s("this string needs to be longer than 23 characters");
    EXPECT_EQ("this string needs to be longer than 23 characters"_hash,
              dynamic_s.hash());

    istring static_s = istring::literal("foobar");
    EXPECT_EQ("foobar"_hash, short_s.hash());
}

TEST(string, find) { test_string_find<istring>(); }

TEST(string, rfind) { test_string_rfind<istring>(); }

TEST(string, find_first_of) { test_string_find_first_of<istring>(); }

TEST(string, find_last_of) { test_string_find_last_of<istring>(); }

TEST(string, find_first_not_of) { test_string_find_first_not_of<istring>(); }

TEST(string, find_last_not_of) { test_string_find_last_not_of<istring>(); }

TEST(string, split) { test_string_split<istring>(); }

TEST(string, OStream) { test_string_ostream<istring>(); }

TEST(string, IStream) {
    {
        std::istringstream input("hello world");
        istring first;
        istring second;
        input >> first >> second;
        EXPECT_EQ("hello", first);
        EXPECT_EQ("world", second);
    }

    {
        std::istringstream input("alpha");
        istring s = "overwrite-me";
        input >> s;
        EXPECT_EQ("alpha", s);
    }

    {
        // Extraction into a long (dynamic) istring replaces prior contents.
        istring s("this string needs to be longer than small storage");
        std::istringstream input("tiny");
        input >> s;
        EXPECT_EQ("tiny", s);
    }
}

TEST(string, builder_type_and_allocator_traits) {
    // builder_type is the public alias (formerly misspelled builer_type).
    static_assert(std::is_same_v<istring::builder_type, string_builder>, "");

    // C++20 removed several std::allocator member typedefs; these must come
    // from allocator_traits / value_type rather than allocator_type::*.
    static_assert(std::is_same_v<istring::reference, char&>, "");
    static_assert(std::is_same_v<istring::const_reference, const char&>, "");
    static_assert(std::is_same_v<istring::pointer, char*>, "");
    static_assert(std::is_same_v<istring::const_pointer, const char*>, "");
    static_assert(std::is_same_v<istring::size_type, std::size_t>, "");
    static_assert(std::is_same_v<istring::difference_type, std::ptrdiff_t>, "");

    string_builder sb;
    sb << "from-builder";
    istring::builder_type&& moved = std::move(sb);
    istring s(std::move(moved));
    EXPECT_EQ("from-builder", s);
}

TEST(string, move_semantics) {
    // Small string move
    {
        istring src("small");
        istring dst(std::move(src));
        EXPECT_EQ("small", dst);
        EXPECT_TRUE(src.empty());
        src = "again";
        EXPECT_EQ("again", src);
    }

    // Static/literal move
    {
        istring src = istring::literal("literal-move");
        istring dst(std::move(src));
        EXPECT_EQ("literal-move", dst);
        EXPECT_TRUE(src.empty());
    }

    // Dynamic (heap) move — ownership transfer, no double-free
    {
        istring src("this string needs to be longer than small storage!!");
        const auto expected = src.std_str();
        istring copy = src;
        EXPECT_EQ(expected, copy);

        istring dst(std::move(src));
        EXPECT_EQ(expected, dst);
        EXPECT_TRUE(src.empty());
        EXPECT_EQ(expected, copy);

        istring assigned;
        assigned = std::move(dst);
        EXPECT_EQ(expected, assigned);
        EXPECT_TRUE(dst.empty());
    }

    // Self-move is a no-op and leaves the object usable.
    {
        istring s("self-move-check-long-enough!!");
        istring& ref = s;
        s = std::move(ref);
        EXPECT_EQ("self-move-check-long-enough!!", s);
        s = "ok";
        EXPECT_EQ("ok", s);
    }
}

TEST(string, static_coversion) {
    {
        constexpr auto actual = to_string_literal<unsigned, 1>::value;
        static_assert(sizeof(to_string_literal<unsigned, 1>::value) == 2, "");
        std::string expected = "1";
        EXPECT_EQ(actual, expected);
    }

    {
        constexpr auto actual = to_string_literal<unsigned, 12>::value;
        static_assert(sizeof(to_string_literal<unsigned, 12>::value) == 3, "");
        std::string expected = "12";
        EXPECT_EQ(actual, expected);
    }

    {
        constexpr auto actual = to_string_literal<unsigned, 123>::value;
        static_assert(sizeof(to_string_literal<unsigned, 123>::value) == 4, "");
        std::string expected = "123";
        EXPECT_EQ(actual, expected);
    }

    {
        constexpr auto actual = to_string_literal<int, -1>::value;
        static_assert(sizeof(to_string_literal<int, -1>::value) == 3, "");
        std::string expected = "-1";
        EXPECT_EQ(actual, expected);
    }

    {
        constexpr auto actual = to_string_literal<int, -12>::value;
        static_assert(sizeof(to_string_literal<int, -12>::value) == 4, "");
        std::string expected = "-12";
        EXPECT_EQ(actual, expected);
    }

    {
        constexpr auto actual = to_string_literal<int, -123>::value;
        static_assert(sizeof(to_string_literal<int, -123>::value) == 5, "");
        std::string expected = "-123";
        EXPECT_EQ(actual, expected);
    }
}
