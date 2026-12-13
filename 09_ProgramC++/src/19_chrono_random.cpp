// Topic 19 - <chrono> and <random>
// --------------------------------
// chrono:
//   - durations with units in the type: 1500ms + 2s == 3500ms (no unit mix-ups)
//   - clocks: steady_clock for measuring intervals (never jumps), system_clock for wall time
//   - duration_cast to convert, literals 10ms / 2s / 1h (using namespace std::chrono_literals)
// random:
//   - rand() is weak; use an engine + a distribution
//   - std::mt19937 is fast and reproducible with a seed (tests, simulations) - NOT for security
//   - std::random_device may use hardware entropy; for keys use the OS CSPRNG (see Cryptography/)
#include "topics.hpp"

#include <chrono>
#include <map>
#include <random>
#include <thread>

void topic_19_chrono_random() {
    using learn::sub;
    using namespace std::chrono_literals;
    learn::title("19 chrono and random");

    sub("durations are typed");
    auto total = 1500ms + 2s;
    auto secs = std::chrono::duration_cast<std::chrono::seconds>(total);
    std::cout << "  1500ms + 2s = " << total.count() << " ms = " << secs.count() << " s (truncated)\n";
    EXPECT(total == 3500ms && secs == 3s);

    sub("measure elapsed time with steady_clock");
    auto start = std::chrono::steady_clock::now();
    std::this_thread::sleep_for(20ms);
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
    std::cout << "  slept ~" << elapsed.count() << " ms\n";
    EXPECT(elapsed >= 20ms);

    sub("reproducible random numbers with a seed");
    std::mt19937 a(42), b(42);
    std::uniform_int_distribution<int> dice(1, 6);
    bool same = true;
    for (int i = 0; i < 10; ++i) same = same && dice(a) == dice(b);
    EXPECT(same);

    sub("distribution shape");
    std::mt19937 gen(7);
    std::normal_distribution<double> noise(0.0, 1.0);
    int within_one_sigma = 0;
    for (int i = 0; i < 10000; ++i) if (std::abs(noise(gen)) < 1.0) ++within_one_sigma;
    std::cout << "  normal(0,1): " << within_one_sigma / 100.0 << "% within 1 sigma (expect ~68%)\n";
    EXPECT(within_one_sigma > 6600 && within_one_sigma < 7000);

    sub("random_device");
    std::random_device rd;
    std::cout << "  random_device entropy estimate: " << rd.entropy() << " (0 can mean 'unknown')\n";
}
