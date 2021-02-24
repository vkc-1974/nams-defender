// File		:MemoryPoolUnit.cpp
// Author	:Victor Kovalevich
// Created	:Wed Nov 18 00:26:14 2020
#include "Defender/Tools/MemoryPoolUnit.h"
#include <type_traits>

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;

namespace {

template <class T, class Pool> class PoolAllocator: public std::allocator<T> {
public:
    using value_type = T;
    using pool_type = Pool;

    PoolAllocator(pool_type* pool, const char* description) noexcept
        : pool_(pool),
          description_(description) {
    }

    // template <class U, class P> constexpr PoolAllocator(const PoolAllocator<U, P>& o) noexcept
    PoolAllocator(const PoolAllocator& o) noexcept
        : std::allocator<T>(o),
          pool_(o.pool_),
          description_(o.description_) {
    }

    value_type* allocate(std::size_t n) {
        value_type* res = pool_->malloc();
        if (res == nullptr) {
            GL_FORKED_LOG_THROW(std::runtime_error(std::string("Unable to get another [") +
                                                   std::string(description_) +
                                                   std::string("] instance")));
        }
        return res;
    }

    void deallocate(value_type* p, std::size_t n) noexcept {
        if (p) {
            pool_->free(p);
        }
    }

private:
    pool_type* pool_;
    const char* description_;
};

template <class T1,
          class T2,
          class Pool1,
          class Pool2>
constexpr bool operator==(const PoolAllocator<T1, Pool1>&,
                          const PoolAllocator<T2, Pool2>&) noexcept {
    return true;
}

template <class T1,
          class T2,
          class Pool1,
          class Pool2>
constexpr bool operator!=(const PoolAllocator<T1, Pool1>&,
                          const PoolAllocator<T2, Pool2>&) noexcept {
    return false;
}

template <class Ptr,
          class Pool = boost::object_pool<typename std::remove_pointer<Ptr>::type>,
          class... Args>
Ptr constructObjectPtr(Pool& pool,
                       const char* description,
                       Args&&... args) {
    Ptr res = pool.construct(std::forward<Args>(args)...);
    if (res == nullptr) {
        GL_FORKED_LOG_THROW(std::runtime_error(std::string("Unable to get another ") +
                                               std::string(description) +
                                               std::string(" instance")));
    }
    return res;
}

template <class SPtr,
          class Pool = boost::object_pool<typename SPtr::element_type>,
          class... Args>
SPtr constructObjectSPtr(Pool& pool,
                         const char* description,
                         Args&&... args) {
    using Type_t = typename SPtr::element_type;
    using Allocator_t = PoolAllocator<Type_t, Pool>;
    Allocator_t a(&pool, description);
    return std::allocate_shared<Type_t, Allocator_t>(a,
                                                     std::forward<Args>(args)...);
}

template <class Ptr,
          class Pool = boost::pool<>>
Ptr mallocPtr(Pool& pool,
              const char* description) {
    Ptr res = reinterpret_cast<Ptr> /*static_cast<Ptr>*/ (pool.malloc());
    if (res == nullptr) {
        GL_FORKED_LOG_THROW(std::runtime_error(std::string("Unable to get another ") +
                                               std::string(description) +
                                               std::string(" instance")));
    }
    return res;
}

}  // namespace

namespace Defender {
namespace Tools {
MemoryPoolUnit::MemoryPoolUnit(const std::size_t packetBufferSize,
                               const std::size_t packetBufferPoolSize,
                               const std::size_t udpPoolSize,
                               const std::size_t tcpPoolSize)
    : sipRequestMessagePool_(packetBufferPoolSize),
      sipResponseMessagePool_(packetBufferPoolSize),
      udpEndPointPool_(packetBufferPoolSize),
      udpSocketPool_(udpPoolSize),
      tcpEndPointPool_(packetBufferPoolSize),
      tcpAcceptorPool_(tcpPoolSize),
      tcpSocketPool_(packetBufferPoolSize),
      deadlineTimerPool_(packetBufferPoolSize),
      atomicBoolPool_(udpPoolSize),
      packetBufferPool_(packetBufferSize /*, packetBufferPoolSize*/) {
}

MemoryPoolUnit::~MemoryPoolUnit() {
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
    return SIPRequestMessageUPtr_t(sipRequestMessagePool_.construct(),
                                   sipRequestMessagePool_);
}

void MemoryPoolUnit::releaseSIPRequestMessagePtr(SIPRequestMessagePtr_t msg) {
    sipRequestMessagePool_.destroy(msg);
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
    return SIPResponseMessageUPtr_t(sipResponseMessagePool_.construct(status,
                                                                      requestMsg),
                                    sipResponseMessagePool_);
}

SIPResponseMessageUPtr_t MemoryPoolUnit::reserveSIPResponseMessageUPtr(const SIPRequestMessageSPtr_t& requestMsg) {
    return SIPResponseMessageUPtr_t(sipResponseMessagePool_.construct(requestMsg),
                                    sipResponseMessagePool_);
}

void MemoryPoolUnit::releaseSIPResponseMessagePtr(SIPResponseMessagePtr_t msg) {
    sipResponseMessagePool_.destroy(msg);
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
    return UDPEndPointUPtr_t(udpEndPointPool_.construct(),
                             udpEndPointPool_);
}

void MemoryPoolUnit::releaseUDPEndPointPtr(UDPEndPointPtr_t endPoint) {
    udpEndPointPool_.destroy(endPoint);
}

UDPSocketPtr_t MemoryPoolUnit::reserveUDPSocketPtr(boost::asio::io_service& ioService) {
    return constructObjectPtr<UDPSocketPtr_t>(udpSocketPool_,
                                              "UDP Socket",
                                              ioService);
}

UDPSocketPtr_t MemoryPoolUnit::reserveUDPSocketPtr(boost::asio::io_service& ioService,
                                                   const UDPEndPoint_t& bindData) {
    return constructObjectPtr<UDPSocketPtr_t>(udpSocketPool_,
                                              "UDP Socket (with bind data)",
                                              ioService,
                                              bindData);
}

UDPSocketSPtr_t MemoryPoolUnit::reserveUDPSocketSPtr(boost::asio::io_service& ioService) {
    return constructObjectSPtr<UDPSocketSPtr_t>(udpSocketPool_,
                                                "UDP Socket",
                                                ioService);
}

UDPSocketSPtr_t MemoryPoolUnit::reserveUDPSocketSPtr(boost::asio::io_service& ioService,
                                                     const UDPEndPoint_t& bindData) {
    return constructObjectSPtr<UDPSocketSPtr_t>(udpSocketPool_,
                                                "UDP Socket (with bind data)",
                                                ioService,
                                                bindData);
}

UDPSocketUPtr_t MemoryPoolUnit::reserveUDPSocketUPtr(boost::asio::io_service& ioService) {
    return UDPSocketUPtr_t(udpSocketPool_.construct(ioService),
                           udpSocketPool_);
}

UDPSocketUPtr_t MemoryPoolUnit::reserveUDPSocketUPtr(boost::asio::io_service& ioService,
                                                     const UDPEndPoint_t& bindData) {
    return UDPSocketUPtr_t(udpSocketPool_.construct(ioService, bindData),
                           udpSocketPool_);
}

void MemoryPoolUnit::releaseUDPSocketPtr(UDPSocketPtr_t sock) {
    udpSocketPool_.destroy(sock);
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
    return TCPEndPointUPtr_t(tcpEndPointPool_.construct(),
                             tcpEndPointPool_);
}

void MemoryPoolUnit::releaseTCPEndPointPtr(TCPEndPointPtr_t endPoint) {
    tcpEndPointPool_.destroy(endPoint);
}

TCPAcceptorPtr_t MemoryPoolUnit::reserveTCPAcceptorPtr(boost::asio::io_service& ioService) {
    return constructObjectPtr<TCPAcceptorPtr_t>(tcpAcceptorPool_,
                                                "TCP Acceptor",
                                                ioService);
}

TCPAcceptorPtr_t MemoryPoolUnit::reserveTCPAcceptorPtr(boost::asio::io_service& ioService,
                                                       const TCPEndPoint_t& bindData,
                                                       const bool addrReuse /*= true*/) {
    return constructObjectPtr<TCPAcceptorPtr_t>(tcpAcceptorPool_,
                                                "TCP Acceptor (with bind data)",
                                                ioService,
                                                bindData,
                                                addrReuse);
}

TCPAcceptorSPtr_t MemoryPoolUnit::reserveTCPAcceptorSPtr(boost::asio::io_service& ioService) {
    return constructObjectSPtr<TCPAcceptorSPtr_t>(tcpAcceptorPool_,
                                                  "TCP Acceptor",
                                                  ioService);
}

TCPAcceptorSPtr_t MemoryPoolUnit::reserveTCPAcceptorSPtr(boost::asio::io_service& ioService,
                                                         const TCPEndPoint_t& bindData,
                                                         const bool addrReuse /*= true*/) {
    return constructObjectSPtr<TCPAcceptorSPtr_t>(tcpAcceptorPool_,
                                                  "TCP Acceptor (with bind data)",
                                                  ioService,
                                                  bindData,
                                                  addrReuse);
}

TCPAcceptorUPtr_t MemoryPoolUnit::reserveTCPAcceptorUPtr(boost::asio::io_service& ioService) {
    return TCPAcceptorUPtr_t(tcpAcceptorPool_.construct(ioService),
                             tcpAcceptorPool_);
}

TCPAcceptorUPtr_t MemoryPoolUnit::reserveTCPAcceptorUPtr(boost::asio::io_service& ioService,
                                                         const TCPEndPoint_t& bindData,
                                                         const bool addrReuse /*= true*/) {
    return TCPAcceptorUPtr_t(tcpAcceptorPool_.construct(ioService, bindData, addrReuse),
                             tcpAcceptorPool_);
}

void MemoryPoolUnit::releaseTCPAcceptorPtr(TCPAcceptorPtr_t sock) {
    tcpAcceptorPool_.destroy(sock);
}

TCPSocketPtr_t MemoryPoolUnit::reserveTCPSocketPtr(boost::asio::io_service& ioService) {
    return constructObjectPtr<TCPSocketPtr_t>(tcpSocketPool_,
                                              "TCP Socket",
                                              ioService);
}

TCPSocketPtr_t MemoryPoolUnit::reserveTCPSocketPtr(boost::asio::io_service& ioService,
                                                   const TCPEndPoint_t& bindData) {
    return constructObjectPtr<TCPSocketPtr_t>(tcpSocketPool_,
                                              "TCP Socket (with bind data)",
                                              ioService,
                                              bindData);
}

TCPSocketSPtr_t MemoryPoolUnit::reserveTCPSocketSPtr(boost::asio::io_service& ioService) {
    return constructObjectSPtr<TCPSocketSPtr_t>(tcpSocketPool_,
                                                "TCP Socket",
                                                ioService);
}

TCPSocketSPtr_t MemoryPoolUnit::reserveTCPSocketSPtr(boost::asio::io_service& ioService,
                                                     const TCPEndPoint_t& bindData) {
    return constructObjectSPtr<TCPSocketSPtr_t>(tcpSocketPool_,
                                                "TCP Socket (with bind data)",
                                                ioService,
                                                bindData);
}

TCPSocketUPtr_t MemoryPoolUnit::reserveTCPSocketUPtr(boost::asio::io_service& ioService) {
    return TCPSocketUPtr_t(tcpSocketPool_.construct(ioService),
                           tcpSocketPool_);
}

TCPSocketUPtr_t MemoryPoolUnit::reserveTCPSocketUPtr(boost::asio::io_service& ioService,
                                                     const TCPEndPoint_t& bindData) {
    return TCPSocketUPtr_t(tcpSocketPool_.construct(ioService, bindData),
                           tcpSocketPool_);
}

void MemoryPoolUnit::releaseTCPSocketPtr(TCPSocketPtr_t sock) {
    tcpSocketPool_.destroy(sock);
}

DeadlineTimerPtr_t MemoryPoolUnit::reserveDeadlineTimerPtr(boost::asio::io_service& ioService) {
    return constructObjectPtr<DeadlineTimerPtr_t>(deadlineTimerPool_,
                                                  "Deadline Timer",
                                                  ioService);
}

DeadlineTimerSPtr_t MemoryPoolUnit::reserveDeadlineTimerSPtr(boost::asio::io_service& ioService) {
    return constructObjectSPtr<DeadlineTimerSPtr_t>(deadlineTimerPool_,
                                                    "Deadline Timer",
                                                    ioService);
}

DeadlineTimerUPtr_t MemoryPoolUnit::reserveDeadlineTimerUPtr(boost::asio::io_service& ioService) {
    return DeadlineTimerUPtr_t(deadlineTimerPool_.construct(ioService),
                               deadlineTimerPool_);
}

void MemoryPoolUnit::releaseDeadlineTimerPtr(DeadlineTimerPtr_t timer) {
    deadlineTimerPool_.destroy(timer);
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
    return AtomicBoolUPtr_t(atomicBoolPool_.construct(v),
                            atomicBoolPool_);
}

void MemoryPoolUnit::releaseAtomicBoolPtr(AtomicBoolPtr_t ab) {
    atomicBoolPool_.destroy(ab);
}

std::size_t MemoryPoolUnit::getPacketBufferSize() const {
    return packetBufferPool_.get_requested_size();
}

BufferPtr_t MemoryPoolUnit::reservePacketBufferPtr() {
    return mallocPtr<BufferPtr_t>(packetBufferPool_, "Data Buffer");
}

BufferSPtr_t MemoryPoolUnit::reservePacketBufferSPtr() {
    auto p = reservePacketBufferPtr();
    GL_FORKED_LOG_DEBUGT(getTid(),
                         "%s: [%p]",
                         __FUNCTION__,
                         static_cast<void*>(p));
    auto deleter = [&](BufferSPtr_t::element_type* p) {
        GL_FORKED_LOG_DEBUGT(getTid(),
                             "%s(deleter)(%p)",
                             __FUNCTION__,
                             static_cast<void*>(p));
        packetBufferPool_.free(p);
    };
    return std::shared_ptr<BufferSPtr_t::element_type>(p, deleter);
}

BufferUPtr_t MemoryPoolUnit::reservePacketBufferUPtr() {
    auto* p = reinterpret_cast<BufferUPtr_t::element_type*> /*static_cast<BufferUPtr_t::element_type*>*/ (packetBufferPool_.malloc());
    return BufferUPtr_t(p, packetBufferPool_);
}

void MemoryPoolUnit::releasePacketBufferPtr(BufferPtr_t buffer) {
    packetBufferPool_.free(buffer);
}

}  // namespace Tools
}  // namespace Defender
