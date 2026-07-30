// logengine/logger.hpp
// --------------------
// The public interface of the logging engine.
//
// Design goals (the "systems programming" part worth understanding):
//   1. THREAD-SAFE  — many threads can log at once without corrupting output.
//   2. ASYNCHRONOUS — logging threads drop their message into a queue and keep
//      working; a single background thread does the slow disk I/O. This keeps
//      the hot path fast (callers aren't blocked on file writes).
//   3. BUFFERED     — the background thread batches writes to reduce syscalls.
//
// This mirrors how real logging libraries (spdlog, glog) are built.
#pragma once

#include <atomic>
#include <condition_variable>
#include <fstream>
#include <mutex>
#include <queue>
#include <string>
#include <thread>

#include "logengine/level.hpp"

namespace logengine {

class Logger {
public:
    // Create a logger writing to `filename`. Only messages at or above
    // `min_level` are recorded. Starts the background writer thread.
    explicit Logger(const std::string& filename, Level min_level = Level::Info);

    // Flushes remaining messages and stops the background thread cleanly.
    ~Logger();

    // Non-copyable: a logger owns a file handle and a thread.
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    // Log a message at a given level. Safe to call from any thread.
    void log(Level level, const std::string& message);

    // Convenience wrappers.
    void trace(const std::string& m) { log(Level::Trace, m); }
    void debug(const std::string& m) { log(Level::Debug, m); }
    void info(const std::string& m)  { log(Level::Info,  m); }
    void warn(const std::string& m)  { log(Level::Warn,  m); }
    void error(const std::string& m) { log(Level::Error, m); }
    void fatal(const std::string& m) { log(Level::Fatal, m); }

    // Number of messages actually written so far (for tests/benchmarks).
    std::uint64_t written() const noexcept { return written_.load(); }

private:
    // The background thread's main loop: pull messages, write them, repeat.
    void process_queue();

    // Format one message with a timestamp + level prefix.
    std::string format(Level level, const std::string& message) const;

    std::ofstream out_;
    Level min_level_;

    // --- Concurrency machinery ---
    std::queue<std::string> queue_;      // messages waiting to be written
    std::mutex mutex_;                   // guards the queue
    std::condition_variable cv_;         // wakes the writer when work arrives
    std::thread worker_;                 // the single background writer
    std::atomic<bool> running_{true};    // signals shutdown
    std::atomic<std::uint64_t> written_{0};
};

}  // namespace logengine
