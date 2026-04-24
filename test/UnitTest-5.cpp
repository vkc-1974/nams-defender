// File		:UnitTest-5.cpp
// Author	:Victor Kovalevich
// Created	:Tue Nov 10 18:54:43 2020
#define BOOST_TEST_DYN_LINK
#define BOOST_TEST_MAIN
#include "Defender/Common/ForkedLog.h"
#include <boost/test/unit_test.hpp>

using namespace Defender;
using namespace Defender::Common;

namespace {
const std::chrono::nanoseconds testNanoseconds(10);

const std::size_t Iterations = 10;

const std::string sharedMemorySegmentNamePrefix = "unit-test-shared-memory-segment-";
const std::string sharedMemorySegmentName = std::format("{}{}",
                                                        sharedMemorySegmentNamePrefix,
                                                        getpid());
const std::string logSource = "unit-test-5";

const int StopSignal = SIGTERM;
const std::string hostName = "localhost";

class Fixture {
public:
    inline Fixture() {
    }
};

}  // namespace

BOOST_AUTO_TEST_SUITE(Defender_Common_UnitTest_5)

BOOST_GLOBAL_FIXTURE(Fixture);

BOOST_AUTO_TEST_CASE(test_case_1) {
    LogPriority logPriority = LogPriority::Debug;
    LogOptions logOptions;

    logOptions.set<LogOptions::OptionEnum::OptionHumanReadableTimestamp>();
    logOptions.set<LogOptions::OptionEnum::OptionLocalTime>();
    logOptions.set<LogOptions::OptionEnum::OptionStream>();

    const std::string destination = "stderr";

    const LogTraits logTraits(logSource, logPriority, logOptions);
    const ForkedLogTraits forkedLogTraits(hostName, sharedMemorySegmentName);

    cleanForkedLoggerEnv(forkedLogTraits);

    IForkedLoggerWrapperSPtr_t logger = buildForkedLoggerWrapper(destination,
                                                                 logTraits,
                                                                 forkedLogTraits);
    GlobalForkedLoggerManager::set(logger);

    for (std::size_t i = 0; i < Iterations; i++) {
        GL_FORKED_LOG_DEBUG("debug message [%8.8lu]", i);
        GL_FORKED_LOG_INFO("info message [%8.8lu]", i);
        GL_FORKED_LOG_NOTICE("notice message [%8.8lu]", i);
        GL_FORKED_LOG_WARN("warn message [%8.8lu]", i);
        GL_FORKED_LOG_ERROR("error message [%8.8lu]", i);
        GL_FORKED_LOG_CRIT("crit message [%8.8lu]", i);
        GL_FORKED_LOG_ALERT("alert message [%8.8lu]", i);
        GL_FORKED_LOG_FATAL("fatal message [%8.8lu]", i);
        GL_FORKED_LOG_EMERG("emerg message [%8.8lu]", i);

        GL_S_FORKED_LOG_EMERG(SIGTERM, "emerg message [%8.8lu]", i);
        GL_S_FORKED_LOG_DEBUG(SIGTERM, "debug message [%8.8lu]", i);
        GL_S_FORKED_LOG_INFO(SIGTERM, "info message [%8.8lu]", i);
        GL_S_FORKED_LOG_NOTICE(SIGTERM, "notice message [%8.8lu]", i);
        GL_S_FORKED_LOG_WARN(SIGTERM, "warn message [%8.8lu]", i);
        GL_S_FORKED_LOG_ERROR(SIGTERM, "error message [%8.8lu]", i);
        GL_S_FORKED_LOG_CRIT(SIGTERM, "crit message [%8.8lu]", i);
        GL_S_FORKED_LOG_ALERT(SIGTERM, "alert message [%8.8lu]", i);
        GL_S_FORKED_LOG_FATAL(SIGTERM, "fatal message [%8.8lu]", i);
        GL_S_FORKED_LOG_EMERG(SIGTERM, "emerg message [%8.8lu]", i);
    }

    GlobalForkedLoggerManager::reset();
    logger.reset();
    cleanForkedLoggerEnv(forkedLogTraits);
}

BOOST_AUTO_TEST_CASE(test_case_2) {
    LogPriority logPriority = LogPriority::Debug;
    LogOptions logOptions;

    logOptions.set<LogOptions::OptionEnum::OptionSkippedTimestamp>();
    logOptions.set<LogOptions::OptionEnum::OptionFileTruncate>();
    logOptions.set<LogOptions::OptionEnum::OptionFile>();

    const std::string destination = "/tmp/forked-logger-unit-test.5.log";

    const LogTraits logTraits(logSource, logPriority, logOptions);
    const ForkedLogTraits forkedLogTraits(hostName, sharedMemorySegmentName);

    cleanForkedLoggerEnv(forkedLogTraits);

    IForkedLoggerWrapperSPtr_t logger = buildForkedLoggerWrapper(destination,
                                                                 logTraits,
                                                                 forkedLogTraits);
    GlobalForkedLoggerManager::set(logger);

    for (std::size_t i = 0; i < Iterations; i++) {
        GL_FORKED_LOG_DEBUG("debug message [%8.8lu]", i);
        GL_FORKED_LOG_INFO("info message [%8.8lu]", i);
        GL_FORKED_LOG_NOTICE("notice message [%8.8lu]", i);
        GL_FORKED_LOG_WARN("warn message [%8.8lu]", i);
        GL_FORKED_LOG_ERROR("error message [%8.8lu]", i);
        GL_FORKED_LOG_CRIT("crit message [%8.8lu]", i);
        GL_FORKED_LOG_ALERT("alert message [%8.8lu]", i);
        GL_FORKED_LOG_FATAL("fatal message [%8.8lu]", i);
        GL_FORKED_LOG_EMERG("emerg message [%8.8lu]", i);

        GL_S_FORKED_LOG_EMERG(SIGTERM, "emerg message [%8.8lu]", i);
        GL_S_FORKED_LOG_DEBUG(SIGTERM, "debug message [%8.8lu]", i);
        GL_S_FORKED_LOG_INFO(SIGTERM, "info message [%8.8lu]", i);
        GL_S_FORKED_LOG_NOTICE(SIGTERM, "notice message [%8.8lu]", i);
        GL_S_FORKED_LOG_WARN(SIGTERM, "warn message [%8.8lu]", i);
        GL_S_FORKED_LOG_ERROR(SIGTERM, "error message [%8.8lu]", i);
        GL_S_FORKED_LOG_CRIT(SIGTERM, "crit message [%8.8lu]", i);
        GL_S_FORKED_LOG_ALERT(SIGTERM, "alert message [%8.8lu]", i);
        GL_S_FORKED_LOG_FATAL(SIGTERM, "fatal message [%8.8lu]", i);
        GL_S_FORKED_LOG_EMERG(SIGTERM, "emerg message [%8.8lu]", i);
    }

    GlobalForkedLoggerManager::reset();
    logger.reset();
    cleanForkedLoggerEnv(forkedLogTraits);
}

BOOST_AUTO_TEST_CASE(test_case_3) {
    LogPriority logPriority = LogPriority::Debug;
    LogOptions logOptions;

    logOptions.set<LogOptions::OptionEnum::OptionHumanReadableTimestamp>();
    logOptions.set<LogOptions::OptionEnum::OptionLocalTime>();
    logOptions.set<LogOptions::OptionEnum::OptionStream>();
    logOptions.set<LogOptions::OptionEnum::OptionThreadID>();

    const std::string destination = "stderr";

    const LogTraits logTraits(logSource, logPriority, logOptions);
    const ForkedLogTraits forkedLogTraits(hostName, sharedMemorySegmentName);

    cleanForkedLoggerEnv(forkedLogTraits);

    IForkedLoggerWrapperSPtr_t logger = buildForkedLoggerWrapper(destination,
                                                                 logTraits,
                                                                 forkedLogTraits);
    GlobalForkedLoggerManager::set(logger);

    for (std::size_t i = 0; i < Iterations; i++) {
        GL_FORKED_LOG_DEBUG("debug message [%8.8lu]", i);
        GL_FORKED_LOG_INFO("info message [%8.8lu]", i);
        GL_FORKED_LOG_NOTICE("notice message [%8.8lu]", i);
        GL_FORKED_LOG_WARN("warn message [%8.8lu]", i);
        GL_FORKED_LOG_ERROR("error message [%8.8lu]", i);
        GL_FORKED_LOG_CRIT("crit message [%8.8lu]", i);
        GL_FORKED_LOG_ALERT("alert message [%8.8lu]", i);
        GL_FORKED_LOG_FATAL("fatal message [%8.8lu]", i);
        GL_FORKED_LOG_EMERG("emerg message [%8.8lu]", i);

        GL_S_FORKED_LOG_EMERG(SIGTERM, "emerg message [%8.8lu]", i);
        GL_S_FORKED_LOG_DEBUG(SIGTERM, "debug message [%8.8lu]", i);
        GL_S_FORKED_LOG_INFO(SIGTERM, "info message [%8.8lu]", i);
        GL_S_FORKED_LOG_NOTICE(SIGTERM, "notice message [%8.8lu]", i);
        GL_S_FORKED_LOG_WARN(SIGTERM, "warn message [%8.8lu]", i);
        GL_S_FORKED_LOG_ERROR(SIGTERM, "error message [%8.8lu]", i);
        GL_S_FORKED_LOG_CRIT(SIGTERM, "crit message [%8.8lu]", i);
        GL_S_FORKED_LOG_ALERT(SIGTERM, "alert message [%8.8lu]", i);
        GL_S_FORKED_LOG_FATAL(SIGTERM, "fatal message [%8.8lu]", i);
        GL_S_FORKED_LOG_EMERG(SIGTERM, "emerg message [%8.8lu]", i);
    }

    GlobalForkedLoggerManager::reset();
    logger.reset();
    cleanForkedLoggerEnv(forkedLogTraits);
}

BOOST_AUTO_TEST_CASE(test_case_4) {
    LogPriority logPriority = LogPriority::Debug;
    LogOptions logOptions;

    logOptions.set<LogOptions::OptionEnum::OptionHumanReadableTimestamp>();
    logOptions.set<LogOptions::OptionEnum::OptionLocalTime>();
    logOptions.set<LogOptions::OptionEnum::OptionStream>();
    logOptions.set<LogOptions::OptionEnum::OptionThreadID>();

    const std::string destination = "stderr";

    const LogTraits logTraits(logSource, logPriority, logOptions);
    const ForkedLogTraits forkedLogTraits(hostName, sharedMemorySegmentName);

    cleanForkedLoggerEnv(forkedLogTraits);

    IForkedLoggerWrapperSPtr_t logger = buildForkedLoggerWrapper(destination,
                                                                 logTraits,
                                                                 forkedLogTraits);
    GlobalForkedLoggerManager::set(logger);

    tid_t tid = getTid();

    for (std::size_t i = 0; i < Iterations; i++) {
        GL_FORKED_LOG_DEBUGT(tid, "debug message [%8.8lu]", i);
        GL_FORKED_LOG_INFOT(tid, "info message [%8.8lu]", i);
        GL_FORKED_LOG_NOTICET(tid, "notice message [%8.8lu]", i);
        GL_FORKED_LOG_WARNT(tid, "warn message [%8.8lu]", i);
        GL_FORKED_LOG_ERRORT(tid, "error message [%8.8lu]", i);
        GL_FORKED_LOG_CRITT(tid, "crit message [%8.8lu]", i);
        GL_FORKED_LOG_ALERTT(tid, "alert message [%8.8lu]", i);
        GL_FORKED_LOG_FATALT(tid, "fatal message [%8.8lu]", i);
        GL_FORKED_LOG_EMERGT(tid, "emerg message [%8.8lu]", i);

        GL_S_FORKED_LOG_EMERGT(tid, SIGTERM, "emerg message [%8.8lu]", i);
        GL_S_FORKED_LOG_DEBUGT(tid, SIGTERM, "debug message [%8.8lu]", i);
        GL_S_FORKED_LOG_INFOT(tid, SIGTERM, "info message [%8.8lu]", i);
        GL_S_FORKED_LOG_NOTICET(tid, SIGTERM, "notice message [%8.8lu]", i);
        GL_S_FORKED_LOG_WARNT(tid, SIGTERM, "warn message [%8.8lu]", i);
        GL_S_FORKED_LOG_ERRORT(tid, SIGTERM, "error message [%8.8lu]", i);
        GL_S_FORKED_LOG_CRITT(tid, SIGTERM, "crit message [%8.8lu]", i);
        GL_S_FORKED_LOG_ALERTT(tid, SIGTERM, "alert message [%8.8lu]", i);
        GL_S_FORKED_LOG_FATALT(tid, SIGTERM, "fatal message [%8.8lu]", i);
        GL_S_FORKED_LOG_EMERGT(tid, SIGTERM, "emerg message [%8.8lu]", i);
    }

    GlobalForkedLoggerManager::reset();
    logger.reset();
    cleanForkedLoggerEnv(forkedLogTraits);
}

BOOST_AUTO_TEST_SUITE_END()
