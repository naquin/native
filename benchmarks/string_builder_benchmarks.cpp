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

#include "native/string_builder.h"

#include <benchmark/benchmark.h>

#include <sstream>

using namespace native;

template <typename Stream>
void build_strings() {
    Stream ostr;
    ostr << "The" << ' ' << "quick" << ' ' << "brown" << ' ' << "fox" << ' '
         << "jumps" << ' ' << "over" << ' ' << "the" << ' ' << "lazy" << ' '
         << "dog";
    auto result = ostr.str();
    benchmark::DoNotOptimize(result);
}

template <typename Stream>
void build_integers() {
    Stream ostr;
    ostr << 0 << 1 << 2 << 3 << 4 << 5 << 6 << 7 << 8 << 9;
    auto result = ostr.str();
    benchmark::DoNotOptimize(result);
}

template <typename Stream>
void build_floats() {
    Stream ostr;
    ostr << 1.1 << 2.2 << 3.3 << 4.4 << 5.5 << 6.6 << 7.7 << 8.8 << 9.9;
    auto result = ostr.str();
    benchmark::DoNotOptimize(result);
}

static void BM_BuildStdStringstream(benchmark::State& state) {
    for (auto _ : state) {
        build_strings<std::ostringstream>();
    }
}
BENCHMARK(BM_BuildStdStringstream);

static void BM_BuildNativeStringBuilder(benchmark::State& state) {
    for (auto _ : state) {
        build_strings<string_builder>();
    }
}
BENCHMARK(BM_BuildNativeStringBuilder);

static void BM_BuildIntegersStdStringstream(benchmark::State& state) {
    for (auto _ : state) {
        build_integers<std::ostringstream>();
    }
}
BENCHMARK(BM_BuildIntegersStdStringstream);

static void BM_BuildIntegersNativeStringBuilder(benchmark::State& state) {
    for (auto _ : state) {
        build_integers<string_builder>();
    }
}
BENCHMARK(BM_BuildIntegersNativeStringBuilder);

static void BM_BuildFloatsStdStringstream(benchmark::State& state) {
    for (auto _ : state) {
        build_floats<std::ostringstream>();
    }
}
BENCHMARK(BM_BuildFloatsStdStringstream);

static void BM_BuildFloatsNativeStringBuilder(benchmark::State& state) {
    for (auto _ : state) {
        build_floats<string_builder>();
    }
}
BENCHMARK(BM_BuildFloatsNativeStringBuilder);
