// Topic 15 - Concurrency
// ----------------------
// Concepts:
//   - std::thread runs a function in parallel; join() waits for it (always join or detach!)
//   - Data race: two threads access the same data, at least one writes, no synchronisation
//     -> undefined behaviour. Fix with std::mutex or std::atomic.
//   - std::lock_guard / std::scoped_lock: RAII locking (unlock happens automatically)
//   - std::condition_variable: wait until a condition is true (producer / consumer)
//   - std::async + std::future: run a task, get its result later
//   - Deadlock: two threads lock two mutexes in opposite order -> use std::scoped_lock(m1, m2)
//
//   Producer/consumer:
//     producer --push--> [ queue + mutex + condition_variable ] --pop--> consumer
//                           notify_one()  ---------------->  wait(lock, pred)
#include "topics.hpp"

#include <atomic>
#include <cstddef>
#include <condition_variable>
#include <future>
#include <mutex>
#include <numeric>
#include <queue>
#include <thread>
#include <vector>

namespace {
template <typename T>
class SafeQueue {
public:
    void push(T v) {
        {
            std::lock_guard lock(m_);
            q_.push(std::move(v));
        }
        cv_.notify_one();
    }
    T pop() {                                         // blocks until an item is available
        std::unique_lock lock(m_);
        cv_.wait(lock, [this] { return !q_.empty(); });
        T v = std::move(q_.front());
        q_.pop();
        return v;
    }
private:
    std::mutex m_;
    std::condition_variable cv_;
    std::queue<T> q_;
};

long long partial_sum(const std::vector<int>& v, std::size_t from, std::size_t to) {
    return std::accumulate(v.begin() + static_cast<std::ptrdiff_t>(from), v.begin() + static_cast<std::ptrdiff_t>(to), 0LL);
}
}  // namespace

void topic_15_concurrency() {
    using learn::sub;
    learn::title("15 Concurrency");

    sub("threads + mutex: a correct shared counter");
    int counter = 0;
    std::mutex m;
    std::vector<std::thread> workers;
    for (int t = 0; t < 4; ++t)
        workers.emplace_back([&] {
            for (int i = 0; i < 10000; ++i) {
                std::lock_guard lock(m);          // without this lock the result is random
                ++counter;
            }
        });
    for (auto& w : workers) w.join();
    std::cout << "  counter = " << counter << " (expected 40000)\n";
    EXPECT(counter == 40000);

    sub("atomic: lock-free counter");
    std::atomic<int> hits{0};
    {
        std::vector<std::thread> ts;
        for (int t = 0; t < 4; ++t) ts.emplace_back([&] { for (int i = 0; i < 10000; ++i) hits.fetch_add(1, std::memory_order_relaxed); });
        for (auto& t : ts) t.join();
    }
    EXPECT(hits.load() == 40000);

    sub("producer / consumer with condition_variable");
    SafeQueue<int> q;
    int received = 0;
    std::thread consumer([&] {
        for (;;) {
            int v = q.pop();
            if (v < 0) break;                     // -1 = stop signal
            received += v;
        }
    });
    for (int i = 1; i <= 100; ++i) q.push(i);
    q.push(-1);
    consumer.join();
    std::cout << "  consumer received total " << received << '\n';
    EXPECT(received == 5050);

    sub("std::async splits work across cores");
    std::vector<int> data(1'000'000, 1);
    auto half = data.size() / 2;
    auto f1 = std::async(std::launch::async, partial_sum, std::cref(data), 0, half);
    auto f2 = std::async(std::launch::async, partial_sum, std::cref(data), half, data.size());
    long long total = f1.get() + f2.get();
    std::cout << "  parallel sum = " << total << ", hardware threads = " << std::thread::hardware_concurrency() << '\n';
    EXPECT(total == 1'000'000);
}
