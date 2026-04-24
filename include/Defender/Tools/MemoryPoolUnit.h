// File		:MemoryPoolUnit.h
// Author	:Victor Kovalevich
// Created	:Wed Nov 18 00:12:28 2020
#pragma once
#include "Defender/Tools/SIPMessages.h"
#include "Defender/Tools/Types.h"

namespace Defender {
namespace Tools {

struct MemoryPoolUnitOptions {
    //!
    //! @brief A packet size used to place an inbound/outbound SIP message
    //!
    //! @note SIP message can be large enough, SIP/UDP can take all the Ethernet
    //!        payload (1500 bytes), thus 2Kb seems to be a suitable size;
    //!        please pay your attention to it if you will change default value
    //!
    std::size_t packetBufferSize_     = 2048;

    //!
    //! @brief Initial amount of buffers for SIP messages to be allocated
    //!
    std::size_t packetBufferPoolSize_ = 8192;

    //!
    //! @brief Initial amount of packet buffers for UDP communications to be allocated
    //!
    std::size_t udpPoolSize_          = 4096;

    //!
    //! @brief Initial amount of packet buffers for UDP communications to be allocated
    //!
    std::size_t tcpPoolSize_          = 2048;
};

//!
//! @ingroup memory_management
//!
//! @brief Memory Pool Unit implementing fast memory allocation operations
//!
//! @details Memory Pool Unit uses a suite of memory pools to allocate/release
//!          the most often used types of objects:
//!          * SIP Request messages (@ref Defender::Tools::SIPRequestMessage)
//!          * SIP Response messages (@ref Defender::Tools::SIPResponseMessage)
//!          * TCP End Points (@ref Defender::Tools::TCPEndPoint_t)
//!          * UDP End Points (@ref Defender::Tools::UDPEndPoint_t)
//!          * TCP Sockets (@ref Defender::Tools::TCPSocket_t)
//!          * UDP Sockets (@ref Defender::Tools::UDPSocket_t)
//!          * Deadline Timers (@ref Defender::Tools::DeadlineTimer_t)
//!          * TCP Acceptors (@ref Defender::Tools::TCPAcceptor_t)
//!          * Atomic Booleans (@ref Defender::Tools::AtomicBool_t)
//!          * Packet Buffers (@ref Defender::Tools::BufferPtr_t)
//!
class MemoryPoolUnit {
public:

    using SIPRequestMessage_t = Defender::Tools::SIPRequestMessage;
    using SIPRequestMessagePtr_t = Defender::Tools::SIPRequestMessagePtr_t;
    using SIPRequestMessageSPtr_t = Defender::Tools::SIPRequestMessageSPtr_t;
    using SIPRequestMessageUPtr_t = Defender::Tools::SIPRequestMessageUPtr_t;

    using SIPResponseMessage_t = Defender::Tools::SIPResponseMessage;
    using SIPResponseMessagePtr_t = Defender::Tools::SIPResponseMessagePtr_t;
    using SIPResponseMessageSPtr_t = Defender::Tools::SIPResponseMessageSPtr_t;
    using SIPResponseMessageUPtr_t = Defender::Tools::SIPResponseMessageUPtr_t;

    using UDPEndPoint_t = Defender::Tools::UDPEndPoint_t;
    using UDPEndPointPtr_t = Defender::Tools::UDPEndPointPtr_t;
    using UDPEndPointSPtr_t = Defender::Tools::UDPEndPointSPtr_t;
    using UDPEndPointUPtr_t = Defender::Tools::UDPEndPointUPtr_t;

    using UDPSocket_t = Defender::Tools::UDPSocket_t;
    using UDPSocketPtr_t = Defender::Tools::UDPSocketPtr_t;
    using UDPSocketSPtr_t = Defender::Tools::UDPSocketSPtr_t;
    using UDPSocketUPtr_t = Defender::Tools::UDPSocketUPtr_t;

    using TCPEndPoint_t = Defender::Tools::TCPEndPoint_t;
    using TCPEndPointPtr_t = Defender::Tools::TCPEndPointPtr_t;
    using TCPEndPointSPtr_t = Defender::Tools::TCPEndPointSPtr_t;
    using TCPEndPointUPtr_t = Defender::Tools::TCPEndPointUPtr_t;

    using TCPAcceptor_t = Defender::Tools::TCPAcceptor_t;
    using TCPAcceptorPtr_t = Defender::Tools::TCPAcceptorPtr_t;
    using TCPAcceptorSPtr_t = Defender::Tools::TCPAcceptorSPtr_t;
    using TCPAcceptorUPtr_t = Defender::Tools::TCPAcceptorUPtr_t;

    using TCPSocket_t = Defender::Tools::TCPSocket_t ;
    using TCPSocketPtr_t = Defender::Tools::TCPSocketPtr_t ;
    using TCPSocketSPtr_t = Defender::Tools::TCPSocketSPtr_t ;
    using TCPSocketUPtr_t = Defender::Tools::TCPSocketUPtr_t ;

    using DeadlineTimer_t = Defender::Tools::DeadlineTimerPtr_t;
    using DeadlineTimerPtr_t = Defender::Tools::DeadlineTimerPtr_t;
    using DeadlineTimerSPtr_t = Defender::Tools::DeadlineTimerSPtr_t;
    using DeadlineTimerUPtr_t = Defender::Tools::DeadlineTimerUPtr_t;

    using AtomicBool_t = Defender::Tools::AtomicBool_t;
    using AtomicBoolPtr_t = Defender::Tools::AtomicBoolPtr_t;
    using AtomicBoolSPtr_t = Defender::Tools::AtomicBoolSPtr_t;
    using AtomicBoolUPtr_t = Defender::Tools::AtomicBoolUPtr_t;

    using BufferPtr_t = Defender::Tools::BufferPtr_t;
    using BufferSPtr_t = Defender::Tools::BufferSPtr_t;
    using BufferUPtr_t = Defender::Tools::BufferUPtr_t;

    MemoryPoolUnit(const MemoryPoolUnitOptions& opts = {});
    ~MemoryPoolUnit();

    MemoryPoolUnit(const MemoryPoolUnit&) = delete;
    MemoryPoolUnit(MemoryPoolUnit&&) = delete;
    MemoryPoolUnit& operator=(const MemoryPoolUnit&) = delete;
    MemoryPoolUnit& operator=(MemoryPoolUnit&&) = delete;

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @return raw pointer to allocated object
    //!
    SIPRequestMessagePtr_t reserveSIPRequestMessagePtr();

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    SIPRequestMessageSPtr_t reserveSIPRequestMessageSPtr();

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    SIPRequestMessageUPtr_t reserveSIPRequestMessageUPtr();

    //!
    //! @brief Release SIP Request message instance
    //!
    //! @param[in] msg raw pointer to the object to be released
    //!
    void releaseSIPRequestMessagePtr(SIPRequestMessagePtr_t msg);

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @param[in] requestMsg original SIP Request message
    //!
    //! @return raw pointer to allocated object
    //!
    SIPResponseMessagePtr_t reserveSIPResponseMessagePtr(const SIPRequestMessageSPtr_t& requestMsg);

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @param[in] status SIP Response status
    //! @param[in] requestMsg original SIP Request message
    //!
    //! @return raw pointer to allocated object
    //!
    SIPResponseMessagePtr_t reserveSIPResponseMessagePtr(const SIPResponseMessage::ResponseStatus status,
                                                         const SIPRequestMessageSPtr_t& requestMsg);

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @param[in] requestMsg original SIP Request message
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    SIPResponseMessageSPtr_t reserveSIPResponseMessageSPtr(const SIPRequestMessageSPtr_t& requestMsg);

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @param[in] status SIP Response status
    //! @param[in] requestMsg original SIP Request message
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    SIPResponseMessageSPtr_t reserveSIPResponseMessageSPtr(const SIPResponseMessage::ResponseStatus status,
                                                           const SIPRequestMessageSPtr_t& requestMsg);

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @param[in] requestMsg original SIP Request message
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    SIPResponseMessageUPtr_t reserveSIPResponseMessageUPtr(const SIPRequestMessageSPtr_t& requestMsg);

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @param[in] status SIP Response status
    //! @param[in] requestMsg original SIP Request message
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    SIPResponseMessageUPtr_t reserveSIPResponseMessageUPtr(const SIPResponseMessage::ResponseStatus status,
                                                           const SIPRequestMessageSPtr_t& requestMsg);

    //!
    //! @brief Release SIP Response message instance
    //!
    //! @param[in] msg raw pointer to the object to be released
    //!
    void releaseSIPResponseMessagePtr(SIPResponseMessagePtr_t msg);

    //!
    //! @brief Allocate a UDP End Point instance
    //!
    //! @return raw pointer to allocated object
    //!
    UDPEndPointPtr_t reserveUDPEndPointPtr();

    //!
    //! @brief Allocate a UDP End Point instance
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    UDPEndPointSPtr_t reserveUDPEndPointSPtr();

    //!
    //! @brief Allocate a UDP End Point instance
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    UDPEndPointUPtr_t reserveUDPEndPointUPtr();

    //!
    //! @brief Release UDP End Point instance
    //!
    //! @param[in] endPoint raw pointer to the object to be released
    //!
    void releaseUDPEndPointPtr(UDPEndPointPtr_t endPoint);

    //!
    //! @brief Allocate a UDP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return raw pointer to allocated object
    //!
    UDPSocketPtr_t reserveUDPSocketPtr(boost::asio::io_context& ioService);

    //!
    //! @brief Allocate a UDP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData UDP End Point data to bind created socket instance to
    //!
    //! @return raw pointer to allocated object
    //!
    UDPSocketPtr_t reserveUDPSocketPtr(boost::asio::io_context& ioService,
                                       const UDPEndPoint_t& bindData);
    //!
    //! @brief Allocate a UDP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    UDPSocketSPtr_t reserveUDPSocketSPtr(boost::asio::io_context& ioService);

    //!
    //! @brief Allocate a UDP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData UDP End Point data to bind created socket instance to
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    UDPSocketSPtr_t reserveUDPSocketSPtr(boost::asio::io_context& ioService,
                                         const UDPEndPoint_t& bindData);

    //!
    //! @brief Allocate a UDP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    UDPSocketUPtr_t reserveUDPSocketUPtr(boost::asio::io_context& ioService);

    //!
    //! @brief Allocate a UDP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData UDP End Point data to bind created socket instance to
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    UDPSocketUPtr_t reserveUDPSocketUPtr(boost::asio::io_context& ioService,
                                         const UDPEndPoint_t& bindData);

    //!
    //! @brief Release UDP Socket instance
    //!
    //! @param[in] sock UDP Socket object to be released
    //!
    void releaseUDPSocketPtr(UDPSocketPtr_t sock);

    //!
    //! @brief Allocate a TCP End Point instance
    //!
    //! @return raw pointer to allocated object
    //!
    TCPEndPointPtr_t reserveTCPEndPointPtr();

    //!
    //! @brief Allocate a TCP End Point instance
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    TCPEndPointSPtr_t reserveTCPEndPointSPtr();

    //!
    //! @brief Allocate a TCP End Point instance
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    TCPEndPointUPtr_t reserveTCPEndPointUPtr();

    //!
    //! @brief Release TCP End Point instance
    //!
    //! @param[in] endPoint raw pointer to the object to be released
    //!
    void releaseTCPEndPointPtr(TCPEndPointPtr_t endPoint);

    //!
    //! @brief Allocate a TCP Accept instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return raw pointer to allocated object
    //!
    TCPAcceptorPtr_t reserveTCPAcceptorPtr(boost::asio::io_context& ioService);

    //!
    //! @brief Allocate a TCP Accept instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData TCP End Point data to bind created socket instance to
    //! @param[in] addrReuse boolean flag if address reusing is activated
    //!
    //! @return raw pointer to allocated object
    //!
    TCPAcceptorPtr_t reserveTCPAcceptorPtr(boost::asio::io_context& ioService,
                                           const TCPEndPoint_t& bindData,
                                           const bool addrReuse = true);

    //!
    //! @brief Allocate a TCP Accept instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    TCPAcceptorSPtr_t reserveTCPAcceptorSPtr(boost::asio::io_context& ioService);

    //!
    //! @brief Allocate a TCP Accept instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData TCP End Point data to bind created socket instance to
    //! @param[in] addrReuse boolean flag if address reusing is activated
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    TCPAcceptorSPtr_t reserveTCPAcceptorSPtr(boost::asio::io_context& ioService,
                                             const TCPEndPoint_t& bindData,
                                             const bool addrReuse = true);
    //!
    //! @brief Allocate a TCP Accept instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    TCPAcceptorUPtr_t reserveTCPAcceptorUPtr(boost::asio::io_context& ioService);

    //!
    //! @brief Allocate a TCP Accept instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData TCP End Point data to bind created socket instance to
    //! @param[in] addrReuse boolean flag if address reusing is activated
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    TCPAcceptorUPtr_t reserveTCPAcceptorUPtr(boost::asio::io_context& ioService,
                                             const TCPEndPoint_t& bindData,
                                             const bool addrReuse = true);
    //!
    //! @brief Release TCP Accept instance
    //!
    //! @param[in] ap TCP Accept object to be released
    //!
    void releaseTCPAcceptorPtr(TCPAcceptorPtr_t ap);

    //!
    //! @brief Allocate a TCP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return raw pointer to allocated object
    //!
    TCPSocketPtr_t reserveTCPSocketPtr(boost::asio::io_context& ioService);

    //!
    //! @brief Allocate a TCP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData TCP End Point data to bind created socket instance to
    //!
    //! @return raw pointer to allocated object
    //!
    TCPSocketPtr_t reserveTCPSocketPtr(boost::asio::io_context& ioService,
                                       const TCPEndPoint_t& bindData);

    //!
    //! @brief Allocate a TCP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    Defender::Tools::TCPSocketSPtr_t reserveTCPSocketSPtr(boost::asio::io_context& ioService);

    //!
    //! @brief Allocate a TCPP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData TCP End Point data to bind created socket instance to
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    Defender::Tools::TCPSocketSPtr_t reserveTCPSocketSPtr(boost::asio::io_context& ioService,
                                                          const TCPEndPoint_t& bindData);

    //!
    //! @brief Allocate a TCP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    Defender::Tools::TCPSocketUPtr_t reserveTCPSocketUPtr(boost::asio::io_context& ioService);

    //!
    //! @brief Allocate a TCP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData TCP End Point data to bind created socket instance to
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    Defender::Tools::TCPSocketUPtr_t reserveTCPSocketUPtr(boost::asio::io_context& ioService,
                                                          const TCPEndPoint_t& bindData);

    //!
    //! @brief Release TCP Socket instance
    //!
    //! @param[in] sock TCP Socket object to be released
    //!
    void releaseTCPSocketPtr(TCPSocketPtr_t sock);

    //!
    //! @brief Allocate a Deadline Timer instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return raw pointer to allocated object
    //!
    DeadlineTimerPtr_t reserveDeadlineTimerPtr(boost::asio::io_context& ioService);

    //!
    //! @brief Allocate a Deadline Timer instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    DeadlineTimerSPtr_t reserveDeadlineTimerSPtr(boost::asio::io_context& ioService);

    //!
    //! @brief Allocate a Deadline Timer instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    DeadlineTimerUPtr_t reserveDeadlineTimerUPtr(boost::asio::io_context& ioService);

    //!
    //! @brief Release Deadline Timer instance
    //!
    //! @param[in] timer Deadline Timer object to be released
    //!
    void releaseDeadlineTimerPtr(DeadlineTimerPtr_t timer);

    //!
    //! @brief Allocate a Boolean Flag instance
    //!
    //! @param[in] v value to initialize Boolean Flag instance
    //!
    //! @return raw pointer to allocated object
    //!
    AtomicBoolPtr_t reserveAtomicBoolPtr(const bool v = false);

    //!
    //! @brief Allocate a Boolean Flag instance
    //!
    //! @param[in] v value to initialize Boolean Flag instance
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    AtomicBoolSPtr_t reserveAtomicBoolSPtr(const bool v = false);

    //!
    //! @brief Allocate a Boolean Flag instance
    //!
    //! @param[in] v value to initialize Boolean Flag instance
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    AtomicBoolUPtr_t reserveAtomicBoolUPtr(const bool v = false);

    //!
    //! @brief Release Boolean Flag instance
    //!
    //! @param[in] ab Boolean Flag object to be released
    //!
    void releaseAtomicBoolPtr(AtomicBoolPtr_t ab);

    //!
    //! @brief Get Packet Buffer size (in bytes)
    //!
    //! @return size of a Packet Buffer
    //!
    inline std::size_t getPacketBufferSize() const {
        return packetBufferSize_;
    }

    //!
    //! @brief Allocate a Packet Buffer instance
    //!
    //! @return raw pointer to allocated object
    //!
    BufferPtr_t reservePacketBufferPtr();

    //!
    //! @brief Allocate a Packet Buffer instance
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    BufferSPtr_t reservePacketBufferSPtr();

    //!
    //! @brief Allocate a Packet Buffer instance
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    BufferUPtr_t reservePacketBufferUPtr();

    //!
    //! @brief Release Packet Buffer instance
    //!
    //! @param[in] buffer Packet Buffer object to be released
    //!
    void releasePacketBufferPtr(BufferPtr_t buffer);

private:

    using MemoryPool_t = Defender::Tools::MemoryPool_t;

    template <Defender::Common::IsPtr Ptr,
              class... Args>
    static Ptr constructObjectPtr(MemoryPool_t& memoryResourcePool,
                                  const char* description,
                                  Args&&... args) {
        using Type_t = std::remove_pointer_t<Ptr>;
        //
        // Note: `MemoryResourcePool` can throw an exception if a data segment cannot
        //       be allocated (TBD: redesign if exception throwing is unwanted)
        void* p = memoryResourcePool.allocate(sizeof(Type_t),
                                              alignof(Type_t));
        return new (p) Type_t(std::forward<Args>(args)...);
    }

    template <Defender::Common::IsPtr Ptr,
              class... Args>
    static void releaseObjectPtr(Ptr ptr,
                                 MemoryPool_t& memoryResourcePool,
                                 const char* description) {
        using Type_t = std::remove_pointer_t<Ptr>;
        if (ptr) {
            if constexpr (!std::is_trivially_destructible_v<Type_t>) {
                ptr->~Type_t();
                memoryResourcePool.deallocate(ptr,
                                              sizeof(Type_t),
                                              alignof(Type_t));
            }
        }
    }

    template <Defender::Common::IsSharedPtr SPtr,
              class... Args>
    static SPtr constructObjectSPtr(MemoryPool_t& memoryResourcePool,
                                    const char* description,
                                    Args&&... args) {
        using Type_t = typename SPtr::element_type;
        using TypePtr_t = std::add_pointer_t<Type_t>;
        //
        // Note: `MemoryResourcePool` can throw an exception if a data segment cannot
        //       be allocated (TBD: redesign if exception throwing is unwanted)
        void* p = memoryResourcePool.allocate(sizeof(Type_t),
                                              alignof(Type_t));
        TypePtr_t pObj = new (p) Type_t(std::forward<Args>(args)...);
        auto deleter = [&memoryResourcePool](TypePtr_t ptr) {
            memoryResourcePool.deallocate(ptr,
                                          sizeof(Type_t),
                                          alignof(Type_t));
        };
        return SPtr(pObj, std::move(deleter));
    }

    template <Defender::Common::IsUniquePtr UPtr,
              class... Args>
    static UPtr constructObjectUPtr(MemoryPool_t& memoryResourcePool,
                                    const char* description,
                                    Args&&... args) {
        using Type_t = typename UPtr::element_type;
        using PoolDeleter_t = Defender::Tools::PoolDeleter<Type_t>;

        //
        // Note: `MemoryResourcePool` can throw an exception if a data segment cannot
        //       be allocated (TBD: redesign if exception throwing is unwanted)
        void* p = memoryResourcePool.allocate(sizeof(Type_t), alignof(Type_t));
        auto pObj = new (p) Type_t(std::forward<Args>(args)...);
        auto deleter = PoolDeleter_t{memoryResourcePool};

        return UPtr(pObj, std::move(deleter));
    }

    template <class T>
    static void warmUpMemoryBuffer(MemoryPool_t& memoryResourcePool,
                                   const std::size_t bufferNumber) {
        using Type_t = T;
        using PtrVector_t = std::vector<void*>;

        PtrVector_t ptrVector(bufferNumber);

        for (std::size_t i = 0; i < bufferNumber; i++) {
            ptrVector[i] = memoryResourcePool.allocate(sizeof(Type_t),
                                                       alignof(Type_t));
        }

        for (std::size_t i = 0; i < bufferNumber; i++) {
            memoryResourcePool.deallocate(ptrVector[i],
                                          sizeof(Type_t),
                                          alignof(Type_t));
        }
    }

    static void warmUpMemoryBuffer(MemoryPool_t& memoryResourcePool,
                                   const std::size_t bufferSize,
                                   const std::size_t bufferNumber);

    //!
    //! Memory object pool to manage SIP Request objects
    //!
    MemoryPool_t sipRequestMessagePool_ = {};

    //!
    //! Memory object pool to manage SIP Response objects
    //!
    MemoryPool_t sipResponseMessagePool_ = {};

    //!
    //! Memory object pool to manage UDP End Point objects
    //!
    MemoryPool_t udpEndPointPool_ = {};

    //!
    //! Memory object pool to manage UDP Socket objects
    //!
    MemoryPool_t udpSocketPool_ = {};

    //!
    //! Memory object pool to manage TCP End Point objects
    //!
    MemoryPool_t tcpEndPointPool_ = {};

    //!
    //! Memory object pool to manage TCP Acceptor objects
    //!
    MemoryPool_t tcpAcceptorPool_ = {};

    //!
    //! Memory object pool to manage TCP Socket objects
    //!
    MemoryPool_t tcpSocketPool_ = {};

    //!
    //! Memory object bool to manage Deadline Timer objects
    //!
    MemoryPool_t deadlineTimerPool_ = {};

    //!
    //! Memory object pool to manage Boolean Flag objects
    //!
    MemoryPool_t atomicBoolPool_ = {};

    //!
    //! Memory object pool to manage Packet Buffers
    //!
    MemoryPool_t packetBufferPool_ = {};

    std::size_t packetBufferSize_ = 0;
};

}  // namespace Tools
}  // namespace Defender
