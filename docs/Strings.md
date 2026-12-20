Strings
========

What's wrong with std::string?
------------------------------

While std::string is perfectly servicable, there are many drawbacks to it being
a mutable container. Many people have written customized string classes over
the years--for various reasons--but chiefly among them is efficiency.

C++ developers don't use C++ to write quick disposable code. C++ code is meant to
maximize the use of your hardware at a high level of abstraction.

More than any other container, it seems that std::string falls short of this
ideal.

Why should we use an immutable string?
--------------------------------------

Many other less efficient languages define their string types as immutable for
very good reasons.

- *Thread safety:* Since immutable strings are thread safe, they are safe to be
  used in other threads without having to make a deep copy. No need to worry
  about moving a string, or wrapping it in a std::shared_ptr to go between
  lambdas.
- *Less overhead:* Without needing to worry about reallocating memory when the
  string grows, the implementation can be more efficient. Less memory is used
  per string (no need to worry about capacity and such), and there's no need
  to allocate more memory than necessary.
- *Hashing:* Since the string will never change, we can compute the hash once
  and save ourselves the need to re-hash every time we need it. For longer
  strings this is a hugh win. Also, as an added benefit, the hash of a string
  literal is known _at compile time_.
- *Slicing or substrings:* Given their immutability, strings can be efficiently
  "sliced" without having to allocate extra memory and copy over the relevant
  data. We can take a substring almost for free!

What good is native::string_builder over std::string or std::ostringstream?
---------------------------------------------------------------------------

Since we are using an immutable string, we can't compose a string within one
class like std::string does. That means that `operator+=` overloads won't do
us any good.

Also, since we want to avoid unnecessary copies and other inefficiencies,
we want to avoid having to copy values from std::ostringstream.

Immutable String
----------------

```
#include "native/istring.h"

using native::istring; // 'i' for immutable

// immutable string
istring s = "some really long string";

// shallow copy, immutable strings can share memory
istring copy = s;

// istring::literal performs no allocations!!!
s = istring::literal("this is a string literal");

auto lambda = [s]()
{
    // efficiently copied into lambda
    // immutable and thread safe - return this lambda anywhere
    std::cout << s << std::endl;
};
```

String Slices
-------------

```
istring s = "foobar";

// take a slice of a string from characters 3 to 6
string_splice splice_s = s(3,6); // "bar"
```

Predicates, trim, replace, join, split
--------------------------------------

`istring` and `string_slice` provide Python/Go-inspired helpers that work under
C++17 and C++23. Overloads accept `std::basic_string_view<CharT>`,
`is_string_class` types, `const CharT*`, and `CharT` without ambiguity.

```
istring s = "  foo::bar::baz  ";

s.starts_with("  foo");   // true
s.contains("bar");        // true
s.strip();                // "foo::bar::baz" (default ASCII whitespace)
s.lstrip().rstrip('.');   // custom sets via view / char / string-like

s.removeprefix("  ");     // Python-style names (not mutating size-based
s.removesuffix("  ");     // remove_prefix(n) — avoids string_view clashes)

s.replace("::", "/");     // "  foo/bar/baz  "; optional max_count
s.replace("", "-");       // empty old → insert between chars (Python)

istring(",").join(std::vector<const char*>{"a", "b"}); // "a,b"
join(std::string_view("|"), std::vector<istring>{...});

auto parts = s.strip().split("::", /*maxsplit=*/1); // {"foo", "bar::baz"}
// maxsplit = npos → unlimited; 0 → whole string as one element
// Trailing separators and empty inputs yield empty remainders (no throw):
// "a,".split(',') → {"a", ""};  "".split(',') → {""}
```

On `string_slice`, trim / affix removal return a non-owning sub-slice.
`replace` and `join` always allocate an `istring`. `istring::split` returns
`vector<string_slice>` views into the owned string (same as `string_slice::split`).
Those views borrow from `*this`, so `istring::split` is **lvalue-only**
(`const &`); calling `split` on a temporary `istring` is deleted to prevent
dangling slices. Bind a local first:

```
istring owned = istring("a,b");
auto parts = owned.split(',');   // OK
// istring("a,b").split(',');    // ill-formed
```

ASCII case conversion and UTF-8 codepoint views
-----------------------------------------------

`to_lower` / `to_upper` are **locale-independent ASCII** helpers: only Basic
Latin `A-Z` / `a-z` are remapped. Bytes with the high bit set (UTF-8 lead and
continuation units) are left unchanged, so valid multi-byte sequences are never
corrupted. This is **not** a Unicode case fold (no ICU, no special cases such
as Turkish `İ`, German `ß`, or Greek final sigma).

```
#include "native/istring.h"
#include "native/utf.h"

istring s = "Caf\xC3\xA9";   // Café
s.to_lower();                // "caf\xC3\xA9" — é bytes preserved
s.to_upper();                // "CAF\xC3\xA9"

// Fast path: already-lower/upper istring returns *this (no reallocation).
istring lower = "already";
EXPECT_EQ(lower.to_lower().data(), lower.data());

to_lower(std::string_view("MiXeD")); // free helpers → istring
ascii_to_lower('Z');                 // 'z' (unsigned-safe; high bytes unchanged)
```

`utf8_codepoints(std::string_view)` (also via `istring` / `string_slice`
`string_view` conversion) yields a zero-allocation `utf8_codepoint_view` that
iterates decoded `char32_t` values. Ill-formed / truncated / overlong /
surrogate sequences produce `U+FFFD` and advance by one byte (always terminates;
never reads past `end()`). Works with C++17 range-based `for`. The iterator's
legacy `iterator_category` is `input_iterator_tag` (because `operator*` returns
a prvalue); under C++20/23 (`__cpp_lib_ranges`) `iterator_concept` is
`forward_iterator_tag`, so the view is a `std::ranges::view`, `forward_range`,
and `borrowed_range`, and composes with `std::views::*` adaptors.

```
for (char32_t cp : utf8_codepoints("a\xE6\x97\xA5")) { // a + 日
    // ...
}
#if defined(__cpp_lib_ranges) && __cpp_lib_ranges >= 201911L
auto v = utf8_codepoints(s.view()) | std::views::take(3);
#endif
```

std::string_view interop
------------------------

`istring`, `string_slice`, and `string_builder` accept and produce
`std::string_view` (or `std::basic_string_view<CharT>`):

```
std::string_view sv = "hello";
istring s(sv);
string_slice slice = sv;
EXPECT_EQ(sv, s.view());

// Non-null-terminated sub-views are fine (length-aware APIs).
const char buf[] = "xxhelloyy";
istring mid(std::string_view(buf + 2, 5));

// literal() stays array-only — views are not static / not necessarily NUL-terminated.
auto lit = istring::literal("compile-time");
```

std::filesystem::path interop
-----------------------------

When `<filesystem>` is available (`NATIVE_HAS_FILESYSTEM`), `istring` /
`wistring` and `string_slice` / `wstring_slice` interoperate with
`std::filesystem::path` (C++17+). Conversion uses `path::string()` /
`path::wstring()` — never `u8string()` (`char8_t` in C++20/23).

```
#include "native/istring.h"
#include <filesystem>

namespace fs = std::filesystem;

fs::path p = fs::path("dir") / "file.txt";
istring s(p);                    // explicit: path -> istring
fs::path back = s.to_path();     // preferred
fs::path also(s);                // direct-init via explicit conversion
// fs::path copy = s;            // not allowed — keeps string_view overloads unambiguous

string_slice leaf = s(4, s.size()); // "file.txt" (non-owning)
fs::path joined = fs::path("root") / s;     // free operator/
fs::path joined2 = fs::path("root") / leaf; // length-aware, incl. non-NUL slices
```

There is no `string_slice(path)` constructor: slices are non-owning and
`path.string()` returns a temporary.

Hashing
-------

```
std::unordered_map<native::istring, int> hash_table{{
  // ...
  {"some key", 42},
  // ...
}};

// hash for istring "some key" only done once
auto value1 = hash_table["some key"];
auto value2 = hash_table["some key"];
auto value3 = hash_table["some key"];


// even better - the key is only hashed once
native::istring key{"some key"};

value1 = hash_table["some key"];
value2 = hash_table["some key"];
value3 = hash_table["some key"];

// best - the key is only hashed at compile time
auto key = native::istring::literal("some key");

value1 = hash_table["some key"];
value2 = hash_table["some key"];
value3 = hash_table["some key"];
```

`std::hash<native::istring>` and `std::hash<native::string_slice>` are
**transparent** (`is_transparent`): every heterogeneous overload hashes with
the same length-aware FNV-1a path as `istring::hash()`, so C++20 containers
can look up without allocating:

```
std::unordered_map<native::istring, int,
                   std::hash<native::istring>, std::equal_to<>> map;
map.emplace(native::istring::literal("key"), 1);
auto it = map.find(std::string_view("key")); // zero-allocation lookup
// native::string_hash is an alias for std::hash<native::istring>
```

C++20/23: `std::format` and `operator<=>`
-----------------------------------------

When the implementation provides them, feature-test macros enable:

- `std::formatter` for `native::istring` and `native::basic_string_slice`
  (inherits width / alignment / precision from `formatter<string_view>`).
  `string_builder` is not specialized — format the built `istring` / slice.
- `operator<=>` returning `std::strong_ordering` for `istring` /
  `string_slice` with each other and with `string_view` / `string` /
  `const CharT*` (existing `==` / relational operators remain for C++17;
  under C++20 the relationals are synthesized from `<=>` to avoid overload
  ambiguity).

```
#if defined(__cpp_lib_format) && __cpp_lib_format >= 201907L
std::format("{:>8}", native::istring("hi")); // "      hi"
#endif
```

String Builder
--------------


Benchmarks
==========

Current microbenchmarks live under `benchmarks/` and use Google Benchmark
(`cmake --preset benchmarks`). Historical charts below are from an older
baseline (Mac OS 10.9 era) and are illustrative only.

![](https://raw.github.com/syvex/native-wiki/master/benchmark-assign.png)

String hashes are cached in `istring` for values that do not fit within
the small string optimization. Therefore, we do not have to recalculate them.

Hashes for strings created with `istring::literal` are computed at compile time.

![](https://raw.github.com/syvex/native-wiki/master/benchmark-istring-hash.png)
