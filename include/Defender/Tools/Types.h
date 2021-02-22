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

//!
//! @defgroup memory_management Data structures and routines used for fast memory allocation operations
//!

namespace Defender {
namespace Tools {

//!
//! @ingroup memory_management
//!
//! @brief Class template implementing object delete operation
//!        used by std::unique_ptr<> specialization
//!
//! @tparam T object type
//! @tparam Pool object memory pool type used for fast memory allocation
//!              operations
//!
template <class T, class Pool /*= boost::object_pool<T>*/>
class PoolDeleter {
public:
    //!
    //! @brief Constructor
    //!
    //! @param[in] pool object memory pool
    //!
    PoolDeleter(Pool& pool)
        : pool_(pool) {
    }

    //!
    //! @brief Function operator intended to release passed object in the
    //!        proper way (put it back into memory pool)
    //!
    //! @param[in] p object to be deleted (relesed)
    //!
    void operator()(T* p) const {
        pool_.destroy(p);
    }

private:
    //!
    //! The reference to object memory pool
    //!
    Pool& pool_;
};

//!
//! @ingroup memory_management
//!
//! @brief Class template implementing buffer delete operation
//!        used by std::unique_ptr<> specialization
//!
//! @tparam T buffer type
//! @tparam Pool memory pool type
//!
template <class T, class Pool /*= boost::pool<>*/>
class PoolReleaser {
public:
    //!
    //! @brief Constructor
    //!
    //! @param[in] pool memory pool
    //!
    PoolReleaser(Pool& pool)
        : pool_(pool) {
    }

    //!
    //! @brief Function operator intended to release passed buffer in the
    //!        proper way (put it back into memory pool)
    //!
    //! @param[in] p buffer to be relesed
    //!
    void operator()(T* p) const {
        pool_.free(p);
    }

private:
    //!
    //! The reference to buffer memory pool
    //!
    Pool& pool_;
};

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
    LockedSocket(boost::asio::io_service& ioService)
        : busy_(false),
          socket_(ioService) {
    }

    //!
    //! @brief Create a socket and bind it to passed end point address
    //!
    //! @param[in] ioService ASIO service context
    //! @param[in] bindData end point address to bind the socket to
    //!
    LockedSocket(boost::asio::io_service& ioService,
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

//!
//! @ingroup memory_management
//!
//! @brief Unique Pointer to an object
//!
//! @tparam T object type
//!
template <class T> using PoolObjUPtr = std::unique_ptr<T, PoolDeleter<T, boost::object_pool<T>>>;

//!
//! @ingroup memory_management
//!
//! @brief Unique Pointer to a buffer
//!
//! @tparam T buffer type
//!
template <class T> using PoolUPtr = std::unique_ptr<T, PoolReleaser<T, boost::pool<>>>;

//!
//! @ingroup memory_management
//!
//! @brief Raw pointer
//!
//! @tparam T object/buffer type
//!
template <class T> using Ptr = T*;

using IPAddress_t = boost::asio::ip::address;
using IPAddressPtr_t = Ptr<IPAddress_t>;
using IPAddressSPtr_t = std::shared_ptr<IPAddress_t>;
using IPAddressUPtr_t = PoolObjUPtr<IPAddress_t>;

using DeadlineTimer_t = boost::asio::deadline_timer;
using DeadlineTimerPtr_t = Ptr<DeadlineTimer_t>;
using DeadlineTimerSPtr_t = std::shared_ptr<DeadlineTimer_t>;
using DeadlineTimerUPtr_t = PoolObjUPtr<DeadlineTimer_t>;

using UDPEndPoint_t = boost::asio::ip::udp::endpoint;
using UDPEndPointPtr_t = Ptr<UDPEndPoint_t>;
using UDPEndPointSPtr_t = std::shared_ptr<UDPEndPoint_t>;
using UDPEndPointUPtr_t = PoolObjUPtr<UDPEndPoint_t>;

using UDPSocket_t = LockedSocket<boost::asio::ip::udp::socket, UDPEndPoint_t>;
using UDPSocketPtr_t = Ptr<UDPSocket_t>;
using UDPSocketSPtr_t = std::shared_ptr<UDPSocket_t>;
using UDPSocketUPtr_t = PoolObjUPtr<UDPSocket_t>;

using TCPAcceptor_t = boost::asio::ip::tcp::acceptor;
using TCPAcceptorPtr_t = Ptr<TCPAcceptor_t>;
using TCPAcceptorSPtr_t = std::shared_ptr<TCPAcceptor_t>;
using TCPAcceptorUPtr_t = PoolObjUPtr<TCPAcceptor_t>;

using TCPEndPoint_t = boost::asio::ip::tcp::endpoint;
using TCPEndPointPtr_t = Ptr<TCPEndPoint_t>;
using TCPEndPointSPtr_t = std::shared_ptr<TCPEndPoint_t>;
using TCPEndPointUPtr_t = PoolObjUPtr<TCPEndPoint_t>;

using TCPSocket_t = LockedSocket<boost::asio::ip::tcp::socket, TCPEndPoint_t>;
using TCPSocketPtr_t = Ptr<TCPSocket_t>;
using TCPSocketSPtr_t = std::shared_ptr<TCPSocket_t>;
using TCPSocketUPtr_t = PoolObjUPtr<TCPSocket_t>;

using BufferPtr_t = Defender::Common::BufferPtr_t;
using BufferSPtr_t = std::shared_ptr<std::remove_pointer<BufferPtr_t>::type>;
using BufferUPtr_t = PoolUPtr<std::remove_pointer<BufferPtr_t>::type>;

using AtomicBool_t = std::atomic_bool;
using AtomicBoolPtr_t = Ptr<AtomicBool_t>;
using AtomicBoolSPtr_t = std::shared_ptr<AtomicBool_t>;
using AtomicBoolUPtr_t = PoolObjUPtr<AtomicBool_t>;

}  // namespace Tools
}  // namespace Defender
