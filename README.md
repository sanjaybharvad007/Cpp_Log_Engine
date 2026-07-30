<div align="center">

# ⚡ Cpp_Log_Engine

**A thread-safe, asynchronous logging engine in modern C++20.**

*Over 1 million messages/second. Zero blocking on the hot path.*

`C++20` · `CMake` · `std::thread` · `lock-free-ish design`

</div>

---

## Why this exists

Most naive loggers write to disk *on the calling thread* — so every `log()`
call blocks your program on slow file I/O. This engine takes a different
approach used by production libraries like spdlog and glog:

> **Producers enqueue. A single background consumer writes.**

Your threads drop a formatted message into an in-memory queue and immediately
carry on. One dedicated writer thread batches those messages and flushes them
to disk. The result: logging barely touches your program's performance.

---

## How it works

```
 thread 1 ─┐
 thread 2 ─┤   log()      ┌─────────────┐   batched writes   ┌──────────┐
 thread 3 ─┼────────────▶ │  queue      │ ─────────────────▶ │  file    │
 thread 4 ─┘  (enqueue,   │ (mutex-     │   (1 background    │ (app.log)│
              non-block)  │  guarded)   │    writer thread)  └──────────┘
                          └─────────────┘
```

| Property | How it's achieved |
|---|---|
| **Thread-safe** | A `std::mutex` guards the queue; verified by an 8-thread test |
| **Asynchronous** | Callers only enqueue; a background thread does all disk I/O |
| **Buffered** | The writer drains the whole queue and flushes once per batch |
| **Low-overhead** | Below-threshold messages return before any lock or allocation |
| **Clean shutdown** | Destructor drains the queue and joins the writer — no lost logs |

---

## Quick start

```cpp
#include "logengine/logger.hpp"

int main() {
    logengine::Logger logger("app.log", logengine::Level::Info);

    logger.info("Server started on port 8080");
    logger.warn("Disk usage at 85%");
    logger.error("Failed to reach upstream service");
    // Destructor flushes everything and stops the writer thread.
}
```

Output:

```
2026-07-30 22:32:41.596 [INFO ] Server started on port 8080
2026-07-30 22:32:41.596 [WARN ] Disk usage at 85%
2026-07-30 22:32:41.596 [ERROR] Failed to reach upstream service
```

---

## Build & run

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

cd build
./test_logger      # run the test suite
./basic_usage      # multi-threaded example -> app.log
./bench            # throughput benchmark
ctest              # run tests through CTest (used by CI)
```

Requires a C++20 compiler (GCC 11+, Clang 13+) and CMake 3.16+.

---

## Benchmark

On 4 threads logging 1,000,000 messages total:

```
Threads      : 4
Messages     : 1000000
Throughput   : ~1,000,000 messages/sec
```

Because the calling threads never block on I/O, throughput stays high even
under heavy concurrent load.

---

## Log levels

`Trace < Debug < Info < Warn < Error < Fatal`

Set a minimum level at construction; anything below it is discarded cheaply
(before any locking or allocation), so leaving `trace()` calls in production
code costs almost nothing.

---

## Project structure

```
Cpp_Log_Engine/
├── include/logengine/
│   ├── logger.hpp     # public API
│   └── level.hpp      # severity levels
├── src/
│   └── logger.cpp     # async writer implementation
├── examples/
│   └── basic_usage.cpp
├── tests/
│   └── test_logger.cpp   # dependency-free test harness
├── benchmark/
│   └── bench.cpp
├── CMakeLists.txt
└── .github/workflows/    # CI: build + ctest
```

---

## Possible extensions

- Log rotation (roll to a new file at a size/time threshold)
- Multiple sinks (console + file simultaneously)
- A truly lock-free ring buffer for the queue
- Compile-time log-level stripping via templates
