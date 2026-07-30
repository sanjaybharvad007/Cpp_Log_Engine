// logger.cpp — implementation of the async, thread-safe Logger.
#include "logengine/logger.hpp"

#include <chrono>
#include <iomanip>
#include <sstream>

namespace logengine {

Logger::Logger(const std::string& filename, Level min_level)
    : out_(filename, std::ios::app), min_level_(min_level) {
    // Launch the background writer thread. From here on, log() just enqueues.
    worker_ = std::thread(&Logger::process_queue, this);
}

Logger::~Logger() {
    // Signal shutdown and wake the writer so it can drain and exit.
    running_.store(false);
    cv_.notify_all();
    if (worker_.joinable()) {
        worker_.join();  // wait for all queued messages to be flushed
    }
}

void Logger::log(Level level, const std::string& message) {
    // Cheap early-out: if below threshold, do nothing (no lock, no alloc).
    if (static_cast<int>(level) < static_cast<int>(min_level_)) {
        return;
    }
    std::string formatted = format(level, message);
    {
        // Critical section: only the queue push is guarded, keeping the lock
        // held for as short a time as possible (formatting happened above).
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push(std::move(formatted));
    }
    cv_.notify_one();  // wake the writer
}

void Logger::process_queue() {
    // The single consumer. It batches: drain everything available, write it,
    // then flush once — far fewer syscalls than flushing per message.
    while (true) {
        std::queue<std::string> local;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            // Sleep until there's work OR we're shutting down.
            cv_.wait(lock, [this] { return !queue_.empty() || !running_.load(); });

            // Swap the shared queue out under the lock, then release it fast.
            std::swap(local, queue_);

            // If we're shutting down and nothing's left, exit.
            if (local.empty() && !running_.load()) {
                break;
            }
        }

        // Write the batch WITHOUT holding the lock (I/O is slow; don't block
        // other threads that want to enqueue).
        while (!local.empty()) {
            out_ << local.front() << '\n';
            local.pop();
            written_.fetch_add(1, std::memory_order_relaxed);
        }
        out_.flush();
    }
}

std::string Logger::format(Level level, const std::string& message) const {
    using namespace std::chrono;
    auto now = system_clock::now();
    auto t = system_clock::to_time_t(now);
    auto ms = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;

    std::ostringstream oss;
    std::tm tm_buf{};
    localtime_r(&t, &tm_buf);
    oss << std::put_time(&tm_buf, "%Y-%m-%d %H:%M:%S")
        << '.' << std::setfill('0') << std::setw(3) << ms.count()
        << " [" << to_string(level) << "] " << message;
    return oss.str();
}

}  // namespace logengine
