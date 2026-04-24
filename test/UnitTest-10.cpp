// File		:UnitTest-10.cpp
// Author	:Victor Kovalevich
// Created	:Fri Nov 13 17:42:51 2020
#define BOOST_TEST_DYN_LINK
#define BOOST_TEST_MAIN
#include "Defender/Tools/SIPProcessorCfgTools.h"
#include <boost/test/unit_test.hpp>
#include <functional>
#include <filesystem>

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;

namespace {
const std::chrono::nanoseconds testNanoseconds(10);
const std::filesystem::path CfgRootDir = TEST_DATA_DIR;

class Fixture {
public:
    inline Fixture() {
    }
};

}  // namespace

BOOST_AUTO_TEST_SUITE(Defender_Common_UnitTest_10)

BOOST_GLOBAL_FIXTURE(Fixture);

BOOST_AUTO_TEST_CASE(test_case_1) {
    const std::filesystem::path cfgFile = CfgRootDir / "ut-10-test-1.xml.cfg";
    SIPProcessorConfig res;
    ConfigProcessor_t func = [&](const ConfigTree_t& tree) {
        extractSIPProcessorConfiguration(cfgFile,
                                         tree,
                                         res);
    };
    processConfiguration(cfgFile, {func});

    BOOST_REQUIRE(res.number_ == 10);
    BOOST_REQUIRE(res.bufferLength_ == 2048);
    BOOST_REQUIRE(res.bufferPoolSize_ == 320);
    BOOST_REQUIRE(res.requestProcessingTimeout_ ==  SIPProcessorConfig::TimeoutValue_t(95));
    BOOST_REQUIRE(res.socketReadBufferSize_ == 0);
    BOOST_REQUIRE(res.bindPoints_.size() == 3);
    BOOST_REQUIRE(res.bindPoints_[0] == AddressData(boost::asio::ip::make_address("127.0.0.1"), 11231, Protocol_t::UDP));
    BOOST_REQUIRE(res.bindPoints_[1] == AddressData(boost::asio::ip::make_address("127.0.0.2"), 11232, Protocol_t::TCP));
    BOOST_REQUIRE(res.bindPoints_[2] == AddressData(boost::asio::ip::make_address("127.0.0.3"), 11233, Protocol_t::UDP));
}

BOOST_AUTO_TEST_CASE(test_case_2) {
    const std::filesystem::path cfgFile = CfgRootDir / "ut-10-test-2.xml.cfg";
    SIPProcessorConfig res;
    ConfigProcessor_t func = [&](const ConfigTree_t& tree) {
        extractSIPProcessorConfiguration(cfgFile,
                                         tree,
                                         res);
    };
    processConfiguration(cfgFile, {func});

    BOOST_REQUIRE(res.number_ == 10);
    BOOST_REQUIRE(res.bufferLength_ == 2048);
    BOOST_REQUIRE(res.bufferPoolSize_ == 320);
    BOOST_REQUIRE(res.requestProcessingTimeout_ ==  SIPProcessorConfig::TimeoutValue_t(95));
    BOOST_REQUIRE(res.socketReadBufferSize_ == 134217728);
    BOOST_REQUIRE(res.bindPoints_.size() == 3);
    BOOST_REQUIRE(res.bindPoints_[0] == AddressData(boost::asio::ip::make_address("127.0.0.1"), 11231, Protocol_t::UDP));
    BOOST_REQUIRE(res.bindPoints_[1] == AddressData(boost::asio::ip::make_address("127.0.0.2"), 11232, Protocol_t::TCP));
    BOOST_REQUIRE(res.bindPoints_[2] == AddressData(boost::asio::ip::make_address("127.0.0.3"), 11233, Protocol_t::UDP));
}

BOOST_AUTO_TEST_SUITE_END()
