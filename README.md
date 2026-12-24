# NAMS Defender Daemon (POC)

## Contents

- [Introduction](#toc-introduction)
- [Build and test](#toc-build-and-test)
  - [Fedora Linux 44](#toc-fedora-linux-44)
  - [Install](#toc-install)
- [Run the daemon](#toc-run-the-daemon)
- [XML configuration](#toc-xml-configuration)
  - [Logger options](#toc-logger-options)
  - [SIP processor and listeners](#toc-sip-processor-and-listeners)
- [Project layout](#toc-project-layout)

<a name="toc-introduction"></a>

## Introduction

NAMS Defender is a proof-of-concept SIP INVITE filtering daemon originally planned for the NAMS Firefly CS communication platform. The intended application is to inspect inbound SIP INVITE requests and decide whether to allow or reject a call.

This repository is a prototype, not a production-ready filtering service. The SIP decision logic is incomplete; the current processing path returns `503 Service Unavailable` as a placeholder. Database configuration is reserved for future work and is not currently used.

<a name="toc-build-and-test"></a>

## Build and test

<a name="toc-fedora-linux-44"></a>

### Fedora Linux 44

The project uses GNU Autotools, requires a C++23-capable compiler and Boost 1.83 or newer. The default build also compiles the spdlog comparison benchmark.

Install the Fedora packages:

```sh
sudo dnf install gcc-c++ make autoconf automake libtool autoconf-archive \
    boost-devel boost-program-options boost-test spdlog-devel
```

Doxygen output is optional. To build it, also install `doxygen` and `graphviz`.

A Git checkout may not include generated Autotools files. Bootstrap them from the repository root:

```sh
aclocal
libtoolize
autoheader
automake --add-missing
autoconf
```

Then use an out-of-tree build. These options use Fedora's usual `/usr` and `/etc` layout and skip optional documentation generation:

```sh
mkdir -p build
cd build
../configure --prefix=/usr --sysconfdir=/etc --localstatedir=/var \
    --disable-doxygen-doc --disable-doxygen-dot
make -j4
make check
```

`make check` runs all 12 Boost.Test executables, including high-volume multithreaded and multi-process logger stress tests (`UnitTest-6` and `UnitTest-7`); allow time for the full suite. To build and run one test executable instead:

```sh
make -C test test-8
```

To run a single test case after building it:

```sh
./test/unit-test-8 --run_test=Defender_Common_UnitTest_8/test_case_1
```

To generate the Doxygen documentation, configure without `--disable-doxygen-doc` and `--disable-doxygen-dot`, then run `make doxygen-doc`.

<a name="toc-install"></a>

### Install

For a local staged install, from the build directory use:

```sh
make install DESTDIR="$PWD/stage"
```

The systemd unit and packaged configuration use the configured `sysconfdir` and `localstatedir`. With the Fedora command above, the standard service configuration is:

`/etc/nams/defenderd/xml.cfg.d/defenderd.xml.cfg`

The service unit passes this path explicitly to `defenderd`. The compiled-in CLI default uses the same path.

<a name="toc-run-the-daemon"></a>

## Run the daemon

The command-line options are:

| Option                 | Description                                                                                    |
|------------------------|------------------------------------------------------------------------------------------------|
| `-h`, `--help`         | Show help.                                                                                     |
| `-v`, `--version`      | Show the version.                                                                              |
| `-c`, `--config`       | XML configuration file; defaults to `<sysconfdir>/nams/defenderd/xml.cfg.d/defenderd.xml.cfg`. |
| `-p`, `--pid`          | PID file; defaults to `<localstatedir>/run/nams/defenderd/defenderd.pid`.                      |
| `-n`, `--no-daemonize` | Run in the foreground. In this mode a PID file is not required.                                |

A foreground run is useful for local debugging, for example:

```sh
./src/defenderd --no-daemonize \
    --config /etc/nams/defenderd/xml.cfg.d/defenderd.xml.cfg
```

The application handles `SIGTERM`; `SIGINT` is handled in foreground mode. The systemd unit, init script, and tmpfiles configuration are generated from templates under `systemd/`, `etc/`, and `tmpfiles.d/`.

<a name="toc-xml-configuration"></a>

## XML configuration

The installed sample configuration is under `<sysconfdir>/nams/defenderd/xml.cfg.d/defenderd.xml.cfg`. The top-level XML element is `<defender>`; it may contain `<logger>`, `<sip-processor>`, and `<db-connection>` elements.

Example:

```xml
<defender>
  <logger
      id="defenderd"
      type="file"
      truncate="n"
      clock="n"
      local_time="y"
      thread_id="y"
      priority="INFO"
      sh_mem_segment_name="defender-sh-mem-segment"
      msg_length="1024"
      queue_size="131072"
      flush_period="500"
      stop_signal="15"
      cpu_afinity="parent-process-inherited"
      idle_period="16">/var/log/nams/defenderd/defenderd.log</logger>
  <sip-processor number="6" buffer_length="2048" buffer_pool_size="64"
                  timeout="5000000" read_buffer="134217728">
    <listener ipv4="127.0.0.1" port="5060" protocol="udp"/>
    <listener ipv4="127.0.0.1" port="5060" protocol="tcp"/>
  </sip-processor>
  <db-connection>postgresql://user:password@localhost/database</db-connection>
</defender>
```

The database connection element is currently unused. Change the example credentials before using the XML elsewhere; do not put real secrets in a checked-in configuration.

<a name="toc-logger-options"></a>

### Logger options

`ForkedLog` is the project's asynchronous logger. The application process formats and publishes records into a shared-memory queue; a separate consumer process writes them to a file, `stdout`, or `stderr`.

- `id` is the application/source label.
- `type` selects `file`, `stdout`, or `stderr`. For `file`, the text inside `<logger>` is the destination path.
- `truncate` accepts `y` or `n`; `n` appends to the file.
- `clock` accepts `y` for seconds and nanoseconds since the Epoch, or `n` for a human-readable timestamp.
- `local_time` selects local time (`y`) or UTC (`n`) for human-readable timestamps.
- `thread_id` includes the source thread ID when set to `y`.
- `priority` sets the most verbose enabled level: `DEBUG`, `INFO`, `NOTICE`, `WARN`, `ERROR`, `CRIT`, `ALERT`, `FATAL`, or `EMERG`. `PROD` is also accepted and selects the production mode at `ERROR` level.
- `sh_mem_segment_name` names the interprocess shared-memory segment. It must not collide with another running logger instance.
- `msg_length` selects a message buffer size. Supported values are `128`, `256`, `512`, `1024`, `2048`, `4096`, and `8198`; oversized messages are truncated.
- `queue_size` is the number of queue slots and must be a power of two.
- `flush_period` is the consumer polling period in microseconds.
- `stop_signal` is the signal used to stop the consumer process.
- `cpu_afinity` selects `parent-process-inherited`, `any-apart-parent`, or `preset`. The spelling `cpu_afinity` is the configuration key currently expected by the parser; keep it as written. With `preset`, provide a comma-separated `cpus` attribute.
- `idle_period` sets how many empty polling cycles occur before the consumer forces a flush.
- `cpus` is a comma-separated list of CPU IDs; it is required when `cpu_afinity="preset"`.

The required logger attributes are `id`, `type`, `priority`, and `sh_mem_segment_name`. If omitted, optional values default to append mode (`truncate="n"`), epoch clock (`clock="y"`), UTC (`local_time="n"`), no thread ID (`thread_id="n"`), message buffer 128 bytes, queue size 4096, flush period 2,000,000 microseconds, stop signal `SIGUSR1`, inherited CPU affinity, and `idle_period=16`. For `type="file"`, the logger element must contain the destination path.

The queue and output are in memory/buffers, not a durable journal. Records that have not reached the destination may be lost if the consumer or host fails. The design uses one producer root per shared-memory segment: the producer PID stored in the segment is fixed when the logger is created. After `fork()`, child processes inherit the logger and can publish messages into the same shared-memory queue without involving the parent process (this is used by the daemonization flow and is exercised by `test/UnitTest-7.cpp` with multiple forked producer processes). Known limitation: in this multi-process producer mode, messages are attributed to the root producer PID recorded in the segment, not to the actual sender process PID; this limitation may be addressed in a future revision. Multiple logging threads within one producer process are also exercised by the tests. The logger API must not be called from a POSIX signal handler: `logvat` uses `vsnprintf`, exceptions/C++ runtime paths, and the MPMC queue operations are not reentrant if a signal interrupts a producer mid-publish. `SIGTERM`/`SIGINT` are handled via `boost::asio::signal_set`, and those completion handlers run in normal thread context where ordinary logger calls are allowed. Crash-signal diagnostics, if ever needed, require a separate async-signal-safe primitive (for example, a self-pipe/eventfd notification or a preformatted `write()`), not the printf-style logger API.

Shared-memory queue slots follow a strict lifecycle: free, reserved by a producer, populated, or held by the consumer while flushing; each slot is in exactly one state at a time. If a producer cannot publish a reserved message, it returns the slot to the free queue and increments the shared dropped-messages counter. If a slot cannot be returned or released, the segment is marked as broken, the consumer stops flushing (and exits if it failed to release a slot), and the logger degrades to silent mode; messages are not recovered and the application must be restarted (the consumer is not restarted on the fly). A producer crash between reserving and publishing a slot loses at most one slot per producer thread; a consumer crash between taking and releasing a slot loses at most one slot plus already extracted but not yet flushed messages. `droppedMessages()` and `segmentError()` expose the shared counter and broken-segment flag.

If the daemon exits abnormally, its shared-memory segment may remain under `/dev/shm`. Identify the exact segment and verify that no process is using it before removing it; never remove a segment while the daemon or its consumer is running.

<a name="toc-sip-processor-and-listeners"></a>

### SIP processor and listeners

- `number` is the number of SIP processor threads.
- `buffer_length` is the packet/message buffer size in bytes; received data must fit.
- `buffer_pool_size` is the pool size for receive/send buffers.
- `timeout` is a timeout in microseconds.
- `read_buffer` is the socket receive-buffer size in bytes.
- Each `<listener>` specifies an IPv4 address, port, and `udp` or `tcp` transport.

<a name="toc-project-layout"></a>

## Project layout

- `src/DefenderdMain.cpp` is the daemon entry point; `src/Makefile.am` builds `defenderd` and the static `libdefender` library.
- `include/Defender/Common/Impl/ForkedLogBase.h` and `include/Defender/Common/MPMCBoundedQueue.h` contain the core ForkedLog and shared-memory queue implementation.
- `test/` contains the Boost.Test programs; `bench/` contains logger benchmarks, including a comparison with spdlog.
- `systemd/`, `etc/`, and `tmpfiles.d/` contain service and installation templates.
