// File		:UnitTest-4.cpp
// Author	:Victor Kovalevich
// Created	:Fri Nov  6 17:49:30 2020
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
const std::string logSource = "unit-test-4";
const std::string logFileName = "/tmp/forked-logger-unit-test.4.log";

const int StopSignal = SIGTERM;
const std::string hostname = "localhost";

class Fixture {
public:
    inline Fixture() {
    }
};

}  // namespace

BOOST_AUTO_TEST_SUITE(Defender_Common_UnitTest_4)

BOOST_GLOBAL_FIXTURE(Fixture);

BOOST_AUTO_TEST_CASE(test_case_1) {
    //
    // Test using of zero logger
    GlobalForkedLoggerManager::reset();

    for (std::size_t i = 0; i < Iterations; i++) {
        GL_FORKED_LOG_DEBUG("debug message [%8.8lu]", i);
        GL_FORKED_LOG_INFO("info message [%8.8lu]", i);
        GL_FORKED_LOG_NOTICE("notice message [%8.8lu]", i);
        GL_FORKED_LOG_WARN("warn message [%8.8lu]", i);
        GL_FORKED_LOG_ERROR("error message [%8.8lu]", i);
        GL_FORKED_LOG_CRIT("crit message [%8.8lu]", i);
        GL_FORKED_LOG_ALERT("alert message [%8.8lu]", i);
        GL_FORKED_LOG_FATAL("fatal message [%8.8lu]", i);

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
}

BOOST_AUTO_TEST_CASE(test_case_2) {
    //
    // Test using of zero logger
    GlobalForkedLoggerManager::reset();

    std::string msg = "Test Case #2 Exception";
    std::runtime_error excp(msg);

    auto checkFunc = [&](const std::exception& exc) {
        BOOST_TEST_MESSAGE("Exception [" << exc.what() << "] has been caught");
        return (std::string(exc.what()) == msg);
    };

    auto testFunc = [&](const std::runtime_error& exc) {
        BOOST_TEST_MESSAGE("Throw exception [" << exc.what() << "]");
        GL_FORKED_LOG_THROW(exc);
    };

    BOOST_REQUIRE_EXCEPTION(testFunc(excp), std::runtime_error, checkFunc);
}

BOOST_AUTO_TEST_CASE(test_case_3) {
    //
    // Test using of zero logger
    GlobalForkedLoggerManager::reset();

    std::string msg = "Test Case #3 Exception";
    std::runtime_error excp(msg);

    auto checkFunc = [&](const std::exception& exc) {
        BOOST_TEST_MESSAGE("Exception [" << exc.what() << "] has been caught");
        return (std::string(exc.what()) == msg);
    };

    auto testFunc = [&](const std::runtime_error& exc) {
        try {
            BOOST_TEST_MESSAGE("Throw exception ["
                               << exc.what()
                               << "]");
            GL_FORKED_LOG_THROW(exc);
        } catch (const std::exception& excp) {
            BOOST_REQUIRE(excp.what() == msg);
            BOOST_TEST_MESSAGE("Raise caught exception: ["
                               << exc.what() << "] again");
            GL_FORKED_LOG_RETHROW();
        }
    };

    BOOST_REQUIRE_EXCEPTION(testFunc(excp), std::runtime_error, checkFunc);
}

BOOST_AUTO_TEST_SUITE_END()
