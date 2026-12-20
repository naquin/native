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

#include "native/detail/filesystem_path.h"
#include "native/istring.h"
#include "native/string_slice.h"

#include <string>
#include <string_view>
#include <type_traits>

#if !defined(NATIVE_HAS_FILESYSTEM)
#error "NATIVE_HAS_FILESYSTEM is required for filesystem_test (C++17+)"
#endif

using namespace native;
namespace fs = std::filesystem;

namespace {

void take_path(const fs::path& p) { (void)p; }

void take_string_view(std::string_view sv) {
    EXPECT_FALSE(sv.data() == nullptr && sv.size() > 0);
}

// Prefer dedicated string_view conversion over path when both overloads exist.
enum class overload_kind { string_view, path };

overload_kind take_sv_or_path(std::string_view) {
    return overload_kind::string_view;
}
overload_kind take_sv_or_path(const fs::path&) { return overload_kind::path; }

template <typename String>
void expect_constructs_path_from_native_string() {
    String s("dir/file.txt");
    fs::path direct(s);
    fs::path via_to_path = s.to_path();
    EXPECT_EQ(direct, via_to_path);
    EXPECT_EQ(fs::path("dir/file.txt"), direct);
    EXPECT_EQ("file.txt", direct.filename());
    EXPECT_EQ(".txt", direct.extension());
    EXPECT_EQ(fs::path("dir"), direct.parent_path());
}

} // namespace

TEST(filesystem_istring, construct_from_path) {
    EXPECT_TRUE(istring(fs::path{}).empty());

    istring relative(fs::path("foo/bar"));
    EXPECT_EQ(std::string_view("foo/bar"), relative.view());

    istring with_spaces(fs::path("my docs/report draft.txt"));
    EXPECT_EQ(std::string_view("my docs/report draft.txt"), with_spaces.view());

    istring nested(fs::path("a/b/c/d"));
    EXPECT_EQ(std::string_view("a/b/c/d"), nested.view());

    // Absolute-style paths round-trip through path's preferred representation.
    fs::path absolute = fs::path("/") / "tmp" / "native_fs_test";
    istring from_abs(absolute);
    EXPECT_EQ(absolute, from_abs.to_path());
}

TEST(filesystem_istring, to_path_and_explicit_conversion) {
    expect_constructs_path_from_native_string<istring>();

    istring s("alpha/beta.dat");
    fs::path p(s);
    EXPECT_EQ(s.to_path(), p);

    static_assert(!std::is_convertible_v<istring, fs::path>,
                  "path conversion must stay explicit");
    static_assert(std::is_constructible_v<fs::path, istring>,
                  "direct-init path(istr) must work");

    take_path(s.to_path());
    take_path(fs::path(s));
}

TEST(filesystem_slice, to_path_including_non_null_terminated) {
    expect_constructs_path_from_native_string<string_slice>();

    // Non-null-terminated sub-slice of a larger buffer.
    const char buf[] = "xxdir/sub/file.txtyy";
    constexpr std::size_t path_len = sizeof("dir/sub/file.txt") - 1; // 16
    string_slice slice(buf + 2, path_len);
    EXPECT_EQ(std::string_view("dir/sub/file.txt"), slice.view());

    fs::path p = slice.to_path();
    EXPECT_EQ(fs::path("dir/sub/file.txt"), p);
    EXPECT_EQ("file.txt", p.filename());
    EXPECT_EQ(".txt", p.extension());
    EXPECT_EQ(fs::path("dir/sub"), p.parent_path());

    fs::path direct(slice);
    EXPECT_EQ(p, direct);

    static_assert(!std::is_convertible_v<string_slice, fs::path>);
    static_assert(std::is_constructible_v<fs::path, string_slice>);
}

TEST(filesystem_round_trip, path_ops) {
    fs::path original = fs::path("project") / "src" / "main.cpp";
    istring as_istring(original);
    fs::path back = as_istring.to_path();
    EXPECT_EQ(original, back);
    EXPECT_EQ(original.filename(), back.filename());
    EXPECT_EQ(original.extension(), back.extension());
    EXPECT_EQ(original.parent_path(), back.parent_path());

    string_slice as_slice(as_istring);
    EXPECT_EQ(original, as_slice.to_path());

    // Concatenation via free operator/ and to_path().
    istring leaf("readme.md");
    string_slice leaf_slice = leaf;
    EXPECT_EQ(original.parent_path() / "readme.md",
              original.parent_path() / leaf);
    EXPECT_EQ(original.parent_path() / "readme.md",
              original.parent_path() / leaf_slice);
    EXPECT_EQ(fs::path("project") / "docs",
              istring("project") / fs::path("docs"));
    EXPECT_EQ(fs::path("project") / "docs",
              string_slice("project") / fs::path("docs"));
    EXPECT_EQ(original.parent_path() / leaf.to_path(),
              original.parent_path() / leaf);
}

TEST(filesystem_overload_resolution, mixed_string_types) {
    const char* cstr = "from_cstr";
    std::string str = "from_string";
    std::string_view view = "from_view";
    istring istr("from_istring");
    string_slice slice("from_slice");

    // path construction from each type remains unambiguous.
    EXPECT_EQ(fs::path("from_cstr"), fs::path(cstr));
    EXPECT_EQ(fs::path("from_string"), fs::path(str));
    EXPECT_EQ(fs::path("from_view"), fs::path(view));
    EXPECT_EQ(fs::path("from_istring"), fs::path(istr));
    EXPECT_EQ(fs::path("from_slice"), fs::path(slice));

    // istring construction still prefers pointer / string / view overloads.
    EXPECT_EQ(std::string_view("from_cstr"), istring(cstr).view());
    EXPECT_EQ(std::string_view("from_string"), istring(str).view());
    EXPECT_EQ(std::string_view("from_view"), istring(view).view());
    EXPECT_EQ(std::string_view("from_slice"), istring(slice).view());

    fs::path as_path("some/path");
    istring from_path(as_path);
    EXPECT_EQ(as_path, from_path.to_path());

    // Explicit path conversion must not steal string_view overloads.
    EXPECT_EQ(overload_kind::string_view, take_sv_or_path(istr));
    EXPECT_EQ(overload_kind::string_view, take_sv_or_path(slice));
    EXPECT_EQ(overload_kind::path, take_sv_or_path(fs::path("explicit")));
    take_string_view(istr);
    take_string_view(slice);
}

TEST(filesystem_wistring, wide_path_interop) {
    fs::path p("wide/path.txt");
    wistring ws(p);
    EXPECT_EQ(p, ws.to_path());
    EXPECT_EQ(p.filename(), fs::path(ws).filename());

    wstring_slice wslice(ws);
    EXPECT_EQ(p, wslice.to_path());

    wistring leaf(L"extra");
    wstring_slice leaf_slice(leaf);
    EXPECT_EQ(p / "extra", p / leaf);
    EXPECT_EQ(p / "extra", p / leaf_slice);
}
