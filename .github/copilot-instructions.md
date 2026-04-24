# Copilot instructions for nams.defender

Purpose

Short, actionable guidance for Copilot/CLI sessions working on this repository.

Build / test / lint (explicit commands)

- Bootstrap (if building from a git checkout):
  - aclocal
  - libtoolize
  - autoheader
  - automake --add-missing
  - autoconf

- Standard (primary/autotools build):
  - ./configure && make
  - Run all packaged tests: make check
  - Run a single test (build+run one test):
    - make -C test unit-test-3  # build only unit-test-3
    - ./test/unit-test-3        # run the binary directly
  - Install: make install (or: make install DESTDIR=/tmp/stage)

- Lint/static analysis: no repository-included linter. The codebase enables many compiler warnings via AX_* macros; run with CXXFLAGS=-Wextra or use cppcheck/clang-tidy manually.

- CMake: this repository does not use CMake for the primary Linux build. Any CMake files present are historical or Windows-oriented and should be ignored for standard development. Top-level Autotools (./configure && make) is the canonical build on Linux.

High-level architecture (big picture)

- Purpose: a SIP INVITE filtering daemon (NAMS Defender) that accepts network requests and decides to allow/reject calls.
- Core components (src/):
  - DefenderdMain / DefenderApp* — top-level daemon and TCP/UDP frontends
  - SIPProcessor, UDPPacketCollector, SIPParserUnit, SIPMessages — SIP parsing and processing pipeline
  - MemoryPoolUnit, Utils — performance helpers
  - ForkedLog / fast logger — asynchronous split-producer/consumer logger (shared memory queue)
  - libdefender (static library produced by src/), final daemon binary `defenderd`
- Configuration: XML config under /etc/nams/defenderd/xml.cfg.d/defenderd.xml.cfg (see README example). Key tags: <defender>/<logger>, <defender>/<sip-processor>, <defender>/<db-connection>.
- Packaging and integration: etc/, systemd/, tmpfiles.d/ contain packaging/system integration artifacts.
- Tests: test/ contains Boost.UnitTest-based noinst executables named unit-test-N.

Key conventions and patterns (repository-specific)

- Primary build system: GNU Autotools (configure, automake, libtool). When editing build scripts run the bootstrap sequence above.
- Boost is a first-class dependency (ASIO, Program Options, Filesystem, Unit Test). configure.ac uses AX_* macros to detect and require Boost features.

- MemoryPoolUnit: a thin wrapper around std::pmr::unsynchronized_pool_resource. It follows std::pmr behavior: deallocating the same pointer twice or attempting repeated release is undefined behavior (UB). Do not implement logic that relies on repeated deallocation being safe; instead ensure single ownership and proper release semantics.
- Tests are built as noinst_PROGRAMS (not installed); run them from test/ after building.
- Shared-memory logging: default segment name defender-sh-mem-segment; the README notes the segment may persist in /dev/shm after abnormal shutdown—remove only when daemon not running.
- Buffer/size tuning: many runtime parameters are configured via XML (buffer_length, buffer_pool_size, read_buffer, timeout). When debugging performance/configuration issues, edit the XML and restart the daemon (or run non-daemonized with -n for interactive runs).
- Naming: library libdefender.la and binary defenderd; unit tests are unit-test-<N>.
- Top-level ./configure is the canonical build for this repo on Linux; ignore any CMake files for standard development workflows.

Existing AI-assistant config files

- No CLAUDE.md, .cursorrules, AGENTS.md, AIDER_CONVENTIONS.md, .windsurfrules, or similar files were found. This file should be the canonical Copilot guidance for this repo.

Editing/build notes for Copilot sessions

- When changing configure.ac / Makefile.am or m4 macros, include the autotools bootstrap commands above; ensure versioning files under version/ are updated consistently.
- Use make -C test unit-test-N to build a single test quickly; run the test binary directly to avoid running the whole suite.
- Avoid attempting to build the CMake subproject unless VCPKG_ROOT and Windows VC environment is available.

If you want adjustments or coverage of other areas (packaging, systemd unit examples, or mapping specific source files to functionality), say which area to expand.
