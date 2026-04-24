// File		:UnitTest-7.cpp
// Author	:Victor Kovalevich
// Created	:Tue Nov 10 19:01:40 2020
#define BOOST_TEST_DYN_LINK
#define BOOST_TEST_MAIN
#include "Defender/Common/ForkedLog.h"
#include <boost/test/unit_test.hpp>
#include <set>

using namespace Defender;
using namespace Defender::Common;

namespace {
const std::chrono::nanoseconds testNanoseconds(10);

const std::string sharedMemorySegmentNamePrefix = "unit-test-shared-memory-segment-";
const std::string sharedMemorySegmentName = std::format("{}{}",
                                                        sharedMemorySegmentNamePrefix,
                                                        getpid());
const std::string logSource = "unit-test-7";

const int StopSignal = SIGTERM;
const std::string hostName = "localhost";

const std::size_t Capacity = 32 * 1024;
const std::size_t Iterations = 4 * Capacity + 17731;
const std::size_t ProducerNumber = 8;

class Fixture {
public:
    inline Fixture() {
    }
};

int produceMsgs(const size_t iterations) {
    tid_t tid = getTid();
    for (std::size_t i = 0; i < iterations; i++) {
        GL_FORKED_LOG_DEBUG("debug message [%8.8lu]", i);
        GL_FORKED_LOG_INFO("info message [%8.8lu]", i);
        GL_FORKED_LOG_NOTICE("notice message [%8.8lu]", i);
        GL_FORKED_LOG_WARN("warn message [%8.8lu]", i);
        GL_FORKED_LOG_ERROR("error message [%8.8lu]", i);
        GL_FORKED_LOG_CRIT("crit message [%8.8lu]", i);
        GL_FORKED_LOG_ALERT("alert message [%8.8lu]", i);
        GL_FORKED_LOG_FATAL("fatal message [%8.8lu]", i);
        GL_FORKED_LOG_EMERG("emerg message [%8.8lu]", i);

        GL_FORKED_LOG_DEBUGT(tid, "debug message [%8.8lu]", i);
        GL_FORKED_LOG_INFOT(tid, "info message [%8.8lu]", i);
        GL_FORKED_LOG_NOTICET(tid, "notice message [%8.8lu]", i);
        GL_FORKED_LOG_WARNT(tid, "warn message [%8.8lu]", i);
        GL_FORKED_LOG_ERRORT(tid, "error message [%8.8lu]", i);
        GL_FORKED_LOG_CRITT(tid, "crit message [%8.8lu]", i);
        GL_FORKED_LOG_ALERTT(tid, "alert message [%8.8lu]", i);
        GL_FORKED_LOG_FATALT(tid, "fatal message [%8.8lu]", i);
        GL_FORKED_LOG_EMERGT(tid, "emerg message [%8.8lu]", i);

        GL_S_FORKED_LOG_DEBUG(SIGTERM, "debug message [%8.8lu]", i);
        GL_S_FORKED_LOG_INFO(SIGTERM, "info message [%8.8lu]", i);
        GL_S_FORKED_LOG_NOTICE(SIGTERM, "notice message [%8.8lu]", i);
        GL_S_FORKED_LOG_WARN(SIGTERM, "warn message [%8.8lu]", i);
        GL_S_FORKED_LOG_ERROR(SIGTERM, "error message [%8.8lu]", i);
        GL_S_FORKED_LOG_CRIT(SIGTERM, "crit message [%8.8lu]", i);
        GL_S_FORKED_LOG_ALERT(SIGTERM, "alert message [%8.8lu]", i);
        GL_S_FORKED_LOG_FATAL(SIGTERM, "fatal message [%8.8lu]", i);
        GL_S_FORKED_LOG_EMERG(SIGTERM, "emerg message [%8.8lu]", i);

        GL_S_FORKED_LOG_DEBUGT(tid, SIGTERM, "debug message [%8.8lu]", i);
        GL_S_FORKED_LOG_INFOT(tid, SIGTERM, "info message [%8.8lu]", i);
        GL_S_FORKED_LOG_NOTICET(tid, SIGTERM, "notice message [%8.8lu]", i);
        GL_S_FORKED_LOG_WARNT(tid, SIGTERM, "warn message [%8.8lu]", i);
        GL_S_FORKED_LOG_ERRORT(tid, SIGTERM, "error message [%8.8lu]", i);
        GL_S_FORKED_LOG_CRITT(tid, SIGTERM, "crit message [%8.8lu]", i);
        GL_S_FORKED_LOG_ALERTT(tid, SIGTERM, "alert message [%8.8lu]", i);
        GL_S_FORKED_LOG_FATALT(tid, SIGTERM, "fatal message [%8.8lu]", i);
        GL_S_FORKED_LOG_EMERGT(tid, SIGTERM, "emerg message [%8.8lu]", i);

        std::this_thread::sleep_for(std::chrono::microseconds(100));
    }

    return 0;
}

}  // namespace

BOOST_AUTO_TEST_SUITE(Defender_Common_UnitTest_7)

BOOST_GLOBAL_FIXTURE(Fixture);

BOOST_AUTO_TEST_CASE(test_case_1) {
    LogPriority logPriority = LogPriority::Debug;
    LogOptions logOptions;

    logOptions.set<LogOptions::OptionEnum::OptionHumanReadableTimestamp>();
    logOptions.set<LogOptions::OptionEnum::OptionLocalTime>();
    logOptions.set<LogOptions::OptionEnum::OptionFileTruncate>();
    logOptions.set<LogOptions::OptionEnum::OptionFile>();

    const std::string destination = "/tmp/forked-logger-unit-test.7.1.log";

    LogTraits logTraits(logSource, logPriority, logOptions);
    ForkedLogTraits forkedLogTraits(hostName, sharedMemorySegmentName);

    forkedLogTraits.flushPeriod_ = ForkedLogTraits::FlushPeriod_t(1);

    cleanForkedLoggerEnv(forkedLogTraits);

    IForkedLoggerWrapperSPtr_t logger = buildForkedLoggerWrapper(destination,
                                                                 logTraits,
                                                                 forkedLogTraits);
    GlobalForkedLoggerManager::set(logger);

    pid_t child = -1;

    BOOST_TEST_MESSAGE("Spawn child process (producer)");

    GL_FORKED_START_DAEMONIZE_PARENT(true);
    GL_FORKED_BECOME_MESSAGE_PRODUCER_PARENT(false);

    if ((child = fork()) < 0) {
        GL_FORKED_COMPLETE_DAEMONIZE_PARENT(true);
        GL_FORKED_BECOME_MESSAGE_PRODUCER_PARENT(true);

        BOOST_TEST_MESSAGE("ERROR: unable to spawn producer child process "
                           << "due to occurred issue ["
                           << errno << "/" << strerror(errno)
                           << "]");
        BOOST_FAIL("fork() failed");
    } else if (child == 0) {
        GL_FORKED_COMPLETE_DAEMONIZE_CHILD(false);
        GL_FORKED_BECOME_MESSAGE_PRODUCER_CHILD(true);
        //
        // Child process - producer
        exit(produceMsgs(Iterations));
    }

    int status = 0;

    if (waitpid(child, &status, 0) < 0) {
        BOOST_TEST_MESSAGE("ERROR: waitpid() has failed due to occurred issue ["
                           << errno << "/" << strerror(errno)
                           << "]");
        BOOST_FAIL("waitpid() failed");
    }

    BOOST_TEST_MESSAGE("Producer ["
                       << child
                       << "has completed posting diagnostic messages");

    GlobalForkedLoggerManager::reset();
    logger.reset();
    cleanForkedLoggerEnv(forkedLogTraits);
}

BOOST_AUTO_TEST_CASE(test_case_2) {
    LogPriority logPriority = LogPriority::Debug;
    LogOptions logOptions;

    logOptions.set<LogOptions::OptionEnum::OptionHumanReadableTimestamp>();
    logOptions.set<LogOptions::OptionEnum::OptionLocalTime>();
    logOptions.set<LogOptions::OptionEnum::OptionFileTruncate>();
    logOptions.set<LogOptions::OptionEnum::OptionFile>();

    const std::string destination = "/tmp/forked-logger-unit-test.7.2.log";

    LogTraits logTraits(logSource, logPriority, logOptions);
    ForkedLogTraits forkedLogTraits(hostName, sharedMemorySegmentName);

    forkedLogTraits.flushPeriod_ = ForkedLogTraits::FlushPeriod_t(1);

    cleanForkedLoggerEnv(forkedLogTraits);

    IForkedLoggerWrapperSPtr_t logger = buildForkedLoggerWrapper(destination,
                                                                 logTraits,
                                                                 forkedLogTraits);
    GlobalForkedLoggerManager::set(logger);

    std::set<pid_t> children;

    GL_FORKED_START_DAEMONIZE_PARENT(true);

    //
    // NOTE: spawned child processes are using the same producer pid in created
    //       messages (known limitation, Forked Logger has been designed to
    //       support just a single message producer - see test case above!
    for (std::size_t idx = 0; idx < ProducerNumber; idx++) {
        pid_t child = -1;

        BOOST_TEST_MESSAGE("Spawn ["
                           << idx
                           << "] child process (producer)");

        if ((child = fork()) < 0) {
            BOOST_TEST_MESSAGE("ERROR: unable to spawn ["
                               << idx
                               << "] producer child process due to occurred issue ["
                               << errno << "/" << strerror(errno)
                               << "]");
            BOOST_FAIL("fork() failed");
        } else if (child == 0) {
            //
            // Spawned child process does stop Message Consumer Process and keeps
            // it running
            GL_FORKED_COMPLETE_DAEMONIZE_CHILD(false);

            //
            // Child process - producer
            exit(produceMsgs(Iterations));
        }

        children.emplace(child);
    }

    while (children.empty() == false) {
        int status = -1;
        pid_t child = -1;

        if ((child = waitpid(-1, &status, 0)) < 0) {
            BOOST_TEST_MESSAGE("ERROR: waitpid() has failed due to occurred issue ["
                               << errno << "/" << strerror(errno)
                               << "]");
            BOOST_FAIL("waitpid() failed");
        } else {
            children.erase(child);
        }
    }

    BOOST_TEST_MESSAGE("Producers have completed posting diagnostic messages");

    GlobalForkedLoggerManager::reset();
    logger.reset();
    cleanForkedLoggerEnv(forkedLogTraits);
}

BOOST_AUTO_TEST_SUITE_END()
