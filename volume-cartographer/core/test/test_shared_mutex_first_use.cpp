// The normal-grid cache, the patch's location cache and others are guarded by std::shared_mutex,
// which on Windows is the read-write lock of the MinGW threads library that ships with VC3D.
// Before 14.0.0.r757 that library let in threads taking a new lock at the same moment (mingw-w64
// ticket 1044), which crashed vc_grow_seg_from_seed. This checks the library the tools run with.
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <atomic>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <vector>

TEST_CASE("a new std::shared_mutex admits one writer when several threads take it first together")
{
    constexpr int workers = 4;
    constexpr int rounds = 500;
    std::vector<std::shared_mutex> locks(rounds);
    std::atomic<int> arrived{0}, inside{0}, together{0};
    std::vector<std::thread> threads;
    for (int worker = 0; worker < workers; ++worker) {
        threads.emplace_back([&] {
            for (int round = 0; round < rounds; ++round) {
                arrived.fetch_add(1);
                while (arrived.load() < workers * (round + 1)) {}
                std::unique_lock<std::shared_mutex> lock(locks[round]);
                if (inside.fetch_add(1) != 0) together.fetch_add(1);
                for (volatile int work = 0; work < 5000; work = work + 1) {}
                inside.fetch_sub(1);
            }
        });
    }
    for (auto& thread : threads) thread.join();
    CHECK(together.load() == 0);
}
