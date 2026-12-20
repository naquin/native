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

// Optional std::filesystem::path interop (C++17+). Detected when the header
// is present and the implementation defines __cpp_lib_filesystem.
#if defined(__has_include)
#if __has_include(<filesystem>)
#include <filesystem>
#if defined(__cpp_lib_filesystem)
#define NATIVE_HAS_FILESYSTEM 1
#endif
#endif
#endif

#if defined(NATIVE_HAS_FILESYSTEM)

#include <string>
#include <string_view>
#include <type_traits>

namespace native {
namespace detail {

// Convert path -> basic_string<Ch>. Prefer string()/wstring(); never call
// u8string(), which returns basic_string<char8_t> in C++20/23.
template <typename Ch>
inline std::basic_string<Ch>
path_to_std_string(const std::filesystem::path& p) {
    if constexpr (std::is_same_v<Ch, char>) {
        return p.string();
    } else if constexpr (std::is_same_v<Ch, wchar_t>) {
        return p.wstring();
    } else {
        static_assert(std::is_same_v<Ch, char> || std::is_same_v<Ch, wchar_t>,
                      "filesystem path interop is only defined for char and "
                      "wchar_t");
        return {};
    }
}

template <typename Ch>
inline std::filesystem::path view_to_path(std::basic_string_view<Ch> v) {
    // path's Source constructor accepts char / wchar_t string_view on POSIX
    // (value_type = char) and Windows (value_type = wchar_t).
    return std::filesystem::path(v);
}

template <typename Ch>
inline constexpr bool is_path_char_v =
    std::is_same_v<Ch, char> || std::is_same_v<Ch, wchar_t>;

} // namespace detail
} // namespace native

#endif // NATIVE_HAS_FILESYSTEM
