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

#include "test.h"

#include "native/istring.h"
#include "native/string_builder.h"
#include "native/string_slice.h"

#include <atomic>
#include <cstdint>
#include <string>
#include <thread>
#include <vector>

using namespace native;

namespace {

constexpr int kThreads = 8;
constexpr int kIters = 2000;

// Gate so worker threads actually contend after everyone is ready.
class barrier_gate
{
public:
    explicit barrier_gate(int count)
        : _count(count)
        , _waiting(0)
        , _go(false)
    {
    }

    void arrive_and_wait()
    {
        if (_waiting.fetch_add(1) + 1 == _count)
        {
            _go.store(true, std::memory_order_release);
        }
        else
        {
            while (!_go.load(std::memory_order_acquire))
            {
                std::this_thread::yield();
            }
        }
    }

private:
    const int _count;
    std::atomic<int> _waiting;
    std::atomic<bool> _go;
};

istring make_dynamic(const char* prefix, int n)
{
    string_builder sb;
    sb << prefix;
    for (int i = 0; i < n; ++i)
    {
        sb << 'x';
    }
    // Force heap/dynamic storage (longer than small-string max).
    sb << "____pad_to_force_dynamic_storage____";
    return sb.str();
}

} // namespace

TEST(concurrency, shared_istring_copy_read_compare_destroy)
{
    const istring small_src("short");
    const istring static_src = istring::literal("static-literal-value");
    const istring dynamic_src = make_dynamic("dyn-", 64);

    barrier_gate gate(kThreads);
    std::atomic<int> failures{0};

    auto worker = [&](int id) {
        gate.arrive_and_wait();
        for (int i = 0; i < kIters; ++i)
        {
            istring a = small_src;
            istring b = static_src;
            istring c = dynamic_src;

            if (a != "short")
            {
                failures.fetch_add(1);
            }
            if (b != static_src)
            {
                failures.fetch_add(1);
            }
            if (c != dynamic_src)
            {
                failures.fetch_add(1);
            }
            if (!(a < b || a == b || a > b))
            {
                failures.fetch_add(1);
            }

            istring moved = std::move(a);
            if (moved != "short")
            {
                failures.fetch_add(1);
            }
            // moved-from must remain usable
            a = istring("reset");
            if (a != "reset")
            {
                failures.fetch_add(1);
            }

            (void)id;
        }
    };

    std::vector<std::thread> threads;
    threads.reserve(kThreads);
    for (int t = 0; t < kThreads; ++t)
    {
        threads.emplace_back(worker, t);
    }
    for (auto& th : threads)
    {
        th.join();
    }
    EXPECT_EQ(0, failures.load());
}

TEST(concurrency, concurrent_hash_caching)
{
    const istring small_src("hashme");
    const istring static_src = istring::literal("literal-hash-target");
    const istring dynamic_src = make_dynamic("hash-dyn-", 80);

    const std::size_t small_expected = small_src.hash();
    const std::size_t static_expected = static_src.hash();
    const std::size_t dynamic_expected = dynamic_src.hash();

    // Fresh copies so cache may still be cold on some instances.
    istring small_shared = small_src;
    istring static_shared = static_src;
    istring dynamic_shared = dynamic_src;

    barrier_gate gate(kThreads);
    std::atomic<int> failures{0};

    auto worker = [&]() {
        gate.arrive_and_wait();
        for (int i = 0; i < kIters; ++i)
        {
            if (small_shared.hash() != small_expected)
            {
                failures.fetch_add(1);
            }
            if (static_shared.hash() != static_expected)
            {
                failures.fetch_add(1);
            }
            if (dynamic_shared.hash() != dynamic_expected)
            {
                failures.fetch_add(1);
            }

            // Also hammer freshly copied instances (exercises small/dynamic cache).
            istring local_small = small_src;
            istring local_dynamic = dynamic_src;
            if (local_small.hash() != small_expected)
            {
                failures.fetch_add(1);
            }
            if (local_dynamic.hash() != dynamic_expected)
            {
                failures.fetch_add(1);
            }
        }
    };

    std::vector<std::thread> threads;
    threads.reserve(kThreads);
    for (int t = 0; t < kThreads; ++t)
    {
        threads.emplace_back(worker);
    }
    for (auto& th : threads)
    {
        th.join();
    }
    EXPECT_EQ(0, failures.load());
}

TEST(concurrency, string_builder_handoff_and_slice_reads)
{
    // Immutable strings published once before threads start — safe to share
    // by copy across threads. Each worker also builds/handoffs locally.
    std::vector<istring> published;
    published.reserve(static_cast<std::size_t>(kThreads));
    for (int t = 0; t < kThreads; ++t)
    {
        string_builder sb;
        sb << "thread-" << t << "-payload-long-enough-for-dynamic-storage";
        published.push_back(sb.str());
    }

    barrier_gate gate(kThreads);
    std::atomic<int> failures{0};

    auto worker = [&](int id) {
        gate.arrive_and_wait();
        for (int i = 0; i < kIters / 10; ++i)
        {
            string_builder sb;
            sb << "local-" << id << "-iter-" << i
               << "-payload-long-enough-for-dynamic";
            istring local = sb.str();
            if (local.empty() || local.find("local-") != 0)
            {
                failures.fetch_add(1);
            }

            // Concurrent copies + slice reads over shared immutable istrings.
            for (int other = 0; other < kThreads; ++other)
            {
                istring shared = published[static_cast<std::size_t>(other)];
                string_slice slice(shared);
                if (slice.size() != shared.size())
                {
                    failures.fetch_add(1);
                }
                if (slice.empty() || slice[0] != 't')
                {
                    failures.fetch_add(1);
                }
                if (std::string(slice.data(), slice.size()) !=
                    std::string(shared.data(), shared.size()))
                {
                    failures.fetch_add(1);
                }
            }
        }
    };

    std::vector<std::thread> threads;
    threads.reserve(kThreads);
    for (int t = 0; t < kThreads; ++t)
    {
        threads.emplace_back(worker, t);
    }
    for (auto& th : threads)
    {
        th.join();
    }
    EXPECT_EQ(0, failures.load());
}

TEST(concurrency, refcount_stress_with_barrier)
{
    const istring shared = make_dynamic("refcount-", 128);
    const istring expected = make_dynamic("refcount-", 128);
    barrier_gate gate(kThreads);
    std::atomic<std::uint64_t> ops{0};
    std::atomic<int> failures{0};

    auto worker = [&]() {
        gate.arrive_and_wait();
        for (int i = 0; i < kIters; ++i)
        {
            {
                istring a = shared;
                istring b = a;
                istring c = b;
                if (c != shared)
                {
                    failures.fetch_add(1);
                }
                ops.fetch_add(3, std::memory_order_relaxed);
            }
            {
                istring tmp = shared;
                istring moved = std::move(tmp);
                if (moved != shared)
                {
                    failures.fetch_add(1);
                }
                ops.fetch_add(1, std::memory_order_relaxed);
            }
        }
    };

    std::vector<std::thread> threads;
    threads.reserve(kThreads);
    for (int t = 0; t < kThreads; ++t)
    {
        threads.emplace_back(worker);
    }
    for (auto& th : threads)
    {
        th.join();
    }

    // Shared original still usable after mass copy/move/destroy traffic.
    EXPECT_EQ(0, failures.load());
    EXPECT_FALSE(shared.empty());
    EXPECT_EQ(expected, shared);
    EXPECT_GE(ops.load(), static_cast<std::uint64_t>(kThreads) * kIters);
}
