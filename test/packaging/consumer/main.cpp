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

// Standalone consumer smoke test for find_package(native CONFIG).
// Built outside the native build tree against an installed prefix.

#include "native/istring.h"
#include "native/json.h"

#include <cstdlib>
#include <iostream>
#include <string_view>

int main() {
    using namespace native;

    std::string_view sv = "hello";
    istring s(sv);
    if (s.view() != sv || static_cast<std::string_view>(s) != sv) {
        std::cerr << "istring/string_view interop failed\n";
        return EXIT_FAILURE;
    }

    // Non-null-terminated sub-view into a larger buffer.
    const char buf[] = R"json(xx{"foo":42,"bar":"ok"}trail)json";
    constexpr auto json_len = sizeof(R"json({"foo":42,"bar":"ok"})json") - 1;
    auto view = std::string_view(buf + 2, json_len);

    json::any value = json::parse(view);
    if (!value.is_object() || value["foo"].int_value() != 42 ||
        value["bar"].string_value() != "ok") {
        std::cerr << "json::parse / json::any smoke failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "native packaging smoke ok\n";
    return EXIT_SUCCESS;
}
