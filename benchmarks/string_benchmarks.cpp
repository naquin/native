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

#include "string_benchmarks.h"

#include "native/istring.h"
#include "native/string_slice.h"

#include <benchmark/benchmark.h>

#include <string>
#include <vector>

using namespace native;

#define STRING_10 "0123456789"

#define STRING_100                                                             \
    STRING_10 STRING_10 STRING_10 STRING_10 STRING_10 STRING_10 STRING_10      \
        STRING_10 STRING_10 STRING_10

#define STRING_1000                                                            \
    STRING_100 STRING_100 STRING_100 STRING_100 STRING_100 STRING_100          \
        STRING_100 STRING_100 STRING_100 STRING_100

#define STRING_10000                                                           \
    STRING_1000 STRING_1000 STRING_1000 STRING_1000 STRING_1000 STRING_1000    \
        STRING_1000 STRING_1000 STRING_1000 STRING_1000

#define STRING_100000                                                          \
    STRING_10000 STRING_10000 STRING_10000 STRING_10000 STRING_10000           \
        STRING_10000 STRING_10000 STRING_10000 STRING_10000 STRING_10000

#define STRING_1000000                                                         \
    STRING_100000 STRING_100000 STRING_100000 STRING_100000 STRING_100000      \
        STRING_100000 STRING_100000 STRING_100000 STRING_100000 STRING_100000

namespace {

const char* string_for_size(int64_t size) {
    switch (size) {
        case 10:
            return STRING_10;
        case 100:
            return STRING_100;
        case 1000:
            return STRING_1000;
        case 10000:
            return STRING_10000;
        case 100000:
            return STRING_100000;
        case 1000000:
            return STRING_1000000;
        default:
            return STRING_10;
    }
}

// Split `s` on every occurrence of `delim`, keeping empty segments.
void split_on_char(std::vector<std::string>& result, const std::string& s,
                   char delim) {
    result.clear();
    std::size_t start = 0;
    while (start <= s.size()) {
        const std::size_t pos = s.find(delim, start);
        if (pos == std::string::npos) {
            result.emplace_back(s.substr(start));
            break;
        }
        result.emplace_back(s.substr(start, pos - start));
        start = pos + 1;
    }
}

} // namespace

static void BM_AssignStdString(benchmark::State& state) {
    const std::string s = string_for_size(state.range(0));
    const std::size_t n = static_cast<std::size_t>(state.range(1));
    for (auto _ : state) {
        benchmark_string_copy(s, n);
    }
}
BENCHMARK(BM_AssignStdString)
    ->ArgsProduct({{10, 100, 1000}, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}});

static void BM_AssignIstring(benchmark::State& state) {
    const istring s = string_for_size(state.range(0));
    const std::size_t n = static_cast<std::size_t>(state.range(1));
    for (auto _ : state) {
        benchmark_string_copy(s, n);
    }
}
BENCHMARK(BM_AssignIstring)
    ->ArgsProduct({{10, 100, 1000}, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}});

static istring literal_for_size(int64_t size) {
    switch (size) {
        case 10:
            return istring::literal(STRING_10);
        case 100:
            return istring::literal(STRING_100);
        case 1000:
            return istring::literal(STRING_1000);
        case 10000:
            return istring::literal(STRING_10000);
        case 100000:
            return istring::literal(STRING_100000);
        case 1000000:
            return istring::literal(STRING_1000000);
        default:
            return istring::literal(STRING_10);
    }
}

static void BM_AssignIstringLiteral(benchmark::State& state) {
    const istring s = literal_for_size(state.range(0));
    const std::size_t n = static_cast<std::size_t>(state.range(1));
    for (auto _ : state) {
        benchmark_string_copy(s, n);
    }
}
BENCHMARK(BM_AssignIstringLiteral)
    ->ArgsProduct({{10, 100, 1000}, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}});

static void BM_HashStdString(benchmark::State& state) {
    std::string s = string_for_size(state.range(0));
    for (auto _ : state) {
        benchmark_string_hash(s);
    }
}
BENCHMARK(BM_HashStdString)
    ->Arg(10)
    ->Arg(100)
    ->Arg(1000)
    ->Arg(10000)
    ->Arg(100000)
    ->Arg(1000000);

static void BM_HashIstring(benchmark::State& state) {
    istring s = string_for_size(state.range(0));
    for (auto _ : state) {
        benchmark_string_hash(s);
    }
}
BENCHMARK(BM_HashIstring)
    ->Arg(10)
    ->Arg(100)
    ->Arg(1000)
    ->Arg(10000)
    ->Arg(100000)
    ->Arg(1000000);

static void BM_HashIstringLiteral(benchmark::State& state) {
    istring s = literal_for_size(state.range(0));
    for (auto _ : state) {
        benchmark_string_hash(s);
    }
}
BENCHMARK(BM_HashIstringLiteral)
    ->Arg(10)
    ->Arg(100)
    ->Arg(1000)
    ->Arg(10000)
    ->Arg(100000)
    ->Arg(1000000);

static void BM_IndexStdString(benchmark::State& state) {
    std::string s = STRING_100;
    for (auto _ : state) {
        benchmark_string_index(s);
    }
}
BENCHMARK(BM_IndexStdString);

static void BM_IndexNativeString(benchmark::State& state) {
    istring s = STRING_100;
    for (auto _ : state) {
        benchmark_string_index(s);
    }
}
BENCHMARK(BM_IndexNativeString);

static void BM_SplitStdString(benchmark::State& state) {
    const std::string s = STRING_100;
    std::vector<std::string> result;
    for (auto _ : state) {
        split_on_char(result, s, '5');
        benchmark::DoNotOptimize(result);
        benchmark::ClobberMemory();
    }
}
BENCHMARK(BM_SplitStdString);

static void BM_SplitNativeString(benchmark::State& state) {
    const istring s = STRING_100;
    for (auto _ : state) {
        auto result = string_slice(s).split('5');
        benchmark::DoNotOptimize(result);
        benchmark::ClobberMemory();
    }
}
BENCHMARK(BM_SplitNativeString);

static void BM_SubstrStdString(benchmark::State& state) {
    const std::string s = STRING_100;
    for (auto _ : state) {
        benchmark_string_substr(s);
    }
}
BENCHMARK(BM_SubstrStdString);

static void BM_SubstrNativeString(benchmark::State& state) {
    const istring s = STRING_100;
    for (auto _ : state) {
        benchmark_string_substr(s);
    }
}
BENCHMARK(BM_SubstrNativeString);

static void BM_UnorderedMapStdString(benchmark::State& state) {
    const auto keys = benchmark_create_unordered_map_keys<std::string>();
    const auto map = benchmark_create_unordered_map<std::string>(keys);
    for (auto _ : state) {
        benchmark_unordered_map(keys, map);
    }
}
BENCHMARK(BM_UnorderedMapStdString);

static void BM_UnorderedMapNativeString(benchmark::State& state) {
    const auto keys = benchmark_create_unordered_map_keys<istring>();
    const auto map = benchmark_create_unordered_map<istring>(keys);
    for (auto _ : state) {
        benchmark_unordered_map(keys, map);
    }
}
BENCHMARK(BM_UnorderedMapNativeString);
