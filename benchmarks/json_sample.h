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

#ifndef NATIVE_JSON_SAMPLE_H__
#define NATIVE_JSON_SAMPLE_H__

#include <fstream>
#include <stdexcept>
#include <string>

#ifndef NATIVE_BENCHMARK_SAMPLE_JSON
#define NATIVE_BENCHMARK_SAMPLE_JSON "sample.json"
#endif

inline std::string load_benchmark_sample_json() {
  const char* path = NATIVE_BENCHMARK_SAMPLE_JSON;
  std::ifstream istr(path, std::ios::binary);
  if (!istr) {
    throw std::runtime_error(
        std::string("failed to open benchmark sample JSON: ") + path);
  }

  istr.seekg(0, std::ios::end);
  const auto size = istr.tellg();
  if (size < 0) {
    throw std::runtime_error(
        std::string("failed to size benchmark sample JSON: ") + path);
  }

  std::string text;
  text.resize(static_cast<std::size_t>(size));
  istr.seekg(0, std::ios::beg);
  istr.read(&text[0], size);
  return text;
}

#endif
