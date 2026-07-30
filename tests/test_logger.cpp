// tests/test_logger.cpp
// A dependency-free test harness (no external framework needed — keeps the
// build simple and portable). Each test is a function that asserts and reports.
#include "logengine/logger.hpp"
#include "logengine/level.hpp"

#include <cassert>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace {

int tests_run = 0;
int tests_passed = 0;

void check(bool condition, const std::string& name) {
    ++tests_run;
    if (condition) {
        ++tests_passed;
        std::cout << "  [PASS] " << name << "\n";
    } else {
        std::cout << "  [FAIL] " << name << "\n";
    }
}

// Count the lines in a file (each log message is one line).
long count_lines(const std::string& path) {
    std::ifstream f(path);
    long n = 0;
    std::string line;
    while (std::getline(f, line)) ++n;
    return n;
}

// 1. Level filtering: messages below the threshold must be dropped.
void test_level_filtering() {
    const std::string path = "test_filter.log";
    std::remove(path.c_str());
    {
        logengine::Logger logger(path, logengine::Level::Warn);
        logger.info("this should be dropped");   // below Warn
        logger.debug("this too");                // below Warn
        logger.warn("this should be kept");      // >= Warn
        logger.error("this too");                // >= Warn
    }  // destructor flushes
    check(count_lines(path) == 2, "level filtering keeps only >= threshold");
    std::remove(path.c_str());
}

// 2. All messages written: nothing lost between enqueue and flush.
void test_no_messages_lost() {
    const std::string path = "test_count.log";
    std::remove(path.c_str());
    const int N = 1000;
    {
        logengine::Logger logger(path, logengine::Level::Trace);
        for (int i = 0; i < N; ++i) logger.info("msg " + std::to_string(i));
    }
    check(count_lines(path) == N, "all 1000 messages are flushed on shutdown");
    std::remove(path.c_str());
}

// 3. Thread safety: heavy concurrent logging still writes every line intact.
void test_concurrent_logging() {
    const std::string path = "test_concurrent.log";
    std::remove(path.c_str());
    const int threads = 8;
    const int per_thread = 500;
    {
        logengine::Logger logger(path, logengine::Level::Trace);
        std::vector<std::thread> pool;
        for (int t = 0; t < threads; ++t) {
            pool.emplace_back([&logger, t, per_thread] {
                for (int i = 0; i < per_thread; ++i)
                    logger.info("t" + std::to_string(t) + "-" + std::to_string(i));
            });
        }
        for (auto& th : pool) th.join();
    }
    check(count_lines(path) == threads * per_thread,
          "8 threads x 500 messages all written (no races)");
    std::remove(path.c_str());
}

// 4. Level->string conversion is correct.
void test_level_strings() {
    using logengine::Level;
    using logengine::to_string;
    bool ok = to_string(Level::Info) == "INFO " &&
              to_string(Level::Error) == "ERROR" &&
              to_string(Level::Fatal) == "FATAL";
    check(ok, "level-to-string conversion is correct");
}

}  // namespace

int main() {
    std::cout << "Running logengine tests...\n";
    test_level_filtering();
    test_no_messages_lost();
    test_concurrent_logging();
    test_level_strings();

    std::cout << "\n" << tests_passed << "/" << tests_run << " tests passed\n";
    // Non-zero exit on failure so CI catches it.
    return (tests_passed == tests_run) ? 0 : 1;
}
