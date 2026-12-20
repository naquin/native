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

#if defined(__GNUC__) || defined(__clang__)
#define NATIVE_UNREACHABLE() __builtin_unreachable()
#elif defined(_MSC_VER)
#define NATIVE_UNREACHABLE() __assume(0)
#else
#define NATIVE_UNREACHABLE() ((void)0)
#endif

// NATIVE_HAS_FILESYSTEM is defined by native/detail/filesystem_path.h when
// <filesystem> is available and __cpp_lib_filesystem is set. Include
// native/istring.h or native/string_slice.h (or the detail header) to use
// std::filesystem::path interop.

namespace native {} // namespace native
