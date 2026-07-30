// benchmark/bench.cpp
// Measures how many messages/second the engine sustains — the headline number
// for a logging library, and proof the async design pays off.
#include "logengine/logger.hpp"

#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

int main() {
    const std::string path = "bench.log";
    std::remove(path.c_str());

    const int num_threads = 4;
    const int per_thread = 250000;
    const long total = static_cast<long>(num_threads) * per_thread;

    auto start = std::chrono::high_resolution_clock::now();
    {
        logengine::Logger logger(path, logengine::Level::Info);

        std::vector<std::thread> pool;
        for (int t = 0; t < num_threads; ++t) {
            pool.emplace_back([&logger, per_thread] {
                for (int i = 0; i < per_thread; ++i) {
                    logger.info("benchmark log line number " + std::to_string(i));
                }
            });
        }
        for (auto& th : pool) th.join();
        // Destructor flushes all remaining messages before we stop the clock.
    }
    auto end = std::chrono::high_resolution_clock::now();

    double seconds = std::chrono::duration<double>(end - start).count();
    double throughput = total / seconds;

    std::cout << "Threads      : " << num_threads << "\n";
    std::cout << "Messages     : " << total << "\n";
    std::cout << "Elapsed      : " << seconds << " s\n";
    std::cout << "Throughput   : " << static_cast<long>(throughput)
              << " messages/sec\n";

    std::remove(path.c_str());
    return 0;
}
