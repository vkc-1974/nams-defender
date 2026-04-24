// File		:UnitTest-8.cpp
// Author	:Victor Kovalevich
// Created	:Thu Nov 12 02:54:50 2020
#define BOOST_TEST_DYN_LINK
#define BOOST_TEST_MAIN
#include "Defender/Tools/LogCfgTools.h"
#include <boost/test/unit_test.hpp>
#include <functional>
#include <filesystem>

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;

namespace {
const std::chrono::nanoseconds testNanoseconds(10);
const std::filesystem::path CfgRootDir = TEST_DATA_DIR;
const std::string hostName = "test-host";

class Fixture {
public:
    inline Fixture() {
        BOOST_TEST_MESSAGE("CfgRootDir: " << CfgRootDir);
    }
};

}  // namespace

BOOST_AUTO_TEST_SUITE(Defender_Common_UnitTest_8)

BOOST_GLOBAL_FIXTURE(Fixture);

BOOST_AUTO_TEST_CASE(test_case_1) {
    const std::filesystem::path cfgFile = CfgRootDir / "ut-8-test-1.xml.cfg";
    ForkedLoggerConfig res;
    ConfigProcessor_t func = [&](const ConfigTree_t& tree) {
        extractForkedLoggerConfiguration(cfgFile,
                                         hostName,
                                         tree,
                                         res);
    };
    processConfiguration(cfgFile, {func});

    BOOST_REQUIRE_EQUAL(res.logTraits_.logSource_, "test");
    BOOST_REQUIRE(res.logTraits_.logPriority_ == LogPriority::Debug);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionSkippedTimestamp>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionHumanReadableTimestamp>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionClockTimestamp>() == true);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionFileTruncate>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionFileAppend>() == true);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionLocalTime>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionThreadID>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionUTCTime>() == true);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionProdMode>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionFile>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionStream>() == true);

    BOOST_REQUIRE(res.forkedLogTraits_.hostName_ == hostName);
    BOOST_REQUIRE(res.forkedLogTraits_.sharedMemorySegmentName_ == "test-sh-mem-segment");
    BOOST_REQUIRE(res.forkedLogTraits_.flushPeriod_ == ForkedLogTraits::FlushPeriod_t(123400));
    BOOST_REQUIRE(res.forkedLogTraits_.stopSignal_ == 16);
    BOOST_REQUIRE(res.forkedLogTraits_.messageLength_ == 256);
    BOOST_REQUIRE(res.forkedLogTraits_.messageQueueSize_ == 32768);
    BOOST_REQUIRE(res.forkedLogTraits_.fieldDelimiterSymbol_ = ForkedLogTraits::DefaultFieldDelimiterSymbol);
    BOOST_REQUIRE(res.forkedLogTraits_.maxAttemptNumber_ == ForkedLogTraits::DefaultMaxAttemptNumber);
    BOOST_REQUIRE(res.forkedLogTraits_.cpuAffinityPolicy_ == CPUAffinityPolicy::SetProcessCPUAffinityPolicy);
    BOOST_REQUIRE(res.forkedLogTraits_.cpuSet_ == CPUSet_t({1, 2, 3, 4, 5}));
    BOOST_REQUIRE(res.forkedLogTraits_.idlePeriod_ == ForkedLogTraits::DefaultIdlePeriod);

    BOOST_REQUIRE(res.destination_ == "stdout");
}

BOOST_AUTO_TEST_CASE(test_case_2) {
    const std::filesystem::path cfgFile = CfgRootDir / "ut-8-test-2.xml.cfg";
    ForkedLoggerConfig res;
    ConfigProcessor_t func = [&](const ConfigTree_t& tree) {
        extractForkedLoggerConfiguration(cfgFile,
                                         hostName,
                                         tree,
                                         res);
    };
    processConfiguration(cfgFile, {func});

    BOOST_REQUIRE_EQUAL(res.logTraits_.logSource_, "test");
    BOOST_REQUIRE(res.logTraits_.logPriority_ == LogPriority::Error);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionSkippedTimestamp>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionHumanReadableTimestamp>() == true);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionClockTimestamp>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionFileTruncate>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionFileAppend>() == true);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionLocalTime>() == true);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionThreadID>() == true);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionUTCTime>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionProdMode>() == true);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionFile>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionStream>() == true);

    BOOST_REQUIRE(res.forkedLogTraits_.hostName_ == hostName);
    BOOST_REQUIRE(res.forkedLogTraits_.sharedMemorySegmentName_ == "test-sh-mem-segment");
    BOOST_REQUIRE(res.forkedLogTraits_.flushPeriod_ == ForkedLogTraits::FlushPeriod_t(673400));
    BOOST_REQUIRE(res.forkedLogTraits_.stopSignal_ == 13);
    BOOST_REQUIRE(res.forkedLogTraits_.messageLength_ == 512);
    BOOST_REQUIRE(res.forkedLogTraits_.messageQueueSize_ == 4096);
    BOOST_REQUIRE(res.forkedLogTraits_.fieldDelimiterSymbol_ = ForkedLogTraits::DefaultFieldDelimiterSymbol);
    BOOST_REQUIRE(res.forkedLogTraits_.maxAttemptNumber_ == ForkedLogTraits::DefaultMaxAttemptNumber);
    BOOST_REQUIRE(res.forkedLogTraits_.cpuAffinityPolicy_ == CPUAffinityPolicy::AnyApartParentProcessPolicy);
    BOOST_REQUIRE(res.forkedLogTraits_.cpuSet_ == CPUSet_t());
    BOOST_REQUIRE(res.forkedLogTraits_.idlePeriod_ == 8);

    BOOST_REQUIRE(res.destination_ == "stderr");
}

BOOST_AUTO_TEST_CASE(test_case_3) {
    const std::filesystem::path cfgFile = CfgRootDir / "ut-8-test-3.xml.cfg";
    ForkedLoggerConfig res;
    ConfigProcessor_t func = [&](const ConfigTree_t& tree) {
        extractForkedLoggerConfiguration(cfgFile,
                                         hostName,
                                         tree,
                                         res);
    };
    processConfiguration(cfgFile, {func});

    BOOST_REQUIRE_EQUAL(res.logTraits_.logSource_, "test");
    BOOST_REQUIRE(res.logTraits_.logPriority_ == LogPriority::Info);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionSkippedTimestamp>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionHumanReadableTimestamp>() == true);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionClockTimestamp>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionFileTruncate>() == true);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionFileAppend>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionLocalTime>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionThreadID>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionUTCTime>() == true);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionProdMode>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionFile>() == true);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionStream>() == false);

    BOOST_REQUIRE(res.forkedLogTraits_.hostName_ == hostName);
    BOOST_REQUIRE(res.forkedLogTraits_.sharedMemorySegmentName_ == "test-sh-mem-segment");
    BOOST_REQUIRE(res.forkedLogTraits_.flushPeriod_ == ForkedLogTraits::FlushPeriod_t(400));
    BOOST_REQUIRE(res.forkedLogTraits_.stopSignal_ == 17);
    BOOST_REQUIRE(res.forkedLogTraits_.messageLength_ == 1024);
    BOOST_REQUIRE(res.forkedLogTraits_.messageQueueSize_ == 1024);
    BOOST_REQUIRE(res.forkedLogTraits_.fieldDelimiterSymbol_ = ForkedLogTraits::DefaultFieldDelimiterSymbol);
    BOOST_REQUIRE(res.forkedLogTraits_.maxAttemptNumber_ == ForkedLogTraits::DefaultMaxAttemptNumber);
    BOOST_REQUIRE(res.forkedLogTraits_.cpuAffinityPolicy_ == CPUAffinityPolicy::InheritParentProcessPolicy);
    BOOST_REQUIRE(res.forkedLogTraits_.cpuSet_ == CPUSet_t({1, 2, 3}));
    BOOST_REQUIRE(res.forkedLogTraits_.idlePeriod_ == ForkedLogTraits::DefaultIdlePeriod);

    BOOST_REQUIRE(res.destination_ == "/tmp/ut-8-test-3.log");
}

BOOST_AUTO_TEST_CASE(test_case_4) {
    const std::filesystem::path cfgFile = CfgRootDir / "ut-8-test-4.xml.cfg";
    ForkedLoggerConfig res;
    ConfigProcessor_t func = [&](const ConfigTree_t& tree) {
        extractForkedLoggerConfiguration(cfgFile,
                                         hostName,
                                         tree,
                                         res);
    };
    processConfiguration(cfgFile, {func});

    BOOST_REQUIRE_EQUAL(res.logTraits_.logSource_, "test");
    BOOST_REQUIRE(res.logTraits_.logPriority_ == LogPriority::Notice);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionSkippedTimestamp>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionHumanReadableTimestamp>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionClockTimestamp>() == true);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionFileTruncate>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionFileAppend>() == true);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionLocalTime>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionThreadID>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionUTCTime>() == true);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionProdMode>() == false);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionFile>() == true);
    BOOST_REQUIRE(res.logTraits_.options_.get<LogOptions::OptionEnum::OptionStream>() == false);

    BOOST_REQUIRE(res.forkedLogTraits_.hostName_ == hostName);
    BOOST_REQUIRE(res.forkedLogTraits_.sharedMemorySegmentName_ == "test-sh-mem-segment");
    BOOST_REQUIRE(res.forkedLogTraits_.flushPeriod_ == ForkedLogTraits::DefaulFlushPeriod);
    BOOST_REQUIRE(res.forkedLogTraits_.stopSignal_ == ForkedLogTraits::DefaultStopSignal);
    BOOST_REQUIRE(res.forkedLogTraits_.messageLength_ == 1024);
    BOOST_REQUIRE(res.forkedLogTraits_.messageQueueSize_ == 2048);
    BOOST_REQUIRE(res.forkedLogTraits_.fieldDelimiterSymbol_ = ForkedLogTraits::DefaultFieldDelimiterSymbol);
    BOOST_REQUIRE(res.forkedLogTraits_.maxAttemptNumber_ == ForkedLogTraits::DefaultMaxAttemptNumber);
    BOOST_REQUIRE(res.forkedLogTraits_.cpuAffinityPolicy_ == CPUAffinityPolicy::InheritParentProcessPolicy);
    BOOST_REQUIRE(res.forkedLogTraits_.cpuSet_ == CPUSet_t());
    BOOST_REQUIRE(res.forkedLogTraits_.idlePeriod_ == 24);

    BOOST_REQUIRE(res.destination_ == "/tmp/ut-8-test-4.log");
}

BOOST_AUTO_TEST_SUITE_END()
