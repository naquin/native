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

#include <type_traits>

namespace native {
namespace detail {

// Locale-independent ASCII case mapping for a single code unit.
// Only Basic Latin A-Z / a-z are remapped; all other code units (including
// UTF-8 lead/continuation bytes) are preserved unchanged. Never uses
// <cctype> (avoids UB on signed char / non-ASCII bytes).
enum class ascii_case { lower, upper };

template <typename Ch>
[[nodiscard]] constexpr Ch ascii_case_map(Ch c, ascii_case which) noexcept {
    using U = std::make_unsigned_t<Ch>;
    const U u = static_cast<U>(c);
    if (which == ascii_case::lower) {
        if (u >= static_cast<U>('A') && u <= static_cast<U>('Z')) {
            return static_cast<Ch>(u +
                                   (static_cast<U>('a') - static_cast<U>('A')));
        }
    } else {
        if (u >= static_cast<U>('a') && u <= static_cast<U>('z')) {
            return static_cast<Ch>(u -
                                   (static_cast<U>('a') - static_cast<U>('A')));
        }
    }
    return c;
}

} // namespace detail
} // namespace native
