// File		:MemoryPoolUnit.cpp
// Author	:Victor Kovalevich
// Created	:Wed Nov 18 00:26:14 2020
#include "Defender/Tools/MemoryPoolUnit.h"
#include <type_traits>

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;

namespace Defender {
namespace Tools {

MemoryPoolUnit::MemoryPoolUnit(const Defender::Tools::MemoryPoolUnitOptions& opts /*= {}*/)
    : packetBufferSize_(opts.packetBufferSize_) {
    warmUpMemoryBuffer<SIPRequestMessage_t>(sipRequestMessagePool_,
                                            opts.packetBufferPoolSize_);
    warmUpMemoryBuffer<SIPResponseMessage_t>(sipResponseMessagePool_,
                                             opts.packetBufferPoolSize_);
    warmUpMemoryBuffer<UDPEndPoint_t>(udpEndPointPool_,
                                      opts.packetBufferPoolSize_);
    warmUpMemoryBuffer<UDPSocket_t>(udpSocketPool_,
                                    opts.udpPoolSize_);
    warmUpMemoryBuffer<TCPEndPoint_t>(tcpEndPointPool_,
                                      opts.packetBufferPoolSize_);
    warmUpMemoryBuffer<TCPAcceptor_t>(tcpAcceptorPool_,
                                      opts.tcpPoolSize_);
    warmUpMemoryBuffer<TCPSocket_t>(tcpSocketPool_,
                                    opts.packetBufferPoolSize_);
    warmUpMemoryBuffer<DeadlineTimer_t>(deadlineTimerPool_,
                                        opts.packetBufferPoolSize_);
    warmUpMemoryBuffer<AtomicBool_t>(atomicBoolPool_,
                                     opts.udpPoolSize_);
    warmUpMemoryBuffer(packetBufferPool_,
                       opts.packetBufferSize_,
                       opts.packetBufferPoolSize_);
}

MemoryPoolUnit::~MemoryPoolUnit() {
}


void MemoryPoolUnit::warmUpMemoryBuffer(MemoryPoolUnit::MemoryPool_t& memoryResourcePool,
                                        const std::size_t bufferSize,
                                        const std::size_t bufferNumber) {
    using PtrVector_t = std::vector<void*>;
    const std::size_t BufferSize = sizeof(std::byte) * bufferSize;

    PtrVector_t ptrVector(bufferNumber);

    for (std::size_t i = 0; i < bufferNumber; i++) {
        ptrVector[i] = memoryResourcePool.allocate(BufferSize);
    }

    for (std::size_t i = 0; i < bufferNumber; i++) {
        memoryResourcePool.deallocate(ptrVector[i],
                                      BufferSize);
    }
}

SIPRequestMessagePtr_t MemoryPoolUnit::reserveSIPRequestMessagePtr() {
    return constructObjectPtr<SIPRequestMessagePtr_t>(sipRequestMessagePool_,
                                                      "SIP Request Message");
}

SIPRequestMessageSPtr_t MemoryPoolUnit::reserveSIPRequestMessageSPtr() {
    return constructObjectSPtr<SIPRequestMessageSPtr_t>(sipRequestMessagePool_,
                                                        "SIP Request Message");
}

SIPRequestMessageUPtr_t MemoryPoolUnit::reserveSIPRequestMessageUPtr() {
    return constructObjectUPtr<SIPRequestMessageUPtr_t>(sipRequestMessagePool_,
                                                        "SIP Request Message");
}

void MemoryPoolUnit::releaseSIPRequestMessagePtr(SIPRequestMessagePtr_t msg) {
    releaseObjectPtr(msg,
                     sipRequestMessagePool_,
                     "SIP Request Message");
}

SIPResponseMessagePtr_t MemoryPoolUnit::reserveSIPResponseMessagePtr(const SIPResponseMessage::ResponseStatus status,
                                                                     const SIPRequestMessageSPtr_t& requestMsg) {
    return constructObjectPtr<SIPResponseMessagePtr_t>(sipResponseMessagePool_,
                                                       "SIP Response Message",
                                                       status,
                                                       requestMsg);
}

SIPResponseMessagePtr_t MemoryPoolUnit::reserveSIPResponseMessagePtr(const SIPRequestMessageSPtr_t& requestMsg) {
    return constructObjectPtr<SIPResponseMessagePtr_t>(sipResponseMessagePool_,
                                                       "SIP Response Message",
                                                       requestMsg);
}

SIPResponseMessageSPtr_t MemoryPoolUnit::reserveSIPResponseMessageSPtr(const SIPResponseMessage::ResponseStatus status,
                                                                       const SIPRequestMessageSPtr_t& requestMsg) {
    return constructObjectSPtr<SIPResponseMessageSPtr_t>(sipResponseMessagePool_,
                                                         "SIP Response Message",
                                                         status,
                                                         requestMsg);
}

SIPResponseMessageSPtr_t MemoryPoolUnit::reserveSIPResponseMessageSPtr(const SIPRequestMessageSPtr_t& requestMsg) {
    return constructObjectSPtr<SIPResponseMessageSPtr_t>(sipResponseMessagePool_,
                                                         "SIP Response Message",
                                                         requestMsg);
}

SIPResponseMessageUPtr_t MemoryPoolUnit::reserveSIPResponseMessageUPtr(const SIPResponseMessage::ResponseStatus status,
                                                                       const SIPRequestMessageSPtr_t& requestMsg) {
    return constructObjectUPtr<SIPResponseMessageUPtr_t>(sipResponseMessagePool_,
                                                         "SIP Response Message",
                                                         status,
                                                         requestMsg);
}

SIPResponseMessageUPtr_t MemoryPoolUnit::reserveSIPResponseMessageUPtr(const SIPRequestMessageSPtr_t& requestMsg) {
    return constructObjectUPtr<SIPResponseMessageUPtr_t>(sipResponseMessagePool_,
                                                         "SIP Response Message",
                                                         requestMsg);
}

void MemoryPoolUnit::releaseSIPResponseMessagePtr(SIPResponseMessagePtr_t msg) {
     releaseObjectPtr(msg,
                      sipResponseMessagePool_,
                      "SIP Response Message");
}

UDPEndPointPtr_t MemoryPoolUnit::reserveUDPEndPointPtr() {
    return constructObjectPtr<UDPEndPointPtr_t>(udpEndPointPool_,
                                                "UDP End Point");
}

UDPEndPointSPtr_t MemoryPoolUnit::reserveUDPEndPointSPtr() {
    return constructObjectSPtr<UDPEndPointSPtr_t>(udpEndPointPool_,
                                                  "UDP End Point");
}

UDPEndPointUPtr_t MemoryPoolUnit::reserveUDPEndPointUPtr() {
    return constructObjectUPtr<UDPEndPointUPtr_t>(udpEndPointPool_,
                                                  "UDP End Point");
}

void MemoryPoolUnit::releaseUDPEndPointPtr(UDPEndPointPtr_t endPoint) {
    releaseObjectPtr(endPoint,
                     udpEndPointPool_,
                     "UDP End Point");
}

UDPSocketPtr_t MemoryPoolUnit::reserveUDPSocketPtr(boost::asio::io_context& ioService) {
    return constructObjectPtr<UDPSocketPtr_t>(udpSocketPool_,
                                              "UDP Socket",
                                              ioService);
}

UDPSocketPtr_t MemoryPoolUnit::reserveUDPSocketPtr(boost::asio::io_context& ioService,
                                                   const UDPEndPoint_t& bindData) {
    return constructObjectPtr<UDPSocketPtr_t>(udpSocketPool_,
                                              "UDP Socket (with bind data)",
                                              ioService,
                                              bindData);
}

UDPSocketSPtr_t MemoryPoolUnit::reserveUDPSocketSPtr(boost::asio::io_context& ioService) {
    return constructObjectSPtr<UDPSocketSPtr_t>(udpSocketPool_,
                                                "UDP Socket",
                                                ioService);
}

UDPSocketSPtr_t MemoryPoolUnit::reserveUDPSocketSPtr(boost::asio::io_context& ioService,
                                                     const UDPEndPoint_t& bindData) {
    return constructObjectSPtr<UDPSocketSPtr_t>(udpSocketPool_,
                                                "UDP Socket (with bind data)",
                                                ioService,
                                                bindData);
}

UDPSocketUPtr_t MemoryPoolUnit::reserveUDPSocketUPtr(boost::asio::io_context& ioService) {
    return constructObjectUPtr<UDPSocketUPtr_t>(udpSocketPool_,
                                                "UDP Socket",
                                                ioService);
}

UDPSocketUPtr_t MemoryPoolUnit::reserveUDPSocketUPtr(boost::asio::io_context& ioService,
                                                     const UDPEndPoint_t& bindData) {
    return constructObjectUPtr<UDPSocketUPtr_t>(udpSocketPool_,
                                                "UDP Socket (with bind data)",
                                                ioService,
                                                bindData);
}

void MemoryPoolUnit::releaseUDPSocketPtr(UDPSocketPtr_t sock) {
    releaseObjectPtr(sock,
                     udpSocketPool_,
                     "UDP Socket");
}

TCPEndPointPtr_t MemoryPoolUnit::reserveTCPEndPointPtr() {
    return constructObjectPtr<TCPEndPointPtr_t>(tcpEndPointPool_,
                                                "TCP End Point");
}

TCPEndPointSPtr_t MemoryPoolUnit::reserveTCPEndPointSPtr() {
    return constructObjectSPtr<TCPEndPointSPtr_t>(tcpEndPointPool_,
                                                  "TCP End Point");
}

TCPEndPointUPtr_t MemoryPoolUnit::reserveTCPEndPointUPtr() {
    return constructObjectUPtr<TCPEndPointUPtr_t>(tcpEndPointPool_,
                                                  "TCP End Point");
}

void MemoryPoolUnit::releaseTCPEndPointPtr(TCPEndPointPtr_t endPoint) {
    releaseObjectPtr(endPoint,
                     tcpEndPointPool_,
                     "TCP End Point");
}

TCPAcceptorPtr_t MemoryPoolUnit::reserveTCPAcceptorPtr(boost::asio::io_context& ioService) {
    return constructObjectPtr<TCPAcceptorPtr_t>(tcpAcceptorPool_,
                                                "TCP Acceptor",
                                                ioService);
}

TCPAcceptorPtr_t MemoryPoolUnit::reserveTCPAcceptorPtr(boost::asio::io_context& ioService,
                                                       const TCPEndPoint_t& bindData,
                                                       const bool addrReuse /*= true*/) {
    return constructObjectPtr<TCPAcceptorPtr_t>(tcpAcceptorPool_,
                                                "TCP Acceptor (with bind data)",
                                                ioService,
                                                bindData,
                                                addrReuse);
}

TCPAcceptorSPtr_t MemoryPoolUnit::reserveTCPAcceptorSPtr(boost::asio::io_context& ioService) {
    return constructObjectSPtr<TCPAcceptorSPtr_t>(tcpAcceptorPool_,
                                                  "TCP Acceptor",
                                                  ioService);
}

TCPAcceptorSPtr_t MemoryPoolUnit::reserveTCPAcceptorSPtr(boost::asio::io_context& ioService,
                                                         const TCPEndPoint_t& bindData,
                                                         const bool addrReuse /*= true*/) {
     return constructObjectSPtr<TCPAcceptorSPtr_t>(tcpAcceptorPool_,
                                                   "TCP Acceptor (with bind data)",
                                                   ioService,
                                                   bindData,
                                                   addrReuse);
}

TCPAcceptorUPtr_t MemoryPoolUnit::reserveTCPAcceptorUPtr(boost::asio::io_context& ioService) {
    return constructObjectUPtr<TCPAcceptorUPtr_t>(tcpAcceptorPool_,
                                                  "TCP Acceptor",
                                                  ioService);
}

TCPAcceptorUPtr_t MemoryPoolUnit::reserveTCPAcceptorUPtr(boost::asio::io_context& ioService,
                                                         const TCPEndPoint_t& bindData,
                                                         const bool addrReuse /*= true*/) {
    return constructObjectUPtr<TCPAcceptorUPtr_t>(tcpAcceptorPool_,
                                                  "TCP Acceptor (with bind data)",
                                                  ioService,
                                                  bindData,
                                                  addrReuse);
}

void MemoryPoolUnit::releaseTCPAcceptorPtr(TCPAcceptorPtr_t sock) {
    releaseObjectPtr(sock,
                     tcpAcceptorPool_,
                     "TCP Acceptor");
}

TCPSocketPtr_t MemoryPoolUnit::reserveTCPSocketPtr(boost::asio::io_context& ioService) {
    return constructObjectPtr<TCPSocketPtr_t>(tcpSocketPool_,
                                              "TCP Socket",
                                              ioService);
}

TCPSocketPtr_t MemoryPoolUnit::reserveTCPSocketPtr(boost::asio::io_context& ioService,
                                                   const TCPEndPoint_t& bindData) {
    return constructObjectPtr<TCPSocketPtr_t>(tcpSocketPool_,
                                              "TCP Socket (with bind data)",
                                              ioService,
                                              bindData);
}

TCPSocketSPtr_t MemoryPoolUnit::reserveTCPSocketSPtr(boost::asio::io_context& ioService) {
    return constructObjectSPtr<TCPSocketSPtr_t>(tcpSocketPool_,
                                                "TCP Socket",
                                                ioService);
}

TCPSocketSPtr_t MemoryPoolUnit::reserveTCPSocketSPtr(boost::asio::io_context& ioService,
                                                     const TCPEndPoint_t& bindData) {
    return constructObjectSPtr<TCPSocketSPtr_t>(tcpSocketPool_,
                                                "TCP Socket (with bind data)",
                                                ioService,
                                                bindData);
}

TCPSocketUPtr_t MemoryPoolUnit::reserveTCPSocketUPtr(boost::asio::io_context& ioService) {
    return constructObjectUPtr<TCPSocketUPtr_t>(tcpSocketPool_,
                                                "TCP Socket",
                                                ioService);
}

TCPSocketUPtr_t MemoryPoolUnit::reserveTCPSocketUPtr(boost::asio::io_context& ioService,
                                                     const TCPEndPoint_t& bindData) {
    return constructObjectUPtr<TCPSocketUPtr_t>(tcpSocketPool_,
                                                "TCP Socket (with bind data)",
                                                ioService,
                                                bindData);
}

void MemoryPoolUnit::releaseTCPSocketPtr(TCPSocketPtr_t sock) {
    releaseObjectPtr(sock,
                     tcpSocketPool_,
                     "TCP Socket");
}

DeadlineTimerPtr_t MemoryPoolUnit::reserveDeadlineTimerPtr(boost::asio::io_context& ioService) {
    return constructObjectPtr<DeadlineTimerPtr_t>(deadlineTimerPool_,
                                                  "Deadline Timer",
                                                  ioService);
}

DeadlineTimerSPtr_t MemoryPoolUnit::reserveDeadlineTimerSPtr(boost::asio::io_context& ioService) {
      return constructObjectSPtr<DeadlineTimerSPtr_t>(deadlineTimerPool_,
                                                      "Deadline Timer",
                                                      ioService);
}

DeadlineTimerUPtr_t MemoryPoolUnit::reserveDeadlineTimerUPtr(boost::asio::io_context& ioService) {
    return constructObjectUPtr<DeadlineTimerUPtr_t>(deadlineTimerPool_,
                                                    "Deadline Timer",
                                                    ioService);
}

void MemoryPoolUnit::releaseDeadlineTimerPtr(DeadlineTimerPtr_t timer) {
    releaseObjectPtr(timer,
                     deadlineTimerPool_,
                     "Deadline Timer");
}

AtomicBoolPtr_t MemoryPoolUnit::reserveAtomicBoolPtr(const bool v /*= false*/) {
    return constructObjectPtr<AtomicBoolPtr_t>(atomicBoolPool_,
                                               "Atomic Bool",
                                               v);
}

AtomicBoolSPtr_t MemoryPoolUnit::reserveAtomicBoolSPtr(const bool v /*= false*/) {
    return constructObjectSPtr<AtomicBoolSPtr_t>(atomicBoolPool_,
                                                 "Atomic Bool",
                                                 v);
}

AtomicBoolUPtr_t MemoryPoolUnit::reserveAtomicBoolUPtr(const bool v /*= false*/) {
    return constructObjectUPtr<AtomicBoolUPtr_t>(atomicBoolPool_,
                                                 "Atomic Bool",
                                                 v);
}

void MemoryPoolUnit::releaseAtomicBoolPtr(AtomicBoolPtr_t ab) {
    releaseObjectPtr(ab,
                     atomicBoolPool_,
                     "Atomic Bool");
}

BufferPtr_t MemoryPoolUnit::reservePacketBufferPtr() {
    const std::size_t BufferSize = sizeof(std::byte) * getPacketBufferSize();
    return BufferPtr_t(packetBufferPool_.allocate(BufferSize));
}

BufferSPtr_t MemoryPoolUnit::reservePacketBufferSPtr() {
    using TypePtr_t = std::add_pointer_t<BufferSPtr_t::element_type>;
    auto p = reservePacketBufferPtr();
    GL_FORKED_LOG_DEBUGT(getTid(),
                         "%s: [%p]",
                         __FUNCTION__,
                         static_cast<void*>(p));
    auto deleter = [&](TypePtr_t p) {
        GL_FORKED_LOG_DEBUGT(getTid(),
                             "%s(deleter)(%p)",
                             __FUNCTION__,
                             static_cast<void*>(p));
        releasePacketBufferPtr(p);
    };
    return BufferSPtr_t(p, deleter);
}

BufferUPtr_t MemoryPoolUnit::reservePacketBufferUPtr() {
    using Type_t = BufferSPtr_t::element_type;
    using PoolDeleter_t = PoolDeleter<Type_t>;

    auto p = reservePacketBufferPtr();
    auto deleter = PoolDeleter_t{packetBufferPool_};

    GL_FORKED_LOG_DEBUGT(getTid(),
                         "%s: [%p]",
                         __FUNCTION__,
                         static_cast<void*>(p));

    return BufferUPtr_t(p, std::move(deleter));
}

void MemoryPoolUnit::releasePacketBufferPtr(BufferPtr_t buffer) {
    const std::size_t BufferSize = sizeof(std::byte) * getPacketBufferSize();
    packetBufferPool_.deallocate(buffer, BufferSize);
}

}  // namespace Tools
}  // namespace Defender
