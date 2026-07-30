// examples/basic_usage.cpp
// Shows the logger in action, including from multiple threads at once.
#include "logengine/logger.hpp"

#include <thread>
#include <vector>

int main() {
    // Log everything Debug and above to app.log.
    logengine::Logger logger("app.log", logengine::Level::Debug);

    logger.info("Application starting up");
    logger.debug("Config loaded from disk");
    logger.warn("Cache miss, falling back to source");

    // Spawn 4 threads that all log concurrently — the logger handles the
    // synchronization, so output is never interleaved or corrupted.
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t) {
        threads.emplace_back([&logger, t] {
            for (int i = 0; i < 5; ++i) {
                logger.info("thread " + std::to_string(t) +
                            " message " + std::to_string(i));
            }
        });
    }
    for (auto& th : threads) th.join();

    logger.error("Simulated recoverable error");
    logger.info("Shutting down");

    // Destructor flushes and joins the writer thread here.
    return 0;
}
