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

#include "native/hash.h"
#include "native/string_base.h"
#include "native/string_common.h"
#include "native/string_operators.h"
#include "native/string_slice.h"

#include "native/detail/filesystem_path.h"
#include "native/detail/string_core.h"
#include "native/detail/string_ops.h"

#include <limits>
#include <type_traits>
#include <vector>

namespace native {

template <typename Ch>
class basic_string_builder;

// With C++11, there is a greater need for thread-safety for fundamental types.
// All POD integer types are by there nature thread safe since a copy of the
// value can be efficiently made. However, with std::string, we are forced to
// make a copy on the heap thus making it inefficient and prohibitive.
//
// To solve these problems, we can instead use an immutable string that is
// similar to what other languages have adopted (Python, D, etc.).
//
// Immutable strings by there nature are completely
// thread safe and can be efficiently copied into lambdas, functions,
// and classes.
//
template <typename Ch>
class basic_istring : public string_base {
public:
    using this_type = basic_istring<Ch>;
    using traits_type = std::char_traits<Ch>;
    using value_type = typename traits_type::char_type;
    using allocator_type = std::allocator<Ch>;
    using size_type = typename std::allocator_traits<allocator_type>::size_type;
    using difference_type =
        typename std::allocator_traits<allocator_type>::difference_type;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = typename std::allocator_traits<allocator_type>::pointer;
    using const_pointer =
        typename std::allocator_traits<allocator_type>::const_pointer;
    using const_iterator = const_pointer;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    using std_type = std::basic_string<value_type>;
    using view_type = std::basic_string_view<value_type>;
    using common = detail::string_common<this_type>;
    using core_type = string_core<Ch>;
    using slice_type = basic_string_slice<value_type>;
    using string_type = basic_istring<Ch>;
    using builder_type = basic_string_builder<Ch>;

    static inline constexpr size_type npos = static_cast<size_type>(-1);

    // 1) Default constructor. Constructs empty string.
    constexpr basic_istring() noexcept;

    // 2) Constructs the string with count copies of character ch.
    basic_istring(size_type n, value_type c);

    // 3) Constructs the string with a substring [pos, pos+count) of other. If
    //    the requested substring lasts past the end of the string, or if
    //    count == npos, the resulting substring is [pos, size()). If
    //    pos >= other.size(), std::out_of_range is thrown.
    basic_istring(const basic_istring& str, size_type pos, size_type n = npos);
    basic_istring(const std_type& str, size_type pos, size_type n = npos);
    basic_istring(const slice_type& str, size_type pos, size_type n = npos);
    basic_istring(view_type str, size_type pos, size_type n = npos);

    // 4) Constructs the string with the first count characters of character
    //    string pointed to by s. s can contain null characters. s must not be
    //    a NULL pointer.
    constexpr basic_istring(const_pointer s, size_type n);

    // 5) Constructs the string with the contents of null-terminated character
    //    string pointed to by s. The length of the string is determined by the
    //    first null character. s must not be a NULL pointer.
    constexpr basic_istring(const_pointer s);

    // 6) Constructs the string with the contents of the range [first, last).
    template <class InputIterator>
    basic_istring(InputIterator begin, InputIterator end);

    // 7) Copy constructor. Constructs the string with the copy of the contents
    //    of other.
    basic_istring(const basic_istring& str);
    basic_istring(const std_type& str);
    basic_istring(const slice_type& str);
    basic_istring(view_type str);

    // 8) Move constructor. Constructs the string with the contents of other
    //    using move semantics.
    basic_istring(basic_istring&& str) noexcept;
    basic_istring(builder_type&& builder) noexcept;

    // 9) Constructs the string with the contents of the initializer list init.
    explicit basic_istring(std::initializer_list<value_type>);

#if defined(NATIVE_HAS_FILESYSTEM)
    // 10) Constructs from std::filesystem::path using string()/wstring()
    //     (never u8string() — char8_t breaks C++20/23). Instantiating for
    //     char16_t/char32_t is a hard error. Explicit to avoid overload
    //     ambiguity with string_view, std::string, and const CharT*.
    explicit basic_istring(const std::filesystem::path& p);
#endif

    // Destructor
    ~basic_istring();

    // 1) Replaces the contents with a copy of str
    basic_istring& operator=(const basic_istring& str);
    basic_istring& operator=(const std_type& str);
    basic_istring& operator=(const slice_type& str);
    basic_istring& operator=(view_type str);

    // 2) Replaces the contents with those of str using move semantics. str is
    //    in undefined state after the operation.
    basic_istring& operator=(basic_istring&& str);

    // 3) Replaces the contents with those of null-terminated character string
    //    pointed to by s.
    basic_istring& operator=(const value_type* s);

    // 4) Replaces the contents with character ch
    basic_istring& operator=(value_type ch);

    // 5) Replaces the contents with those of the initializer list ilist.
    basic_istring& operator=(std::initializer_list<value_type> ilist);

    basic_istring& assign(const_pointer str);
    basic_istring& assign(const basic_istring& str);
    basic_istring& assign(const std_type& str);
    basic_istring& assign(const slice_type& str);
    basic_istring& assign(view_type str);

    const_iterator begin() const noexcept;
    const_iterator end() const noexcept;

    const_reverse_iterator rbegin() const noexcept;
    const_reverse_iterator rend() const noexcept;

    const_iterator cbegin() const noexcept;
    const_iterator cend() const noexcept;
    const_reverse_iterator crbegin() const noexcept;
    const_reverse_iterator crend() const noexcept;

    [[nodiscard]] size_type size() const noexcept;
    [[nodiscard]] size_type length() const noexcept;
    size_type max_size() const noexcept;
    size_type capacity() const noexcept;

    [[nodiscard]] bool empty() const noexcept;

    slice_type operator()(size_type start) const;
    slice_type operator()(size_type start, size_type end) const;

    const_reference operator[](size_type pos) const;

    const_reference at(size_type n) const;

    const_reference front() const;
    const_reference back() const;

    size_type copy(pointer s, size_type n, size_type pos = 0) const;
    template <size_t Size>
    size_type copy(value_type (&s)[Size], size_type pos = 0) const;
    basic_istring substr(size_type pos = 0, size_type n = npos) const;

    const_pointer data() const noexcept;
    const_pointer c_str() const noexcept;
    std_type std_str() const;

    // std::basic_string_view interop. Do not pass the result of view() to
    // literal(); views are neither guaranteed static nor null-terminated.
    [[nodiscard]] view_type view() const noexcept;
    operator view_type() const noexcept;

#if defined(NATIVE_HAS_FILESYSTEM)
    // std::filesystem::path interop (char / wchar_t). Conversion is explicit
    // so istring stays unambiguous against string_view overloads; use
    // to_path() or path(istr) (direct-init). Prefer p / istr.to_path() or the
    // free operator/ overloads for concatenation.
    [[nodiscard]] std::filesystem::path to_path() const;
    explicit operator std::filesystem::path() const;
#endif

    // Return a hash for this string. Hashes are computed once and then cached
    // for strings that don't fit in the small string optimization.
    [[nodiscard]] size_type hash() const;

    // Predicates (C++20 string_view-style; also accept is_string_class types).
    template <typename String>
    [[nodiscard]] std::enable_if_t<is_string_class_v<String>, bool>
    starts_with(const String& str) const noexcept;
    [[nodiscard]] bool starts_with(const_pointer s) const noexcept;
    [[nodiscard]] bool starts_with(value_type c) const noexcept;

    template <typename String>
    [[nodiscard]] std::enable_if_t<is_string_class_v<String>, bool>
    ends_with(const String& str) const noexcept;
    [[nodiscard]] bool ends_with(const_pointer s) const noexcept;
    [[nodiscard]] bool ends_with(value_type c) const noexcept;

    template <typename String>
    [[nodiscard]] std::enable_if_t<is_string_class_v<String>, bool>
    contains(const String& str) const noexcept;
    [[nodiscard]] bool contains(const_pointer s) const noexcept;
    [[nodiscard]] bool contains(value_type c) const noexcept;

    // Trim ASCII whitespace by default, or a custom character set. Returns a
    // new istring (shares storage when the result equals *this).
    [[nodiscard]] this_type strip() const;
    [[nodiscard]] this_type lstrip() const;
    [[nodiscard]] this_type rstrip() const;

    template <typename String>
    [[nodiscard]] std::enable_if_t<is_string_class_v<String>, this_type>
    strip(const String& chars) const;
    [[nodiscard]] this_type strip(const_pointer chars) const;
    [[nodiscard]] this_type strip(value_type c) const;

    template <typename String>
    [[nodiscard]] std::enable_if_t<is_string_class_v<String>, this_type>
    lstrip(const String& chars) const;
    [[nodiscard]] this_type lstrip(const_pointer chars) const;
    [[nodiscard]] this_type lstrip(value_type c) const;

    template <typename String>
    [[nodiscard]] std::enable_if_t<is_string_class_v<String>, this_type>
    rstrip(const String& chars) const;
    [[nodiscard]] this_type rstrip(const_pointer chars) const;
    [[nodiscard]] this_type rstrip(value_type c) const;

    // Python-style prefix/suffix removal. Named removeprefix/removesuffix to
    // avoid clashing with a future std::string_view-style
    // remove_prefix(size_type) mutator.
    template <typename String>
    [[nodiscard]] std::enable_if_t<is_string_class_v<String>, this_type>
    removeprefix(const String& prefix) const;
    [[nodiscard]] this_type removeprefix(const_pointer prefix) const;
    [[nodiscard]] this_type removeprefix(value_type c) const;

    template <typename String>
    [[nodiscard]] std::enable_if_t<is_string_class_v<String>, this_type>
    removesuffix(const String& suffix) const;
    [[nodiscard]] this_type removesuffix(const_pointer suffix) const;
    [[nodiscard]] this_type removesuffix(value_type c) const;

    // Replace occurrences of old_str with new_str. max_count = npos means
    // unlimited. Empty old_str inserts new_str between characters
    // (Python-compatible). No-match returns *this.
    template <typename Old, typename New>
    [[nodiscard]] std::enable_if_t<
        is_string_class_v<Old> && is_string_class_v<New>, this_type>
    replace(const Old& old_str, const New& new_str,
            size_type max_count = npos) const;
    [[nodiscard]] this_type replace(const_pointer old_str,
                                    const_pointer new_str,
                                    size_type max_count = npos) const;
    [[nodiscard]] this_type replace(value_type old_ch, value_type new_ch,
                                    size_type max_count = npos) const;

    // Locale-independent ASCII case conversion (A-Z / a-z only). Non-ASCII /
    // UTF-8 multi-byte units are preserved unchanged. Returns *this without
    // reallocating when no code unit needs to change.
    [[nodiscard]] this_type to_lower() const;
    [[nodiscard]] this_type to_upper() const;

    // Join the string representations of elements in range, using *this as
    // the separator. Accepts ranges of istring, string_slice, string_view,
    // std::string, and const CharT*.
    template <typename Range>
    [[nodiscard]] this_type join(const Range& range) const;

    // Split into non-owning slices of *this. maxsplit = npos means unlimited;
    // 0 returns a single slice covering the whole string. Lvalue-only: the
    // returned slices borrow from *this, so split on a temporary istring is
    // deleted to avoid dangling views.
    [[nodiscard]] std::vector<slice_type>
    split(value_type ch, size_type maxsplit = npos) const&;
    [[nodiscard]] std::vector<slice_type>
    split(value_type ch, size_type maxsplit = npos) const&& = delete;
    [[nodiscard]] std::vector<slice_type>
    split(const_pointer s, size_type maxsplit = npos) const&;
    [[nodiscard]] std::vector<slice_type>
    split(const_pointer s, size_type maxsplit = npos) const&& = delete;
    template <typename String>
    [[nodiscard]] std::enable_if_t<is_string_class_v<String>,
                                   std::vector<slice_type>>
    split(const String& str, size_type maxsplit = npos) const&;
    template <typename String>
    [[nodiscard]] std::enable_if_t<is_string_class_v<String>,
                                   std::vector<slice_type>>
    split(const String& str, size_type maxsplit = npos) const&& = delete;

    // 1) Finds the first substring equal to str. If str.size() is zero, returns
    // pos.
    template <typename String>
    std::enable_if_t<is_string_class_v<String>, size_type>
    find(const String& str, size_type pos = 0) const noexcept;

    // 2) Finds the first substring equal to the first count characters of the
    //    character string pointed to by s. s can include null characters. If
    //    count is zero, returns pos.
    size_type find(const_pointer s, size_type pos, size_type n) const noexcept;

    // 3) Finds the first substring equal to the character string pointed to by
    //    s. The length of the string is determined by the first null character.
    //    If the length of s is zero, returns pos.
    size_type find(const_pointer s, size_type pos = 0) const noexcept;

    // 4) Finds the first character ch.
    size_type find(value_type c, size_type pos = 0) const noexcept;

    // 1) Finds the last substring equal to str. If str.size() is zero, returns
    //    pos or size()-1, whichever is smaller.
    template <typename String>
    std::enable_if_t<is_string_class_v<String>, size_type>
    rfind(const String& str, size_type pos = npos) const noexcept;

    // 2) Finds the last substring equal to the first count characters of the
    //    character string pointed to by s. s can include null characters. If
    //    count is zero, returns pos or size()-1, whichever is smaller.
    size_type rfind(const_pointer s, size_type pos, size_type n) const noexcept;

    // 3) Finds the last substring equal to the character string pointed to by
    //    s. The length of the string is determined by the first null character.
    //    If the length of s is zero, returns pos or size()-1, whichever is
    //    smaller.
    size_type rfind(const_pointer s, size_type pos = npos) const noexcept;

    // 4) Finds the last character ch.
    size_type rfind(value_type c, size_type pos = npos) const noexcept;

    // 1) Finds the first character equal to one of characters in str.
    template <typename String>
    std::enable_if_t<is_string_class_v<String>, size_type>
    find_first_of(const String& str, size_type pos = 0) const noexcept;

    // 2) Finds the first character equal to one of characters in the first
    //    count characters of the character string pointed to by s. s can
    //    include null characters.
    size_type find_first_of(const_pointer s, size_type pos,
                            size_type n) const noexcept;

    // 3) Finds the first character equal to one of characters in character
    //    string pointed to by s. The length of the string is determined by the
    //    first null character.
    size_type find_first_of(const_pointer s, size_type pos = 0) const noexcept;

    // 4) Finds the first character equal to ch.
    size_type find_first_of(value_type c, size_type pos = 0) const noexcept;

    // 1) Finds the last character equal to one of characters in str.
    template <typename String>
    std::enable_if_t<is_string_class_v<String>, size_type>
    find_last_of(const String& str, size_type pos = npos) const noexcept;

    // 2) Finds the last character equal to one of characters in the first count
    //    characters of the character string pointed to by s. s can include null
    //    characters.
    size_type find_last_of(const_pointer s, size_type pos,
                           size_type n) const noexcept;

    // 3) Finds the last character equal to one of characters in character
    //    string pointed to by s. The length of the string is determined by the
    //    first null character.
    size_type find_last_of(const_pointer s,
                           size_type pos = npos) const noexcept;

    // 4) Finds the last character equal to ch.
    size_type find_last_of(value_type c, size_type pos = npos) const noexcept;

    // 1) Finds the first character equal to none of characters in str.
    template <typename String>
    std::enable_if_t<is_string_class_v<String>, size_type>
    find_first_not_of(const String& str, size_type pos = 0) const noexcept;

    // 2) Finds the first character equal to none of characters in the first
    //    count characters of the character string pointed to by s. s can
    //    include null characters.
    size_type find_first_not_of(const_pointer s, size_type pos,
                                size_type n) const noexcept;

    // 3) Finds the first character equal to none of characters in character
    //    string pointed to by s. The length of the string is determined by the
    //    first null character.
    size_type find_first_not_of(const_pointer s,
                                size_type pos = 0) const noexcept;

    // 4) Finds the first character not equal to ch.
    size_type find_first_not_of(value_type c, size_type pos = 0) const noexcept;

    // 1) Finds the last character equal to none of characters in str.
    template <typename String>
    std::enable_if_t<is_string_class_v<String>, size_type>
    find_last_not_of(const String& str, size_type pos = npos) const noexcept;

    // 2) Finds the last character equal to none of characters in the first
    //    count characters of the character string pointed to by s. s can
    //     include null characters.
    size_type find_last_not_of(const_pointer s, size_type pos,
                               size_type n) const noexcept;

    // 3) Finds the last character equal to none of characters in character
    //    string pointed to by s. The length of the string is determined by the
    //    first null character.
    size_type find_last_not_of(const_pointer s,
                               size_type pos = npos) const noexcept;

    // 4) Finds the last character not equal to ch.
    size_type find_last_not_of(value_type c,
                               size_type pos = npos) const noexcept;

    // 1) Compares this string to str. First, calculates the number of
    //    characters to compare, as if by size_type rlen = std::min(size(),
    //    str.size()). Then compares by calling Traits::compare(data(),
    //    str.data(), rlen). For standard strings this function performs
    //    character-by-character lexicographical comparison.
    template <typename String>
    std::enable_if_t<is_string_class_v<String>, int>
    compare(const String& str) const noexcept;

    // 2) Compares a [pos1, pos1+count1) substring of this string to str as if
    //    by this_type(*this, pos1, count1).compare(str)
    template <typename String>
    std::enable_if_t<is_string_class_v<String>, int>
    compare(size_type pos1, size_type n1, const String& str) const;

    // 3) Compares a [pos1, pos1+count1) substring of this string to a substring
    //    [pos2, pas2+count2) of str as if by
    //    this_type(*this, pos1, count1).compare(this_type(str, pos2, count2))
    template <typename String>
    std::enable_if_t<is_string_class_v<String>, int>
    compare(size_type pos1, size_type n1, const String& str, size_type pos2,
            size_type n2) const;

    // 4) Compares this string to the null-terminated character sequence
    //    beginning at the character pointed to by s, as if by
    //    compare(this_type(s))
    int compare(const_pointer s) const noexcept;

    // 5) Compares a [pos1, pos1+count1) substring of this string to the
    //    null-terminated character sequence beginning at the character pointed
    //    to by s, as if by
    //    this_type(*this, pos, count1).compare(this_type(s))
    int compare(size_type pos1, size_type n1, const_pointer s) const;

    // 6) Compares a [pos1, pos1+count1) substring of this string to the first
    //    count2 characters of the character array whose first character is
    //    pointed to by s, as if by
    //    this_type(*this, pos, count1).compare(this_type(s, count2)).
    //    (Note: the characters from s to s+count2 may include null characters))
    int compare(size_type pos1, size_type n1, const_pointer s,
                size_type n2) const;

    // Create a string that references a string literal. This string performs
    // no allocations and is über efficient.
    template <size_t size>
    static constexpr basic_istring literal(const value_type (&s)[size]);

private:
    friend basic_string_builder<Ch>;

    // helper for constructing substrings
    template <typename String>
    size_type _substr_length(const String& str, size_type pos, size_type n);

    // 0)
    basic_istring(const core_type& s);

    core_type _core;
};

using istring = basic_istring<char>;
using wistring = basic_istring<wchar_t>;
using u16istring = basic_istring<char16_t>;
using u32istring = basic_istring<char32_t>;

// Join elements of `range` with separator `sep`. Equivalent to
// basic_istring<Ch>(sep).join(range) for string-like separators.
template <typename Ch, typename Range>
[[nodiscard]] inline basic_istring<Ch> join(std::basic_string_view<Ch> sep,
                                            const Range& range) {
    auto built = detail::join_to_std<Ch>(sep, range);
    return basic_istring<Ch>(built.data(), built.size());
}

template <typename Ch, typename Range>
[[nodiscard]] inline basic_istring<Ch> join(const basic_istring<Ch>& sep,
                                            const Range& range) {
    return sep.join(range);
}

template <typename Ch, typename Range>
[[nodiscard]] inline basic_istring<Ch> join(const Ch* sep, const Range& range) {
    return join(std::basic_string_view<Ch>(sep), range);
}

// ASCII-only case conversion. Prefer basic_istring::to_lower/to_upper when
// starting from an istring — those return *this without reallocating when
// nothing changes. Free helpers always build a new istring from the view.
template <typename Ch>
[[nodiscard]] inline basic_istring<Ch> to_lower(std::basic_string_view<Ch> s) {
    if (!detail::ascii_case_needs_change(s, detail::ascii_case::lower)) {
        return basic_istring<Ch>(s);
    }
    auto built = detail::ascii_case_convert(s, detail::ascii_case::lower);
    return basic_istring<Ch>(built.data(), built.size());
}

template <typename Ch>
[[nodiscard]] inline basic_istring<Ch> to_upper(std::basic_string_view<Ch> s) {
    if (!detail::ascii_case_needs_change(s, detail::ascii_case::upper)) {
        return basic_istring<Ch>(s);
    }
    auto built = detail::ascii_case_convert(s, detail::ascii_case::upper);
    return basic_istring<Ch>(built.data(), built.size());
}

template <typename Ch>
[[nodiscard]] inline basic_istring<Ch> to_lower(const basic_istring<Ch>& s) {
    return s.to_lower();
}

template <typename Ch>
[[nodiscard]] inline basic_istring<Ch> to_upper(const basic_istring<Ch>& s) {
    return s.to_upper();
}

template <typename Ch>
[[nodiscard]] inline basic_istring<Ch>
to_lower(const basic_string_slice<Ch>& s) {
    return to_lower(s.view());
}

template <typename Ch>
[[nodiscard]] inline basic_istring<Ch>
to_upper(const basic_string_slice<Ch>& s) {
    return to_upper(s.view());
}

template <typename Ch>
std::basic_ostream<Ch>& operator<<(std::basic_ostream<Ch>& ostr,
                                   const basic_istring<Ch>& s);

template <typename Ch>
std::basic_istream<Ch>& operator>>(std::basic_istream<Ch>& istr,
                                   basic_istring<Ch>& s);

//
// implementation
//

//
// basic_istring
//
template <typename Ch>
template <size_t n>
constexpr basic_istring<Ch>
basic_istring<Ch>::literal(const value_type (&s)[n]) {
    // Hash the string contents only (exclude the terminating NUL in `s[n-1]`).
    return basic_istring<Ch>(
        core_type(s, n - 1, default_hasher::static_hash(s, n - 1)));
}

// 0)
template <typename Ch>
basic_istring<Ch>::basic_istring(const core_type& core)
    : _core(core) {}

// 1) Default constructor. Constructs empty string.
template <typename Ch>
constexpr basic_istring<Ch>::basic_istring() noexcept
    : _core() {}

// 2) Constructs the string with count copies of character ch.
template <typename Ch>
basic_istring<Ch>::basic_istring(size_type n, value_type c)
    : _core(n, c) {}

// 3) Constructs the string with a substring [pos, pos+count) of other. If the
//    requested substring lasts past the end of the string, or if count == npos,
//    the resulting substring is [pos, size()). If pos >= other.size(),
//    std::out_of_range is thrown.
template <typename Ch>
template <typename String>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::_substr_length(const String& str, size_type pos,
                                  size_type n) {
    if (pos >= str.size()) {
        this->throw_out_of_range();
    }

    return std::min(n, str.size());
}

template <typename Ch>
basic_istring<Ch>::basic_istring(const basic_istring& str, size_type pos,
                                 size_type n)
    : _core(str.data() + pos, _substr_length(str, pos, n)) {}

template <typename Ch>
basic_istring<Ch>::basic_istring(const std_type& str, size_type pos,
                                 size_type n)
    : _core(str.data() + pos, _substr_length(str, pos, n)) {}

template <typename Ch>
basic_istring<Ch>::basic_istring(const slice_type& str, size_type pos,
                                 size_type n)
    : _core(str.data() + pos, _substr_length(str, pos, n)) {}

template <typename Ch>
basic_istring<Ch>::basic_istring(view_type str, size_type pos, size_type n)
    : _core(str.data() + pos, _substr_length(str, pos, n)) {}

// 4) Constructs the string with the first count characters of character string
//    pointed to by s. s can contain null characters. s must not be a NULL
//    pointer.
template <typename Ch>
constexpr basic_istring<Ch>::basic_istring(const_pointer s, size_type n)
    : _core(s, n) {}

// 5) Constructs the string with the contents of null-terminated character
// string
//    pointed to by s. The length of the string is determined by the first null
//    character. s must not be a NULL pointer.
template <typename Ch>
constexpr basic_istring<Ch>::basic_istring(const_pointer first)
    : _core(first) {}

// 6) Constructs the string with the contents of the range [first, last).
template <typename Ch>
template <class InputIterator>
basic_istring<Ch>::basic_istring(InputIterator begin, InputIterator end)
    : _core(begin, end) {}

// 7) Copy constructor. Constructs the string with the copy of the contents of
// other.
template <typename Ch>
basic_istring<Ch>::basic_istring(const basic_istring& str)
    : _core(str._core) {}

template <typename Ch>
basic_istring<Ch>::basic_istring(const std_type& str)
    : _core(str.data(), str.size()) {}

template <typename Ch>
basic_istring<Ch>::basic_istring(const slice_type& str)
    : _core(str.data(), str.size()) {}

template <typename Ch>
basic_istring<Ch>::basic_istring(view_type str)
    : _core(str.data(), str.size()) {}

// 8) Move constructor. Constructs the string with the contents of other using
// move semantics.
template <typename Ch>
basic_istring<Ch>::basic_istring(basic_istring&& str) noexcept
    : _core(std::move(str._core)) {}

template <typename Ch>
basic_istring<Ch>::basic_istring(builder_type&& builder) noexcept
    : _core(std::move(builder._core)) {}

// 9) Constructs the string with the contents of the initializer list init.
template <typename Ch>
basic_istring<Ch>::basic_istring(std::initializer_list<value_type> init)
    : _core(init.begin(), init.end()) {}

#if defined(NATIVE_HAS_FILESYSTEM)
// 10) Constructs from std::filesystem::path.
template <typename Ch>
basic_istring<Ch>::basic_istring(const std::filesystem::path& p)
    : basic_istring(detail::path_to_std_string<Ch>(p)) {}
#endif

// Destructor
template <typename Ch>
basic_istring<Ch>::~basic_istring() {}

// 1) Replaces the contents with a copy of str
template <typename Ch>
basic_istring<Ch>& basic_istring<Ch>::operator=(const basic_istring& str) {
    this->_core.copy(str._core);
    return *this;
}

template <typename Ch>
basic_istring<Ch>& basic_istring<Ch>::operator=(const std_type& str) {
    this->_core.assign(str.data(), str.size());
    return *this;
}

template <typename Ch>
basic_istring<Ch>& basic_istring<Ch>::operator=(const slice_type& str) {
    this->_core.assign(str.data(), str.size());
    return *this;
}

template <typename Ch>
basic_istring<Ch>& basic_istring<Ch>::operator=(view_type str) {
    this->_core.assign(str.data(), str.size());
    return *this;
}

// 2) Replaces the contents with those of str using move semantics. str is
//    in undefined state after the operation.
template <typename Ch>
basic_istring<Ch>& basic_istring<Ch>::operator=(basic_istring&& str) {
    this->_core = std::move(str._core);
    return *this;
}

// 3) Replaces the contents with those of null-terminated character string
// pointed to by s.
template <typename Ch>
basic_istring<Ch>& basic_istring<Ch>::operator=(const value_type* s) {
    this->_core.assign(s);
    return *this;
}

// 4) Replaces the contents with character ch
template <typename Ch>
basic_istring<Ch>& basic_istring<Ch>::operator=(value_type ch) {
    this->_core.assign(ch, 1);
    return *this;
}

// 5) Replaces the contents with those of the initializer list ilist.
template <typename Ch>
basic_istring<Ch>&
basic_istring<Ch>::operator=(std::initializer_list<value_type> ilist) {
    this->_core.assign(ilist.begin(), ilist.end());
    return *this;
}

template <typename Ch>
basic_istring<Ch>& basic_istring<Ch>::assign(const_pointer str) {
    this->_core.copy(str);
    return *this;
}

template <typename Ch>
basic_istring<Ch>& basic_istring<Ch>::assign(const basic_istring& str) {
    this->_core.copy(str._core);
    return *this;
}

template <typename Ch>
basic_istring<Ch>& basic_istring<Ch>::assign(const std_type& str) {
    this->_core.assign(str.data(), str.size());
    return *this;
}

template <typename Ch>
basic_istring<Ch>& basic_istring<Ch>::assign(const slice_type& str) {
    this->_core.assign(str.data(), str.size());
    return *this;
}

template <typename Ch>
basic_istring<Ch>& basic_istring<Ch>::assign(view_type str) {
    this->_core.assign(str.data(), str.size());
    return *this;
}

template <typename Ch>
inline typename basic_istring<Ch>::const_iterator
basic_istring<Ch>::begin() const noexcept {
    return &data()[0];
}

template <typename Ch>
inline typename basic_istring<Ch>::const_iterator
basic_istring<Ch>::end() const noexcept {
    return &data()[0] + size();
}

template <typename Ch>
inline typename basic_istring<Ch>::const_reverse_iterator
basic_istring<Ch>::rbegin() const noexcept {
    return const_reverse_iterator(end());
}

template <typename Ch>
inline typename basic_istring<Ch>::const_reverse_iterator
basic_istring<Ch>::rend() const noexcept {
    return const_reverse_iterator(begin());
}

template <typename Ch>
inline typename basic_istring<Ch>::const_iterator
basic_istring<Ch>::cbegin() const noexcept {
    return begin();
}

template <typename Ch>
inline typename basic_istring<Ch>::const_iterator
basic_istring<Ch>::cend() const noexcept {
    return end();
}

template <typename Ch>
inline typename basic_istring<Ch>::const_reverse_iterator
basic_istring<Ch>::crbegin() const noexcept {
    return rbegin();
}

template <typename Ch>
inline typename basic_istring<Ch>::const_reverse_iterator
basic_istring<Ch>::crend() const noexcept {
    return rend();
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::size() const noexcept {
    return this->_core.size();
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::length() const noexcept {
    return this->_core.size();
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::max_size() const noexcept {
    return std::numeric_limits<size_type>::max();
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::capacity() const noexcept {
    return this->_core.capacity();
}

template <typename Ch>
inline bool basic_istring<Ch>::empty() const noexcept {
    return this->_core.size() == 0;
}

template <typename Ch>
typename basic_istring<Ch>::slice_type
basic_istring<Ch>::operator()(size_type start) const {
    return slice_type(data() + start, data() + size());
}

template <typename Ch>
typename basic_istring<Ch>::slice_type
basic_istring<Ch>::operator()(size_type start, size_type end) const {
    return slice_type(data() + start, data() + end);
}

template <typename Ch>
inline typename basic_istring<Ch>::const_reference
basic_istring<Ch>::operator[](size_type pos) const {
    return data()[pos];
}

template <typename Ch>
typename basic_istring<Ch>::const_reference
basic_istring<Ch>::at(size_type n) const {
    if (n >= this->_core.size()) {
        this->throw_out_of_range();
    }
    return data()[n];
}

template <typename Ch>
typename basic_istring<Ch>::const_reference basic_istring<Ch>::front() const {
    return data()[0];
}

template <typename Ch>
typename basic_istring<Ch>::const_reference basic_istring<Ch>::back() const {
    return data()[size() - 1];
}

template <typename Ch>
typename basic_istring<Ch>::size_type
basic_istring<Ch>::copy(pointer s, size_type n, size_type pos) const {
    if (pos >= size()) {
        this->throw_out_of_range();
    }
    n = std::min(n, size() - pos);
    for (size_type i = 0; i < n; ++i) {
        s[i] = this->_core.data()[pos++];
    }

    return n;
}

template <typename Ch>
template <size_t Size>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::copy(value_type (&s)[Size], size_type pos) const {
    return copy(s, Size, pos);
}

template <typename Ch>
basic_istring<Ch> basic_istring<Ch>::substr(size_type pos, size_type n) const {
    return basic_istring(*this, pos, n);
}

template <typename Ch>
typename basic_istring<Ch>::std_type basic_istring<Ch>::std_str() const {
    return std_type(data(), size());
}

template <typename Ch>
typename basic_istring<Ch>::const_pointer
basic_istring<Ch>::c_str() const noexcept {
    return this->_core.data();
}

template <typename Ch>
typename basic_istring<Ch>::const_pointer
basic_istring<Ch>::data() const noexcept {
    return this->_core.data();
}

template <typename Ch>
inline typename basic_istring<Ch>::view_type
basic_istring<Ch>::view() const noexcept {
    return view_type(data(), size());
}

template <typename Ch>
inline basic_istring<Ch>::operator view_type() const noexcept {
    return view();
}

#if defined(NATIVE_HAS_FILESYSTEM)
template <typename Ch>
inline std::filesystem::path basic_istring<Ch>::to_path() const {
    return detail::view_to_path(view());
}

template <typename Ch>
inline basic_istring<Ch>::operator std::filesystem::path() const {
    return to_path();
}
#endif

//
// hash
//
template <typename Ch>
inline typename basic_istring<Ch>::size_type basic_istring<Ch>::hash() const {
    return this->_core.hash();
}

//
// Predicates
//
template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>, bool>
basic_istring<Ch>::starts_with(const String& str) const noexcept {
    return detail::starts_with_data<traits_type>(data(), size(), str.data(),
                                                 str.size());
}

template <typename Ch>
inline bool basic_istring<Ch>::starts_with(const_pointer s) const noexcept {
    return detail::starts_with_data<traits_type>(data(), size(), s,
                                                 traits_type::length(s));
}

template <typename Ch>
inline bool basic_istring<Ch>::starts_with(value_type c) const noexcept {
    return !empty() && traits_type::eq(front(), c);
}

template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>, bool>
basic_istring<Ch>::ends_with(const String& str) const noexcept {
    return detail::ends_with_data<traits_type>(data(), size(), str.data(),
                                               str.size());
}

template <typename Ch>
inline bool basic_istring<Ch>::ends_with(const_pointer s) const noexcept {
    return detail::ends_with_data<traits_type>(data(), size(), s,
                                               traits_type::length(s));
}

template <typename Ch>
inline bool basic_istring<Ch>::ends_with(value_type c) const noexcept {
    return !empty() && traits_type::eq(back(), c);
}

template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>, bool>
basic_istring<Ch>::contains(const String& str) const noexcept {
    return detail::contains_data<traits_type>(data(), size(), str.data(),
                                              str.size());
}

template <typename Ch>
inline bool basic_istring<Ch>::contains(const_pointer s) const noexcept {
    return detail::contains_data<traits_type>(data(), size(), s,
                                              traits_type::length(s));
}

template <typename Ch>
inline bool basic_istring<Ch>::contains(value_type c) const noexcept {
    return detail::contains_char<traits_type>(data(), size(), c);
}

//
// Trim — reuse slice views, then materialize only when the span changes.
//
template <typename Ch>
inline typename basic_istring<Ch>::this_type basic_istring<Ch>::strip() const {
    return strip(detail::ascii_whitespace_view<Ch>());
}

template <typename Ch>
inline typename basic_istring<Ch>::this_type basic_istring<Ch>::lstrip() const {
    return lstrip(detail::ascii_whitespace_view<Ch>());
}

template <typename Ch>
inline typename basic_istring<Ch>::this_type basic_istring<Ch>::rstrip() const {
    return rstrip(detail::ascii_whitespace_view<Ch>());
}

template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>,
                        typename basic_istring<Ch>::this_type>
basic_istring<Ch>::strip(const String& chars) const {
    const slice_type s = slice_type(*this).strip(chars);
    if (s.data() == data() && s.size() == size()) {
        return *this;
    }
    return this_type(s);
}

template <typename Ch>
inline typename basic_istring<Ch>::this_type
basic_istring<Ch>::strip(const_pointer chars) const {
    return strip(view_type(chars));
}

template <typename Ch>
inline typename basic_istring<Ch>::this_type
basic_istring<Ch>::strip(value_type c) const {
    return strip(view_type(&c, 1));
}

template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>,
                        typename basic_istring<Ch>::this_type>
basic_istring<Ch>::lstrip(const String& chars) const {
    const slice_type s = slice_type(*this).lstrip(chars);
    if (s.data() == data() && s.size() == size()) {
        return *this;
    }
    return this_type(s);
}

template <typename Ch>
inline typename basic_istring<Ch>::this_type
basic_istring<Ch>::lstrip(const_pointer chars) const {
    return lstrip(view_type(chars));
}

template <typename Ch>
inline typename basic_istring<Ch>::this_type
basic_istring<Ch>::lstrip(value_type c) const {
    return lstrip(view_type(&c, 1));
}

template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>,
                        typename basic_istring<Ch>::this_type>
basic_istring<Ch>::rstrip(const String& chars) const {
    const slice_type s = slice_type(*this).rstrip(chars);
    if (s.data() == data() && s.size() == size()) {
        return *this;
    }
    return this_type(s);
}

template <typename Ch>
inline typename basic_istring<Ch>::this_type
basic_istring<Ch>::rstrip(const_pointer chars) const {
    return rstrip(view_type(chars));
}

template <typename Ch>
inline typename basic_istring<Ch>::this_type
basic_istring<Ch>::rstrip(value_type c) const {
    return rstrip(view_type(&c, 1));
}

//
// removeprefix / removesuffix
//
template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>,
                        typename basic_istring<Ch>::this_type>
basic_istring<Ch>::removeprefix(const String& prefix) const {
    if (!starts_with(prefix)) {
        return *this;
    }
    return this_type(data() + prefix.size(), size() - prefix.size());
}

template <typename Ch>
inline typename basic_istring<Ch>::this_type
basic_istring<Ch>::removeprefix(const_pointer prefix) const {
    return removeprefix(view_type(prefix));
}

template <typename Ch>
inline typename basic_istring<Ch>::this_type
basic_istring<Ch>::removeprefix(value_type c) const {
    return removeprefix(view_type(&c, 1));
}

template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>,
                        typename basic_istring<Ch>::this_type>
basic_istring<Ch>::removesuffix(const String& suffix) const {
    if (!ends_with(suffix)) {
        return *this;
    }
    return this_type(data(), size() - suffix.size());
}

template <typename Ch>
inline typename basic_istring<Ch>::this_type
basic_istring<Ch>::removesuffix(const_pointer suffix) const {
    return removesuffix(view_type(suffix));
}

template <typename Ch>
inline typename basic_istring<Ch>::this_type
basic_istring<Ch>::removesuffix(value_type c) const {
    return removesuffix(view_type(&c, 1));
}

//
// replace
//
template <typename Ch>
template <typename Old, typename New>
inline std::enable_if_t<is_string_class_v<Old> && is_string_class_v<New>,
                        typename basic_istring<Ch>::this_type>
basic_istring<Ch>::replace(const Old& old_str, const New& new_str,
                           size_type max_count) const {
    const view_type old_v(old_str.data(), old_str.size());
    if (max_count == 0) {
        return *this;
    }
    if (!old_v.empty() && find(old_v) == npos) {
        return *this;
    }
    auto built = detail::replace_to_std<Ch>(
        view(), old_v, view_type(new_str.data(), new_str.size()), max_count);
    return this_type(built.data(), built.size());
}

template <typename Ch>
inline typename basic_istring<Ch>::this_type
basic_istring<Ch>::replace(const_pointer old_str, const_pointer new_str,
                           size_type max_count) const {
    return replace(view_type(old_str), view_type(new_str), max_count);
}

template <typename Ch>
inline typename basic_istring<Ch>::this_type
basic_istring<Ch>::replace(value_type old_ch, value_type new_ch,
                           size_type max_count) const {
    return replace(view_type(&old_ch, 1), view_type(&new_ch, 1), max_count);
}

//
// to_lower / to_upper (ASCII-only; UTF-8-safe)
//
template <typename Ch>
inline typename basic_istring<Ch>::this_type
basic_istring<Ch>::to_lower() const {
    if (!detail::ascii_case_needs_change(view(), detail::ascii_case::lower)) {
        return *this;
    }
    auto built = detail::ascii_case_convert(view(), detail::ascii_case::lower);
    return this_type(built.data(), built.size());
}

template <typename Ch>
inline typename basic_istring<Ch>::this_type
basic_istring<Ch>::to_upper() const {
    if (!detail::ascii_case_needs_change(view(), detail::ascii_case::upper)) {
        return *this;
    }
    auto built = detail::ascii_case_convert(view(), detail::ascii_case::upper);
    return this_type(built.data(), built.size());
}

//
// join
//
template <typename Ch>
template <typename Range>
inline typename basic_istring<Ch>::this_type
basic_istring<Ch>::join(const Range& range) const {
    auto built = detail::join_to_std<Ch>(view(), range);
    return this_type(built.data(), built.size());
}

//
// split
//
template <typename Ch>
inline std::vector<typename basic_istring<Ch>::slice_type>
basic_istring<Ch>::split(value_type ch, size_type maxsplit) const& {
    return slice_type(*this).split(ch, maxsplit);
}

template <typename Ch>
inline std::vector<typename basic_istring<Ch>::slice_type>
basic_istring<Ch>::split(const_pointer s, size_type maxsplit) const& {
    return slice_type(*this).split(s, maxsplit);
}

template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>,
                        std::vector<typename basic_istring<Ch>::slice_type>>
basic_istring<Ch>::split(const String& str, size_type maxsplit) const& {
    return slice_type(*this).split(str, maxsplit);
}

//
// find
//
// 1) Finds the first substring equal to str. If str.size() is zero, returns
// pos.
template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>,
                        typename basic_istring<Ch>::size_type>
basic_istring<Ch>::find(const String& str, size_type pos) const noexcept {
    return common::find(*this, str.data(), pos, str.size());
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::find(const_pointer s, size_type pos,
                        size_type n) const noexcept {
    return common::find(*this, s, pos, n);
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::find(const_pointer s, size_type pos) const noexcept {
    return common::find(*this, s, pos, traits_type::length(s));
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::find(value_type c, size_type pos) const noexcept {
    return common::find(*this, c, pos);
}

//
// rfind
//
template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>,
                        typename basic_istring<Ch>::size_type>
basic_istring<Ch>::rfind(const String& str, size_type pos) const noexcept {
    return common::rfind(*this, str.data(), pos, str.size());
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::rfind(const_pointer s, size_type pos,
                         size_type n) const noexcept {
    return common::rfind(*this, s, pos, n);
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::rfind(const_pointer s, size_type pos) const noexcept {
    return common::rfind(*this, s, pos, traits_type::length(s));
}

template <typename Ch>
typename basic_istring<Ch>::size_type
basic_istring<Ch>::rfind(value_type c, size_type pos) const noexcept {
    return common::rfind(*this, c, pos);
}

//
// find_first_of
//
template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>,
                        typename basic_istring<Ch>::size_type>
basic_istring<Ch>::find_first_of(const String& str,
                                 size_type pos) const noexcept {
    return common::find_first_of(*this, str.data(), pos, str.size());
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::find_first_of(const_pointer s, size_type pos,
                                 size_type n) const noexcept {
    return common::find_first_of(*this, s, pos, n);
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::find_first_of(const_pointer s,
                                 size_type pos) const noexcept {
    return common::find_first_of(*this, s, pos, traits_type::length(s));
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::find_first_of(value_type c, size_type pos) const noexcept {
    return common::find(*this, c, pos);
}

//
// find_last_of
//
template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>,
                        typename basic_istring<Ch>::size_type>
basic_istring<Ch>::find_last_of(const String& str,
                                size_type pos) const noexcept {
    return find_last_of(str.data(), pos, str.size());
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::find_last_of(const_pointer s, size_type pos,
                                size_type n) const noexcept {
    return common::find_last_of(*this, s, pos, n);
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::find_last_of(const_pointer s, size_type pos) const noexcept {
    return common::find_last_of(*this, s, pos, traits_type::length(s));
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::find_last_of(value_type c, size_type pos) const noexcept {
    return common::rfind(*this, c, pos);
}

//
// find_first_not_of
//
template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>,
                        typename basic_istring<Ch>::size_type>
basic_istring<Ch>::find_first_not_of(const String& str,
                                     size_type pos) const noexcept {
    return find_first_not_of(str.data(), pos, str.size());
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::find_first_not_of(const_pointer s, size_type pos,
                                     size_type n) const noexcept {
    return common::find_first_not_of(*this, s, pos, n);
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::find_first_not_of(const_pointer s,
                                     size_type pos) const noexcept {
    return common::find_first_not_of(*this, s, pos, traits_type::length(s));
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::find_first_not_of(value_type c,
                                     size_type pos) const noexcept {
    return common::find_first_not_of(*this, c, pos);
}

//
// find_last_not_of
//
template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>,
                        typename basic_istring<Ch>::size_type>
basic_istring<Ch>::find_last_not_of(const String& str,
                                    size_type pos) const noexcept {
    return common::find_last_not_of(*this, str.data(), pos, str.size());
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::find_last_not_of(const_pointer s, size_type pos,
                                    size_type n) const noexcept {
    return common::find_last_not_of(*this, s, pos, n);
}

template <typename Ch>
inline typename basic_istring<Ch>::size_type
basic_istring<Ch>::find_last_not_of(const_pointer s,
                                    size_type pos) const noexcept {
    return common::find_last_not_of(*this, s, pos, traits_type::length(s));
}

template <typename Ch>
typename basic_istring<Ch>::size_type
basic_istring<Ch>::find_last_not_of(value_type c,
                                    size_type pos) const noexcept {
    return common::find_last_not_of(*this, c, pos);
}

//
// Compare
//
template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>, int>
basic_istring<Ch>::compare(const String& str) const noexcept {
    return common::compare(*this, str);
}

template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>, int>
basic_istring<Ch>::compare(size_type pos1, size_type n1,
                           const String& str) const {
    return common::compare(*this, pos1, n1, str);
}

template <typename Ch>
template <typename String>
inline std::enable_if_t<is_string_class_v<String>, int>
basic_istring<Ch>::compare(size_type pos1, size_type n1, const String& str,
                           size_type pos2, size_type n2) const {
    return common::compare(*this, pos1, n1, str, pos2, n2);
}

template <typename Ch>
inline int basic_istring<Ch>::compare(const_pointer s) const noexcept {
    return common::compare(*this, s);
}

template <typename Ch>
inline int basic_istring<Ch>::compare(size_type pos1, size_type n1,
                                      const_pointer s) const {
    return common::compare(*this, pos1, n1, s);
}

template <typename Ch>
inline int basic_istring<Ch>::compare(size_type pos1, size_type n1,
                                      const_pointer s, size_type n2) const {
    return common::compare(*this, pos1, n1, s, n2);
}

//
// streams
//
template <typename Ch>
inline std::basic_ostream<Ch>& operator<<(std::basic_ostream<Ch>& ostr,
                                          const basic_istring<Ch>& s) {
    ostr.write(s.data(), s.size());
    return ostr;
}

template <typename Ch>
inline std::basic_istream<Ch>& operator>>(std::basic_istream<Ch>& istr,
                                          basic_istring<Ch>& s) {
    std::basic_string<Ch> tmp;
    istr >> tmp;
    s = tmp;
    return istr;
}

#if defined(NATIVE_HAS_FILESYSTEM)
// path / istring concatenation (explicit path conversion does not participate
// in operator/ overload resolution on its own).
template <typename Ch>
inline std::enable_if_t<detail::is_path_char_v<Ch>, std::filesystem::path>
operator/(const std::filesystem::path& lhs, const basic_istring<Ch>& rhs) {
    return lhs / rhs.to_path();
}

template <typename Ch>
inline std::enable_if_t<detail::is_path_char_v<Ch>, std::filesystem::path>
operator/(const basic_istring<Ch>& lhs, const std::filesystem::path& rhs) {
    return lhs.to_path() / rhs;
}
#endif

} // namespace native

namespace std {

// Transparent hash for basic_istring: heterogeneous overloads must match
// istring::hash() / native::hash(data, size * sizeof(Ch)) exactly so
// unordered_map lookups with string_view / slice / string / const Ch* work.
template <typename Ch>
struct hash<native::basic_istring<Ch>> {
    using is_transparent = void;

    std::size_t operator()(const native::basic_istring<Ch>& s) const noexcept {
        return s.hash();
    }

    std::size_t
    operator()(const native::basic_string_slice<Ch>& s) const noexcept {
        return native::hash(static_cast<const void*>(s.data()),
                            s.size() * sizeof(Ch));
    }

    std::size_t operator()(std::basic_string_view<Ch> s) const noexcept {
        return native::hash(static_cast<const void*>(s.data()),
                            s.size() * sizeof(Ch));
    }

    std::size_t operator()(const std::basic_string<Ch>& s) const noexcept {
        return native::hash(static_cast<const void*>(s.data()),
                            s.size() * sizeof(Ch));
    }

    std::size_t operator()(const Ch* s) const noexcept {
        return (*this)(std::basic_string_view<Ch>(s));
    }
};

} // namespace std

namespace native {

// Convenience alias for transparent unordered associative containers:
//   std::unordered_map<istring, V, string_hash, std::equal_to<>>
using string_hash = std::hash<istring>;

} // namespace native

#if defined(__has_include) && __has_include(<format>)
#include <format>
#if defined(__cpp_lib_format) && __cpp_lib_format >= 201907L

namespace std {

// Inherit parse/format options (width, alignment, fill, precision) from
// formatter<string_view>. string_builder is intentionally omitted — format
// support focuses on the immutable istring / string_slice views.
template <>
struct formatter<native::istring, char> : formatter<string_view, char> {
    template <typename FormatContext>
    auto format(const native::istring& s, FormatContext& ctx) const {
        return formatter<string_view, char>::format(
            string_view(s.data(), s.size()), ctx);
    }
};

} // namespace std

#endif // __cpp_lib_format
#endif // __has_include(<format>)
