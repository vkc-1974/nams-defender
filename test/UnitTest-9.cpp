// File		:UnitTest-9.cpp
// Author	:Victor Kovalevich
// Created	:Fri Nov 13 17:39:57 2020
#define BOOST_TEST_DYN_LINK
#define BOOST_TEST_MAIN
#include "Defender/Tools/DBConnectionCfgTools.h"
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

BOOST_AUTO_TEST_SUITE(Defender_Common_UnitTest_9)

BOOST_GLOBAL_FIXTURE(Fixture);

BOOST_AUTO_TEST_CASE(test_case_1) {
    const std::filesystem::path cfgFile = CfgRootDir / "ut-9-test-1.xml.cfg";
    DBConectionConfig res;
    ConfigProcessor_t func = [&](const ConfigTree_t& tree) {
        extractDBConectionConfiguration(cfgFile,
                                        tree,
                                        res);
    };
    processConfiguration(cfgFile, {func});

    BOOST_REQUIRE(res.dbConnectionString_ == "postgresql://user:secret@localhost/otherdb");
}

BOOST_AUTO_TEST_SUITE_END()
