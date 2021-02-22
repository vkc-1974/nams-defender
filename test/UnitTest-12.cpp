// File		:UnitTest-12.cpp
// Author	:Victor Kovalevich
// Created	:Wed Dec 30 05:21:39 2020
#define BOOST_TEST_DYN_LINK
#define BOOST_TEST_MAIN
#include <boost/test/unit_test.hpp>
#include "Defender/Tools/MemoryPoolUnit.h"

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;

namespace {
const boost::posix_time::nanoseconds testNanoseconds(10);

class Fixture {
public:
    inline Fixture() {
    }
};

const std::size_t PacketBufferSize = 4 * 1024;
const std::size_t PacketBufferPoolSize = 64;
const std::size_t UDPPoolSize = 64;
const std::size_t TCPPoolSize = 64;

boost::asio::io_service ioService;

MemoryPoolUnit mu(PacketBufferSize,
                  PacketBufferPoolSize,
                  UDPPoolSize,
                  TCPPoolSize);
}  // namespace

BOOST_AUTO_TEST_SUITE(Defender_Common_UnitTest_12)

BOOST_GLOBAL_FIXTURE(Fixture);

BOOST_AUTO_TEST_CASE(test_case_1) {
    auto epPtr = mu.reserveUDPEndPointPtr();
    mu.releaseUDPEndPointPtr(epPtr);
    auto epSPtr = mu.reserveUDPEndPointSPtr();
    epSPtr = mu.reserveUDPEndPointSPtr();
    epSPtr = mu.reserveUDPEndPointSPtr();
    epSPtr = mu.reserveUDPEndPointSPtr();
    auto epUPtr_1 = mu.reserveUDPEndPointUPtr();
    auto epUPtr_2 = mu.reserveUDPEndPointUPtr();
    auto epUPtr_3 = mu.reserveUDPEndPointUPtr();
    auto epUPtr_4 = mu.reserveUDPEndPointUPtr();
}

BOOST_AUTO_TEST_CASE(test_case_2) {
    auto epPtr_1 = mu.reserveUDPEndPointPtr();
    auto epPtr_2 = mu.reserveUDPEndPointPtr();
    auto epPtr_3 = mu.reserveUDPEndPointPtr();
    auto epPtr_4 = mu.reserveUDPEndPointPtr();

    *epPtr_1 = UDPEndPoint_t(boost::asio::ip::make_address("127.0.0.111"), 11231);
    *epPtr_2 = UDPEndPoint_t(boost::asio::ip::make_address("127.0.0.112"), 11232);
    *epPtr_3 = UDPEndPoint_t(boost::asio::ip::make_address("127.0.0.113"), 11233);
    *epPtr_4 = UDPEndPoint_t(boost::asio::ip::make_address("127.0.0.114"), 11234);

    auto udpPtr_1 = mu.reserveUDPSocketPtr(ioService);
    mu.releaseUDPSocketPtr(udpPtr_1);
    udpPtr_1 = mu.reserveUDPSocketPtr(ioService, *epPtr_1);
    mu.releaseUDPSocketPtr(udpPtr_1);

    auto epSPtr_1 = mu.reserveUDPSocketSPtr(ioService);
    auto epSPtr_2 = mu.reserveUDPSocketSPtr(ioService, *epPtr_2);
    auto epUPtr_1 = mu.reserveUDPSocketUPtr(ioService);
    auto epUPtr_2 = mu.reserveUDPSocketUPtr(ioService, *epPtr_4);

    mu.releaseUDPEndPointPtr(epPtr_1);
    mu.releaseUDPEndPointPtr(epPtr_2);
    mu.releaseUDPEndPointPtr(epPtr_3);
    mu.releaseUDPEndPointPtr(epPtr_4);
}

BOOST_AUTO_TEST_SUITE_END()
