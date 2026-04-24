// File		:Types.h
// Author	:Victor Kovalevich
// Created	:Wed Dec  2 23:41:55 2020
#pragma once

#include "Defender/Common/ForkedLog.h"
#include <boost/asio.hpp>
#include <boost/pool/object_pool.hpp>
#include <memory>
#include <atomic>
#include <type_traits>
#include <memory_resource>

//!
//! @defgroup memory_management Data structures and routines used for fast memory allocation operations
//!

namespace Defender {
namespace Tools {

//!
//! @ingroup defender_app
//!
//! @brief Socket wrapper used to order outbound traffic
//!
//! @details As SIP requests are processed in parallel mode it is very important
//!          to publish response messges consistently (without unexpected
//!          overlapping if response message is quite large and takes more than
//!          a TCP or UDP packet); given template provides exta locking facility
//!          to order data sending via the same socket instance: a response
//!          pulishing is done step by step; new send task cannot be started
//!          until previous one is over
//!
//! @tparam Socket Socket type
//! @tparam BindData source/destination address data type
//!
template <class Socket,
          class BindData>
class LockedSocket {
public:
    using Socket_t = Socket;
    using BindData_t = BindData;

    //!
    //! @brief Create not bound socket
    //!
    //! @param[in] ioService ASIO service context
    //!
    LockedSocket(boost::asio::io_context& ioService)
        : busy_(false),
          socket_(ioService) {
    }

    //!
    //! @brief Create a socket and bind it to passed end point address
    //!
    //! @param[in] ioService ASIO service context
    //! @param[in] bindData end point address to bind the socket to
    //!
    LockedSocket(boost::asio::io_context& ioService,
                 const BindData_t& bindData)
        : busy_(false),
          socket_(ioService, bindData) {
    }

    LockedSocket() = delete;
    LockedSocket(const LockedSocket&) = delete;
    LockedSocket(LockedSocket&&) = delete;
    ~LockedSocket() = default;

    //!
    //! @brief Examine if socket instance can be used for writing
    //!        (there is no any sending procedure activated)
    //!
    //! @return socket's busy state
    //!
    bool busy() const {
        return busy_.load(std::memory_order_relaxed);
    }

    //!
    //! @brief Try to reserve socket for exclusive access to do a data send
    //!        operation
    //!
    //! @return `true` if exclusive access to socket instance has been given;
    //!         `false` if there is another not completed yet data sending
    //!         operation actiated
    //!
    bool reserve() {
        bool expected = false;
        return busy_.compare_exchange_strong(expected,
                                             true,
                                             std::memory_order_acquire,
                                             std::memory_order_relaxed);
    }

    //!
    //! @brief Complete data sending operation and release locked socket
    //!
    //! @return `true` if socket has been released properly; `false` if there is
    //!         no lock operation activated
    //!
    bool release() {
        bool expected = true;
        return busy_.compare_exchange_strong(expected,
                                             false,
                                             std::memory_order_release,
                                             std::memory_order_relaxed);
    }

    //!
    //! @brief Get access to wrapped socket instance
    //!
    //! @return encapsulated socket instance
    //!
    Socket_t& socket() {
        return socket_;
    }

    //!
    //! @brief Get access to wrapped socket instance
    //!
    //! @return encapsulated socket instance
    //!
    const Socket_t& socket() const {
        return socket_;
    }

private:
    //!
    //! Busy state
    //!
    mutable std::atomic_bool busy_;

    //!
    //! Socket instance
    //!
    Socket socket_;
};

using MemoryPool_t = std::pmr::unsynchronized_pool_resource;

template <class Type,
          class MemoryResourcePool = MemoryPool_t>
struct PoolDeleter {
    using Type_t = Type;
    using TypePtr_t = std::add_pointer_t<Type_t>;
    using PoolType_t = MemoryResourcePool;

    PoolType_t& pool_;

    void operator()(TypePtr_t ptr) const noexcept {
        if (ptr) {
            // Pull the memory segment back into the pool
            pool_.deallocate(ptr, sizeof(Type_t), alignof(Type_t));
        }
    }
};

//!
//! @ingroup memory_management
//!
//! @brief Raw pointer
//!
//! @tparam T object/buffer type
//!
template <class T> using Pointer = std::add_pointer_t<T>;

template <class T> using SharedPointer = std::shared_ptr<T>;

template <class T, class Deleter = PoolDeleter<T>> using UniquePointer = std::unique_ptr<T, Deleter>;

using IPAddress_t = boost::asio::ip::address;
using IPAddressPtr_t = Pointer<IPAddress_t>;
using IPAddressSPtr_t = SharedPointer<IPAddress_t>;
using IPAddressUPtr_t = UniquePointer<IPAddress_t>;

using DeadlineTimer_t = boost::asio::steady_timer;
using DeadlineTimerPtr_t = Pointer<DeadlineTimer_t>;
using DeadlineTimerSPtr_t = SharedPointer<DeadlineTimer_t>;
using DeadlineTimerUPtr_t = UniquePointer<DeadlineTimer_t>;

using UDPEndPoint_t = boost::asio::ip::udp::endpoint;
using UDPEndPointPtr_t = Pointer<UDPEndPoint_t>;
using UDPEndPointSPtr_t = SharedPointer<UDPEndPoint_t>;
using UDPEndPointUPtr_t = UniquePointer<UDPEndPoint_t>;

using UDPSocket_t = LockedSocket<boost::asio::ip::udp::socket, UDPEndPoint_t>;
using UDPSocketPtr_t = Pointer<UDPSocket_t>;
using UDPSocketSPtr_t = SharedPointer<UDPSocket_t>;
using UDPSocketUPtr_t = UniquePointer<UDPSocket_t>;

using TCPAcceptor_t = boost::asio::ip::tcp::acceptor;
using TCPAcceptorPtr_t = Pointer<TCPAcceptor_t>;
using TCPAcceptorSPtr_t = SharedPointer<TCPAcceptor_t>;
using TCPAcceptorUPtr_t = UniquePointer<TCPAcceptor_t>;

using TCPEndPoint_t = boost::asio::ip::tcp::endpoint;
using TCPEndPointPtr_t = Pointer<TCPEndPoint_t>;
using TCPEndPointSPtr_t = SharedPointer<TCPEndPoint_t>;
using TCPEndPointUPtr_t = UniquePointer<TCPEndPoint_t>;

using TCPSocket_t = LockedSocket<boost::asio::ip::tcp::socket, TCPEndPoint_t>;
using TCPSocketPtr_t = Pointer<TCPSocket_t>;
using TCPSocketSPtr_t = SharedPointer<TCPSocket_t>;
using TCPSocketUPtr_t = UniquePointer<TCPSocket_t>;

using BufferPtr_t = Defender::Common::BufferPtr_t;
using BufferSPtr_t = SharedPointer<std::remove_pointer_t<BufferPtr_t>>;
using BufferUPtr_t = UniquePointer<std::remove_pointer_t<BufferPtr_t>>;

using AtomicBool_t = std::atomic_bool;
using AtomicBoolPtr_t = Pointer<AtomicBool_t>;
using AtomicBoolSPtr_t = SharedPointer<AtomicBool_t>;
using AtomicBoolUPtr_t = UniquePointer<AtomicBool_t>;

}  // namespace Tools
}  // namespace Defender
