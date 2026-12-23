# Repository guidance

## Build and test

- Linux build uses GNU Autotools; `configure.ac` and `Makefile.am` are the sources of truth. Generated files (`configure`, `Makefile.in`, `Makefile`, `config.status`, `include/Defender/DefenderConfigure.h`) are not tracked—edit the source manifests, not generated output. There is no CMake build in this repository.
- The project requires C++23 and Boost 1.83+ (`configure.ac`). From a fresh Git checkout, bootstrap Autotools using the sequence in [INSTALL.md](INSTALL.md): `aclocal`, `libtoolize`, `autoheader`, `automake --add-missing`, `autoconf`. For Fedora 44 packages and build commands, see [README.md](README.md).
- Prefer an out-of-tree build to keep generated files out of the source tree:
  ```sh
  mkdir -p build && cd build
  ../configure --disable-doxygen-doc --disable-doxygen-dot
  make -j4
  make check
  ```
- To build and run one test executable, use `make -C test test-8` from the build directory. To select one Boost.Test case, run e.g. `./test/unit-test-8 --run_test=Defender_Common_UnitTest_8/test_case_1` from that directory.
- `make check` runs all 12 test executables. It includes high-volume logger stress tests (`UnitTest-6` uses producer threads; `UnitTest-7` forks processes), so the full suite can take time and emit substantial output.

## Project-specific constraints

- `src/DefenderdMain.cpp` is the daemon entry point; `src/Makefile.am` builds `src/libdefender.la` and `defenderd`. The installed service config is `<sysconfdir>/nams/defenderd/xml.cfg.d/defenderd.xml.cfg`; keep the compiled-in CLI default aligned with `systemd/Makefile.am`. The SIP application is a POC; SIP decision logic is intentionally incomplete.
- `ForkedLog` is the main experimental component: producers publish to a shared-memory queue and a separate consumer process writes to a file or stream. See `include/Defender/Common/Impl/ForkedLogBase.h` and `include/Defender/Common/MPMCBoundedQueue.h` before changing queue, fork, signal, or shutdown behavior.
- Do not assume multiple producer processes are supported just because the queue is MPMC: `test/UnitTest-7.cpp` explicitly documents a single-producer limitation. Preserve or test the intended contract when changing process behavior.
- An abnormal logger/test exit can leave its named segment in `/dev/shm`. Identify the exact segment and verify no process is using it before removing it; never clean shared memory while the daemon or consumer is active.

## Tech Stack & Build System
- **Language:** Strict C++23 (`-std=c++23`). Prefer `std::expected`, `std::span`, `std::format`, `std::print`, `std::jthread`, and `std::ranges` over legacy idioms.
- **Networking / Async:** Boost.Asio (prefer standalone/modern Asio idioms, `asio::awaitable` coroutines or clean `std::enable_shared_from_this` lifetime management).
- **Build System:** GNU Autotools (`autoconf`, `automake`, `libtool`, `GNU make`). **DO NOT** introduce CMake, Meson, or other build systems.

## Boost.Asio Specific Rules
1. **Lifetime Safety:** Always ensure object lifetime across asynchronous operations (`asio::async_read`, `async_write`, timers). Capture `self = shared_from_this()` in completion handlers or use C++20/23 coroutines (`co_await`) safely.
2. **Thread Safety:** Never access non-thread-safe I/O objects concurrently without an explicit `asio::strand`.
3. **Header Hygiene:** Define `BOOST_ASIO_NO_DEPRECATED` where possible to avoid legacy Asio interfaces. Keep Boost includes isolated to minimize compilation times.
