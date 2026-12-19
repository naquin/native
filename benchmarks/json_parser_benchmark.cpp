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

#include "native/json/parser.h"

#include <benchmark/benchmark.h>

#include <sstream>
#include <string>

#if defined(RAPID_JSON)
#include "rapidjson/reader.h"
#endif

class JsonParserBenchmark : public benchmark::Fixture {
public:
    void SetUp(const ::benchmark::State&) override {
        text_ = load_benchmark_sample_json();
    }

protected:
    std::string text_;
};

BENCHMARK_F(JsonParserBenchmark, ParseStringEmptyHandler)
(benchmark::State& state) {
    native::json::parser parser;
    native::json::handler<> handler;
    for (auto _ : state) {
        parser.parse(text_, handler);
        benchmark::DoNotOptimize(handler);
    }
}

BENCHMARK_F(JsonParserBenchmark, ParseIteratorEmptyHandler)
(benchmark::State& state) {
    native::json::parser parser;
    native::json::handler<> handler;
    for (auto _ : state) {
        parser.parse(text_.cbegin(), text_.cend(), handler);
        benchmark::DoNotOptimize(handler);
    }
}

BENCHMARK_F(JsonParserBenchmark, ParseRawStringEmptyHandler)
(benchmark::State& state) {
    native::json::parser parser;
    native::json::handler<> handler;
    for (auto _ : state) {
        parser.parse(text_.c_str(), text_.size(), handler);
        benchmark::DoNotOptimize(handler);
    }
}

BENCHMARK_F(JsonParserBenchmark, ParseStreamEmptyHandler)
(benchmark::State& state) {
    native::json::parser parser;
    native::json::handler<> handler;
    for (auto _ : state) {
        std::istringstream istr(text_);
        parser.parse_stream(istr, handler);
        benchmark::DoNotOptimize(handler);
    }
}

#if defined(RAPID_JSON)
BENCHMARK_F(JsonParserBenchmark, RapidJsonParseStringEmptyHandler)
(benchmark::State& state) {
    for (auto _ : state) {
        rapidjson::BaseReaderHandler<> h;
        rapidjson::Reader reader;
        rapidjson::StringStream s(text_.c_str());
        reader.Parse<0>(s, h);
        benchmark::DoNotOptimize(h);
    }
}
#endif
