// File		:MemoryPoolUnit.h
// Author	:Victor Kovalevich
// Created	:Wed Nov 18 00:12:28 2020
#pragma once
#include "Defender/Tools/SIPMessages.h"
#include "Defender/Tools/Types.h"

namespace Defender {
namespace Tools {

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
    //!
    //! @brief Constructor
    //!
    //! @details **NOTE:** it is expected that buffer size is greater than the
    //!          largest inbound SIP message (in other words any incoming message
    //!          must be placed there, no any extra space should be required)
    //!
    //! @param[in] packetBufferSize size (in bytes) of a buffer to receive/send
    //!                             a UDP/TCP paket<br>
    //!                             **NOTE:** it is expected that buffer size is
    //!                             greater than the largest inbound SIP message
    //!                             (in other words any incoming message must be
    //!                             placed there, no any extra space should be
    //!                             required)
    //! @param[in] packetBufferPoolSize  packet buffer pool size; in other words
    //!                                  expected average amount of received/sent
    //!                                  packets
    //! @param[in] udpPoolSize number of UDP Sockets/End Points reserved in
    //!                        appropriate memory pools; in oher words expected
    //!                        average amount of opened UDP communications
    //! @param[in] tcpPoolSize number of TCP Sockets/End Points reserved in
    //!                        appropriate memory pools; in oher words expected
    //!                        average amount of opened TCP communications
    //!
    MemoryPoolUnit(const std::size_t packetBufferSize,
                   const std::size_t packetBufferPoolSize,
                   const std::size_t udpPoolSize,
                   const std::size_t tcpPoolSize);
    ~MemoryPoolUnit();

    MemoryPoolUnit() = delete;
    MemoryPoolUnit(const MemoryPoolUnit&) = delete;
    MemoryPoolUnit(MemoryPoolUnit&&) = delete;

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @return raw pointer to allocated object
    //!
    Defender::Tools::SIPRequestMessagePtr_t reserveSIPRequestMessagePtr();

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    Defender::Tools::SIPRequestMessageSPtr_t reserveSIPRequestMessageSPtr();

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    Defender::Tools::SIPRequestMessageUPtr_t reserveSIPRequestMessageUPtr();

    //!
    //! @brief Release SIP Request message instance
    //!
    //! @param[in] msg raw pointer to the object to be released
    //!
    void releaseSIPRequestMessagePtr(Defender::Tools::SIPRequestMessagePtr_t msg);

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @param[in] requestMsg original SIP Request message
    //!
    //! @return raw pointer to allocated object
    //!
    Defender::Tools::SIPResponseMessagePtr_t reserveSIPResponseMessagePtr(const Defender::Tools::SIPRequestMessageSPtr_t& requestMsg);

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @param[in] status SIP Response status
    //! @param[in] requestMsg original SIP Request message
    //!
    //! @return raw pointer to allocated object
    //!
    Defender::Tools::SIPResponseMessagePtr_t reserveSIPResponseMessagePtr(const Defender::Tools::SIPResponseMessage::ResponseStatus status,
                                                                          const Defender::Tools::SIPRequestMessageSPtr_t& requestMsg);

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @param[in] requestMsg original SIP Request message
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    Defender::Tools::SIPResponseMessageSPtr_t reserveSIPResponseMessageSPtr(const Defender::Tools::SIPRequestMessageSPtr_t& requestMsg);

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @param[in] status SIP Response status
    //! @param[in] requestMsg original SIP Request message
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    Defender::Tools::SIPResponseMessageSPtr_t reserveSIPResponseMessageSPtr(const Defender::Tools::SIPResponseMessage::ResponseStatus status,
                                                                            const Defender::Tools::SIPRequestMessageSPtr_t& requestMsg);

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @param[in] requestMsg original SIP Request message
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    Defender::Tools::SIPResponseMessageUPtr_t reserveSIPResponseMessageUPtr(const Defender::Tools::SIPRequestMessageSPtr_t& requestMsg);

    //!
    //! @brief Allocate a SIP Request message instance
    //!
    //! @param[in] status SIP Response status
    //! @param[in] requestMsg original SIP Request message
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    Defender::Tools::SIPResponseMessageUPtr_t reserveSIPResponseMessageUPtr(const Defender::Tools::SIPResponseMessage::ResponseStatus status,
                                                                            const Defender::Tools::SIPRequestMessageSPtr_t& requestMsg);

    //!
    //! @brief Release SIP Response message instance
    //!
    //! @param[in] msg raw pointer to the object to be released
    //!
    void releaseSIPResponseMessagePtr(Defender::Tools::SIPResponseMessagePtr_t msg);

    //!
    //! @brief Allocate a UDP End Point instance
    //!
    //! @return raw pointer to allocated object
    //!
    Defender::Tools::UDPEndPointPtr_t reserveUDPEndPointPtr();

    //!
    //! @brief Allocate a UDP End Point instance
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    Defender::Tools::UDPEndPointSPtr_t reserveUDPEndPointSPtr();

    //!
    //! @brief Allocate a UDP End Point instance
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    Defender::Tools::UDPEndPointUPtr_t reserveUDPEndPointUPtr();

    //!
    //! @brief Release UDP End Point instance
    //!
    //! @param[in] endPoint raw pointer to the object to be released
    //!
    void releaseUDPEndPointPtr(Defender::Tools::UDPEndPointPtr_t endPoint);

    //!
    //! @brief Allocate a UDP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return raw pointer to allocated object
    //!
    Defender::Tools::UDPSocketPtr_t reserveUDPSocketPtr(boost::asio::io_service& ioService);

    //!
    //! @brief Allocate a UDP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData UDP End Point data to bind created socket instance to
    //!
    //! @return raw pointer to allocated object
    //!
    Defender::Tools::UDPSocketPtr_t reserveUDPSocketPtr(boost::asio::io_service& ioService,
                                                        const Defender::Tools::UDPEndPoint_t& bindData);

    //!
    //! @brief Allocate a UDP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    Defender::Tools::UDPSocketSPtr_t reserveUDPSocketSPtr(boost::asio::io_service& ioService);

    //!
    //! @brief Allocate a UDP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData UDP End Point data to bind created socket instance to
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    Defender::Tools::UDPSocketSPtr_t reserveUDPSocketSPtr(boost::asio::io_service& ioService,
                                                          const Defender::Tools::UDPEndPoint_t& bindData);

    //!
    //! @brief Allocate a UDP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    Defender::Tools::UDPSocketUPtr_t reserveUDPSocketUPtr(boost::asio::io_service& ioService);

    //!
    //! @brief Allocate a UDP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData UDP End Point data to bind created socket instance to
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    Defender::Tools::UDPSocketUPtr_t reserveUDPSocketUPtr(boost::asio::io_service& ioService,
                                                          const Defender::Tools::UDPEndPoint_t& bindData);

    //!
    //! @brief Release UDP Socket instance
    //!
    //! @param[in] sock UDP Socket object to be released
    //!
    void releaseUDPSocketPtr(Defender::Tools::UDPSocketPtr_t sock);

    //!
    //! @brief Allocate a TCP End Point instance
    //!
    //! @return raw pointer to allocated object
    //!
    Defender::Tools::TCPEndPointPtr_t reserveTCPEndPointPtr();

    //!
    //! @brief Allocate a TCP End Point instance
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    Defender::Tools::TCPEndPointSPtr_t reserveTCPEndPointSPtr();

    //!
    //! @brief Allocate a TCP End Point instance
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    Defender::Tools::TCPEndPointUPtr_t reserveTCPEndPointUPtr();

    //!
    //! @brief Release TCP End Point instance
    //!
    //! @param[in] endPoint raw pointer to the object to be released
    //!
    void releaseTCPEndPointPtr(Defender::Tools::TCPEndPointPtr_t endPoint);

    //!
    //! @brief Allocate a TCP Accept instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return raw pointer to allocated object
    //!
    Defender::Tools::TCPAcceptorPtr_t reserveTCPAcceptorPtr(boost::asio::io_service& ioService);

    //!
    //! @brief Allocate a TCP Accept instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData TCP End Point data to bind created socket instance to
    //! @param[in] addrReuse boolean flag if address reusing is activated
    //!
    //! @return raw pointer to allocated object
    //!
    Defender::Tools::TCPAcceptorPtr_t reserveTCPAcceptorPtr(boost::asio::io_service& ioService,
                                                            const Defender::Tools::TCPEndPoint_t& bindData,
                                                            const bool addrReuse = true);

    //!
    //! @brief Allocate a TCP Accept instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    Defender::Tools::TCPAcceptorSPtr_t reserveTCPAcceptorSPtr(boost::asio::io_service& ioService);

    //!
    //! @brief Allocate a TCP Accept instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData TCP End Point data to bind created socket instance to
    //! @param[in] addrReuse boolean flag if address reusing is activated
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    Defender::Tools::TCPAcceptorSPtr_t reserveTCPAcceptorSPtr(boost::asio::io_service& ioService,
                                                              const Defender::Tools::TCPEndPoint_t& bindData,
                                                              const bool addrReuse = true);
    //!
    //! @brief Allocate a TCP Accept instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    Defender::Tools::TCPAcceptorUPtr_t reserveTCPAcceptorUPtr(boost::asio::io_service& ioService);

    //!
    //! @brief Allocate a TCP Accept instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData TCP End Point data to bind created socket instance to
    //! @param[in] addrReuse boolean flag if address reusing is activated
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    Defender::Tools::TCPAcceptorUPtr_t reserveTCPAcceptorUPtr(boost::asio::io_service& ioService,
                                                              const Defender::Tools::TCPEndPoint_t& bindData,
                                                              const bool addrReuse = true);

    //!
    //! @brief Release TCP Accept instance
    //!
    //! @param[in] ap TCP Accept object to be released
    //!
    void releaseTCPAcceptorPtr(Defender::Tools::TCPAcceptorPtr_t ap);

    //!
    //! @brief Allocate a TCP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return raw pointer to allocated object
    //!
    Defender::Tools::TCPSocketPtr_t reserveTCPSocketPtr(boost::asio::io_service& ioService);

    //!
    //! @brief Allocate a TCP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData TCP End Point data to bind created socket instance to
    //!
    //! @return raw pointer to allocated object
    //!
    Defender::Tools::TCPSocketPtr_t reserveTCPSocketPtr(boost::asio::io_service& ioService,
                                                        const Defender::Tools::TCPEndPoint_t& bindData);

    //!
    //! @brief Allocate a TCP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    Defender::Tools::TCPSocketSPtr_t reserveTCPSocketSPtr(boost::asio::io_service& ioService);

    //!
    //! @brief Allocate a TCPP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData TCP End Point data to bind created socket instance to
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    Defender::Tools::TCPSocketSPtr_t reserveTCPSocketSPtr(boost::asio::io_service& ioService,
                                                          const Defender::Tools::TCPEndPoint_t& bindData);

    //!
    //! @brief Allocate a TCP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    Defender::Tools::TCPSocketUPtr_t reserveTCPSocketUPtr(boost::asio::io_service& ioService);

    //!
    //! @brief Allocate a TCP Socket instance
    //!
    //! @param[in] ioService ASIO service contex
    //! @param[in] bindData TCP End Point data to bind created socket instance to
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    Defender::Tools::TCPSocketUPtr_t reserveTCPSocketUPtr(boost::asio::io_service& ioService,
                                                          const Defender::Tools::TCPEndPoint_t& bindData);

    //!
    //! @brief Release TCP Socket instance
    //!
    //! @param[in] sock TCP Socket object to be released
    //!
    void releaseTCPSocketPtr(Defender::Tools::TCPSocketPtr_t sock);

    //!
    //! @brief Allocate a Deadline Timer instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return raw pointer to allocated object
    //!
    Defender::Tools::DeadlineTimerPtr_t reserveDeadlineTimerPtr(boost::asio::io_service& ioService);

    //!
    //! @brief Allocate a Deadline Timer instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    Defender::Tools::DeadlineTimerSPtr_t reserveDeadlineTimerSPtr(boost::asio::io_service& ioService);

    //!
    //! @brief Allocate a Deadline Timer instance
    //!
    //! @param[in] ioService ASIO service contex
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    Defender::Tools::DeadlineTimerUPtr_t reserveDeadlineTimerUPtr(boost::asio::io_service& ioService);

    //!
    //! @brief Release Deadline Timer instance
    //!
    //! @param[in] timer Deadline Timer object to be released
    //!
    void releaseDeadlineTimerPtr(Defender::Tools::DeadlineTimerPtr_t timer);

    //!
    //! @brief Allocate a Boolean Flag instance
    //!
    //! @param[in] v value to initialize Boolean Flag instance
    //!
    //! @return raw pointer to allocated object
    //!
    Defender::Tools::AtomicBoolPtr_t reserveAtomicBoolPtr(const bool v = false);

    //!
    //! @brief Allocate a Boolean Flag instance
    //!
    //! @param[in] v value to initialize Boolean Flag instance
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    Defender::Tools::AtomicBoolSPtr_t reserveAtomicBoolSPtr(const bool v = false);

    //!
    //! @brief Allocate a Boolean Flag instance
    //!
    //! @param[in] v value to initialize Boolean Flag instance
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    Defender::Tools::AtomicBoolUPtr_t reserveAtomicBoolUPtr(const bool v = false);

    //!
    //! @brief Release Boolean Flag instance
    //!
    //! @param[in] ab Boolean Flag object to be released
    //!
    void releaseAtomicBoolPtr(Defender::Tools::AtomicBoolPtr_t ab);

    //!
    //! @brief Get Packet Buffer size (in bytes)
    //!
    //! @return size of available Backet Buffers
    //!
    std::size_t getPacketBufferSize() const;

    //!
    //! @brief Allocate a Packet Buffer instance
    //!
    //! @return raw pointer to allocated object
    //!
    Defender::Tools::BufferPtr_t reservePacketBufferPtr();

    //!
    //! @brief Allocate a Packet Buffer instance
    //!
    //! @return `shared_ptr` pointer to allocated object
    //!
    Defender::Tools::BufferSPtr_t reservePacketBufferSPtr();

    //!
    //! @brief Allocate a Packet Buffer instance
    //!
    //! @return `unique_ptr` pointer to allocated object
    //!
    Defender::Tools::BufferUPtr_t reservePacketBufferUPtr();

    //!
    //! @brief Release Packet Buffer instance
    //!
    //! @param[in] buffer Packet Buffer object to be released
    //!
    void releasePacketBufferPtr(Defender::Tools::BufferPtr_t buffer);

private:
    //!
    //! Memory object buffer to manage SIP Request objects
    //!
    boost::object_pool<Defender::Tools::SIPRequestMessage> sipRequestMessagePool_;

    //!
    //! Memory object buffer to manage SIP Response objects
    //!
    boost::object_pool<Defender::Tools::SIPResponseMessage> sipResponseMessagePool_;

    //!
    //! Memory object buffer to manage UDP End Point objects
    //!
    boost::object_pool<Defender::Tools::UDPEndPoint_t> udpEndPointPool_;

    //!
    //! Memory object buffer to manage UDP Socket objects
    //!
    boost::object_pool<Defender::Tools::UDPSocket_t> udpSocketPool_;

    //!
    //! Memory object buffer to manage TCP End Point objects
    //!
    boost::object_pool<Defender::Tools::TCPEndPoint_t> tcpEndPointPool_;

    //!
    //! Memory object buffer to manage TCP Acceptor objects
    //!
    boost::object_pool<Defender::Tools::TCPAcceptor_t> tcpAcceptorPool_;

    //!
    //! Memory object buffer to manage TCP Socket objects
    //!
    boost::object_pool<Defender::Tools::TCPSocket_t> tcpSocketPool_;

    //!
    //! Memory object buffer to manage Deadline Timer objects
    //!
    boost::object_pool<Defender::Tools::DeadlineTimer_t> deadlineTimerPool_;

    //!
    //! Memory object buffer to manage Boolean Flag objects
    //!
    boost::object_pool<Defender::Tools::AtomicBool_t> atomicBoolPool_;

    //!
    //! Memory object buffer to manage Packet Buffers
    //!
    boost::pool<> packetBufferPool_;
};

}  // namespace Tools
}  // namespace Defender
