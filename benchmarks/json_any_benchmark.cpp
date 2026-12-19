//
// Copyright (c) 2015 Mike Naquin. All rights reserved.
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

#include "json_sample.h"

#include "native/json/any.h"

#include <benchmark/benchmark.h>

#include <fstream>
#include <sstream>
#include <string>

#if defined(JSON11)
#include "json11.hpp"
#endif

class JsonAnyBenchmark : public benchmark::Fixture {
public:
    void SetUp(const ::benchmark::State&) override {
        filename_ = NATIVE_BENCHMARK_SAMPLE_JSON;
        text_ = load_benchmark_sample_json();
    }

protected:
    std::string filename_;
    std::string text_;
};

BENCHMARK_F(JsonAnyBenchmark, ParseString)(benchmark::State& state) {
    for (auto _ : state) {
        auto value = native::json::parse(text_);
        benchmark::DoNotOptimize(value);
    }
}

BENCHMARK_F(JsonAnyBenchmark, ParseIstringstream)(benchmark::State& state) {
    for (auto _ : state) {
        std::istringstream istr(text_);
        auto value = native::json::parse_stream(istr);
        benchmark::DoNotOptimize(value);
    }
}

BENCHMARK_F(JsonAnyBenchmark, ParseIfstream)(benchmark::State& state) {
    for (auto _ : state) {
        std::ifstream istr(filename_);
        auto value = native::json::parse_stream(istr);
        benchmark::DoNotOptimize(value);
    }
}

#if defined(JSON11)
BENCHMARK_F(JsonAnyBenchmark, Json11ParseString)(benchmark::State& state) {
    for (auto _ : state) {
        std::string error;
        auto json = json11::Json::parse(text_, error);
        benchmark::DoNotOptimize(json);
        benchmark::DoNotOptimize(error);
    }
}
#endif
