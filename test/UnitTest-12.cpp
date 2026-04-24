// File		:UnitTest-12.cpp
// Author	:Auto-updated by reviewer
// Purpose	:Exhaustive tests for MemoryPoolUnit public API

#define BOOST_TEST_DYN_LINK
#define BOOST_TEST_MAIN
#include <boost/test/unit_test.hpp>
#include "Defender/Tools/MemoryPoolUnit.h"
#include <boost/asio.hpp>

using namespace Defender;
using namespace Defender::Tools;

namespace {
const std::size_t PacketBufferSize = 4 * 1024;
const std::size_t PacketBufferPoolSize = 64;
const std::size_t UDPPoolSize = 64;
const std::size_t TCPPoolSize = 64;

boost::asio::io_context ioService;

const auto opts = MemoryPoolUnitOptions{
    .packetBufferSize_ = PacketBufferSize,
    .packetBufferPoolSize_ = PacketBufferPoolSize,
    .udpPoolSize_ = UDPPoolSize,
    .tcpPoolSize_ = TCPPoolSize
};

MemoryPoolUnit mu(opts);

}  // namespace

BOOST_AUTO_TEST_SUITE(Defender_Tools_MemoryPoolUnit)

// Test all reserve/release APIs for basic sanity (single-threaded)
BOOST_AUTO_TEST_CASE(reserve_release_all_public_api) {
    {
        BOOST_REQUIRE(mu.getPacketBufferSize() == opts.packetBufferSize_);
    }

    // SIP Request allocations
    {
        auto reqPtr = mu.reserveSIPRequestMessagePtr();
        BOOST_REQUIRE(reqPtr != nullptr);
        mu.releaseSIPRequestMessagePtr(reqPtr);

        auto reqSPtr = mu.reserveSIPRequestMessageSPtr();
        BOOST_REQUIRE(reqSPtr != nullptr);

        auto reqUPtr = mu.reserveSIPRequestMessageUPtr();
        BOOST_REQUIRE(reqUPtr != nullptr);
    }

    // SIP Response allocations
    {
        auto reqForResp = mu.reserveSIPRequestMessageSPtr();
        BOOST_REQUIRE(reqForResp != nullptr);

        auto respPtr = mu.reserveSIPResponseMessagePtr(reqForResp);
        BOOST_REQUIRE(respPtr != nullptr);
        mu.releaseSIPResponseMessagePtr(respPtr);

        auto respPtr2 = mu.reserveSIPResponseMessagePtr(SIPResponseMessage::ResponseStatus::ServiceUnavailable, reqForResp);
        BOOST_REQUIRE(respPtr2 != nullptr);
        mu.releaseSIPResponseMessagePtr(respPtr2);

        auto respSPtr = mu.reserveSIPResponseMessageSPtr(reqForResp);
        BOOST_REQUIRE(respSPtr != nullptr);

        auto respSPtr2 = mu.reserveSIPResponseMessageSPtr(SIPResponseMessage::ResponseStatus::Decline, reqForResp);
        BOOST_REQUIRE(respSPtr2 != nullptr);

        auto respUPtr = mu.reserveSIPResponseMessageUPtr(reqForResp);
        BOOST_REQUIRE(respUPtr != nullptr);

        auto respUPtr2 = mu.reserveSIPResponseMessageUPtr(SIPResponseMessage::ResponseStatus::InternalError, reqForResp);
        BOOST_REQUIRE(respUPtr2 != nullptr);
    }

    // UDP endpoints and sockets
    {
        auto epPtr = mu.reserveUDPEndPointPtr();
        BOOST_REQUIRE(epPtr != nullptr);
        mu.releaseUDPEndPointPtr(epPtr);

        auto epSPtr = mu.reserveUDPEndPointSPtr();
        BOOST_REQUIRE(epSPtr != nullptr);

        auto epUPtr = mu.reserveUDPEndPointUPtr();
        BOOST_REQUIRE(epUPtr != nullptr);

        // sockets
        auto udpSockPtr = mu.reserveUDPSocketPtr(ioService);
        BOOST_REQUIRE(udpSockPtr != nullptr);
        mu.releaseUDPSocketPtr(udpSockPtr);

        auto udpSockSPtr = mu.reserveUDPSocketSPtr(ioService);
        BOOST_REQUIRE(udpSockSPtr != nullptr);

        auto udpSockUPtr = mu.reserveUDPSocketUPtr(ioService);
        BOOST_REQUIRE(udpSockUPtr != nullptr);
    }

    // TCP endpoints, acceptors and sockets
    {
        auto tcpEPPtr = mu.reserveTCPEndPointPtr();
        BOOST_REQUIRE(tcpEPPtr != nullptr);
        mu.releaseTCPEndPointPtr(tcpEPPtr);

        auto tcpEPSptr = mu.reserveTCPEndPointSPtr();
        BOOST_REQUIRE(tcpEPSptr != nullptr);

        auto tcpEPUptr = mu.reserveTCPEndPointUPtr();
        BOOST_REQUIRE(tcpEPUptr != nullptr);

        auto tcpAccPtr = mu.reserveTCPAcceptorPtr(ioService);
        BOOST_REQUIRE(tcpAccPtr != nullptr);
        mu.releaseTCPAcceptorPtr(tcpAccPtr);

        auto tcpAccSptr = mu.reserveTCPAcceptorSPtr(ioService);
        BOOST_REQUIRE(tcpAccSptr != nullptr);

        auto tcpAccUptr = mu.reserveTCPAcceptorUPtr(ioService);
        BOOST_REQUIRE(tcpAccUptr != nullptr);

        auto tcpSockPtr = mu.reserveTCPSocketPtr(ioService);
        BOOST_REQUIRE(tcpSockPtr != nullptr);
        mu.releaseTCPSocketPtr(tcpSockPtr);

        auto tcpSockSptr = mu.reserveTCPSocketSPtr(ioService);
        BOOST_REQUIRE(tcpSockSptr != nullptr);

        auto tcpSockUptr = mu.reserveTCPSocketUPtr(ioService);
        BOOST_REQUIRE(tcpSockUptr != nullptr);
    }

    // Deadline timers
    {
        auto timerPtr = mu.reserveDeadlineTimerPtr(ioService);
        BOOST_REQUIRE(timerPtr != nullptr);
        mu.releaseDeadlineTimerPtr(timerPtr);

        auto timerSptr = mu.reserveDeadlineTimerSPtr(ioService);
        BOOST_REQUIRE(timerSptr != nullptr);

        auto timerUptr = mu.reserveDeadlineTimerUPtr(ioService);
        BOOST_REQUIRE(timerUptr != nullptr);
    }

    // Atomic bools
    {
        auto abPtr = mu.reserveAtomicBoolPtr(true);
        BOOST_REQUIRE(abPtr != nullptr);
        BOOST_CHECK(abPtr->load());
        mu.releaseAtomicBoolPtr(abPtr);

        auto abSptr = mu.reserveAtomicBoolSPtr(false);
        BOOST_REQUIRE(abSptr != nullptr);
        BOOST_CHECK(abSptr->load() == false);

        auto abUptr = mu.reserveAtomicBoolUPtr(true);
        BOOST_REQUIRE(abUptr != nullptr);
        BOOST_CHECK(abUptr->load());
    }

    // Packet buffers
    {
        auto bufPtr = mu.reservePacketBufferPtr();
        BOOST_REQUIRE(bufPtr != nullptr);
        mu.releasePacketBufferPtr(bufPtr);

        auto bufSptr = mu.reservePacketBufferSPtr();
        BOOST_REQUIRE(bufSptr != nullptr);

        auto bufUptr = mu.reservePacketBufferUPtr();
        BOOST_REQUIRE(bufUptr != nullptr);
    }
}

BOOST_AUTO_TEST_SUITE_END()
