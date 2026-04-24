// File		:UnitTest-6.cpp
// Author	:Victor Kovalevich
// Created	:Tue Nov 10 19:00:41 2020
#define BOOST_TEST_DYN_LINK
#define BOOST_TEST_MAIN
#include "Defender/Common/ForkedLog.h"
#include <boost/test/unit_test.hpp>
#include <functional>
#include <thread>
#include <chrono>

using namespace Defender;
using namespace Defender::Common;

namespace {
const std::chrono::nanoseconds testNanoseconds(10);

const std::string sharedMemorySegmentNamePrefix = "unit-test-shared-memory-segment-";
const std::string sharedMemorySegmentName = std::format("{}{}",
                                                        sharedMemorySegmentNamePrefix,
                                                        getpid());
const std::string logSource = "unit-test-6";

const int StopSignal = SIGTERM;
const std::string hostName = "localhost";

using ThreadVector_t = std::vector<std::jthread>;

const std::size_t Capacity = 32 * 1024;
const std::size_t Iterations = 4 * Capacity + 17731;
const std::size_t ProducerNumber = 8;

class Fixture {
public:
    inline Fixture() {
    }
};

void produceMsgs(const size_t iterations) {
    pid_t tid = getTid();
    GL_FORKED_LOG_INFO("START [%d]", tid);
    std::size_t i = 0;
    for (; i < iterations; i++) {
        GL_FORKED_LOG_DEBUG("debug message [%d][%8.8lu]", tid, i);
        GL_FORKED_LOG_INFO("info message [%d][%8.8lu]", tid, i);
        GL_FORKED_LOG_NOTICE("notice message [%d][%8.8lu]", tid, i);
        GL_FORKED_LOG_WARN("warn message [%d][%8.8lu]", tid, i);
        GL_FORKED_LOG_ERROR("error message [%d][%8.8lu]", tid, i);
        GL_FORKED_LOG_CRIT("crit message [%d][%8.8lu]", tid, i);
        GL_FORKED_LOG_ALERT("alert message [%d][%8.8lu]", tid, i);
        GL_FORKED_LOG_FATAL("fatal message [%d][%8.8lu]", tid, i);
        GL_FORKED_LOG_EMERG("emerg message [%d][%8.8lu]", tid, i);

        GL_FORKED_LOG_DEBUGT(tid, "debug message [%d][%8.8lu]", tid, i);
        GL_FORKED_LOG_INFOT(tid, "info message [%d][%8.8lu]", tid, i);
        GL_FORKED_LOG_NOTICET(tid, "notice message [%d][%8.8lu]", tid, i);
        GL_FORKED_LOG_WARNT(tid, "warn message [%d][%8.8lu]", tid, i);
        GL_FORKED_LOG_ERRORT(tid, "error message [%d][%8.8lu]", tid, i);
        GL_FORKED_LOG_CRITT(tid, "crit message [%d][%8.8lu]", tid, i);
        GL_FORKED_LOG_ALERTT(tid, "alert message [%d][%8.8lu]", tid, i);
        GL_FORKED_LOG_FATALT(tid, "fatal message [%d][%8.8lu]", tid, i);
        GL_FORKED_LOG_EMERGT(tid, "emerg message [%d][%8.8lu]", tid, i);

        GL_S_FORKED_LOG_EMERG(SIGTERM, "emerg message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_DEBUG(SIGTERM, "debug message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_INFO(SIGTERM, "info message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_NOTICE(SIGTERM, "notice message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_WARN(SIGTERM, "warn message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_ERROR(SIGTERM, "error message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_CRIT(SIGTERM, "crit message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_ALERT(SIGTERM, "alert message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_FATAL(SIGTERM, "fatal message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_EMERG(SIGTERM, "emerg message [%d][%8.8lu]", tid, i);

        GL_S_FORKED_LOG_EMERGT(tid, SIGTERM, "emerg message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_DEBUGT(tid, SIGTERM, "debug message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_INFOT(tid, SIGTERM, "info message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_NOTICET(tid, SIGTERM, "notice message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_WARNT(tid, SIGTERM, "warn message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_ERRORT(tid, SIGTERM, "error message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_CRITT(tid, SIGTERM, "crit message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_ALERTT(tid, SIGTERM, "alert message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_FATALT(tid, SIGTERM, "fatal message [%d][%8.8lu]", tid, i);
        GL_S_FORKED_LOG_EMERGT(tid, SIGTERM, "emerg message [%d][%8.8lu]", tid, i);

        std::this_thread::sleep_for(std::chrono::microseconds(100));
    }
    GL_FORKED_LOG_INFO("FINISH [%d][%lu]", tid, i);
}

}  // namespace

BOOST_AUTO_TEST_SUITE(Defender_Common_UnitTest_6)

BOOST_GLOBAL_FIXTURE(Fixture);

BOOST_AUTO_TEST_CASE(test_case_1) {
    ThreadVector_t threads(ProducerNumber);

    LogPriority logPriority = LogPriority::Debug;
    LogOptions logOptions;

    logOptions.set<LogOptions::OptionEnum::OptionHumanReadableTimestamp>();
    logOptions.set<LogOptions::OptionEnum::OptionLocalTime>();
    logOptions.set<LogOptions::OptionEnum::OptionFileTruncate>();
    logOptions.set<LogOptions::OptionEnum::OptionFile>();

    const std::string destination = "/tmp/forked-logger-unit-test.6.log";

    LogTraits logTraits(logSource, logPriority, logOptions);
    ForkedLogTraits forkedLogTraits(hostName, sharedMemorySegmentName);

    forkedLogTraits.flushPeriod_ = ForkedLogTraits::FlushPeriod_t(1);

    cleanForkedLoggerEnv(forkedLogTraits);

    IForkedLoggerWrapperSPtr_t logger = buildForkedLoggerWrapper(destination,
                                                                 logTraits,
                                                                 forkedLogTraits);
    GlobalForkedLoggerManager::set(logger);

    std::set<pid_t> children;

    for (std::size_t idx = 0; idx < ProducerNumber; idx++) {
        BOOST_TEST_MESSAGE("Start producer thread ["
                           << idx
                           << "] running");

        threads[idx] = ThreadVector_t::value_type(produceMsgs, Iterations);
    }

    for (auto& th: threads) {
        th.join();
    }

    BOOST_TEST_MESSAGE("Producers have completed posting diagnostic messages");

    threads.clear();

    GlobalForkedLoggerManager::reset();
    logger.reset();
    cleanForkedLoggerEnv(forkedLogTraits);
}

BOOST_AUTO_TEST_SUITE_END()
