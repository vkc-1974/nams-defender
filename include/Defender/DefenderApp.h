// File		:DefenderApp.h
// Author	:Victor Kovalevich
// Created	:Fri Nov 13 19:48:59 2020
#pragma once
#include "Defender/Tools/SIPParserUnit.h"
#include "Defender/Tools/MemoryPoolUnit.h"
#include "Defender/Tools/AppTools.h"
#include "Defender/UDPPacketCollector.h"
#include "Defender/ISIPProcessorUnit.h"
#include "Defender/SIPProcessor.h"
#include <thread>
#include <vector>
#include <memory>

namespace Defender {

//!
//! @ingroup defender_app
//!
//! @brief Defender Application/SIP Listener class
//!
class DefenderApplication: public Defender::ISIPProcessorUnit,
                           public Defender::Common::Stopable {
public:
    //!
    //! @brief Constructor
    //!
    //! @param[in] ioService ASIO service context
    //! @param[in] appConfig Defender configuration
    //!
    DefenderApplication(boost::asio::io_context& ioService,
                        const Defender::Tools::AppConfiguration& appConfig);

    //!
    //! @brief Destructor
    //!
    ~DefenderApplication();

    DefenderApplication() = delete;
    DefenderApplication(const DefenderApplication&) = delete;
    DefenderApplication(DefenderApplication&&) = delete;

    //!
    //!@brief Start Defender Appliation/SIP Listener running
    //!
    //! @details Overriding of @ref Defender::Common::Stopable
    //!
    void start() override;

    //!
    //!@brief Stop Defender Appliation/SIP Listener running
    //!
    //! @details Overriding of @ref Defender::Common::Stopable
    //!
    void stop() override;

private:
    using ThreadVector_t = std::vector<std::jthread>;
    using SIPProcessorSPtr_t = Defender::SIPProcessorSPtr_t;
    using SIPProcessorSPtrVector_t = std::vector<SIPProcessorSPtr_t>;
    using TCPAcceptorVector_t = std::vector<Defender::Tools::TCPAcceptor_t>;
    using UDPSocketSPtrVector_t = std::vector<Defender::Tools::UDPSocketSPtr_t>;
    using ParseResult_t = std::pair<Defender::Tools::SIPParserUnit::ParseState, std::size_t>;

    //!
    //! @brief Round Trip Policy unit used to choose a SIP Processor instance
    //!        to pass inbound SIP Request Message for processing
    //!
    class RoundTripPolicy {
    public:
        //!
        //! @brief Constructor
        //!
        //! @param capacity number of SIP Processors
        //
        RoundTripPolicy(const std::size_t capacity);

        ~RoundTripPolicy() = default;

        //!
        //! @brief Get SIP Processor's index
        //!
        std::size_t next();

    private:
        //!
        //! Number o SIP Processors
        //!
        const std::size_t capacity_;

        //!
        //! Index of the latest SIP Processor chosen
        //!
        std::size_t current_;
    };

    //!
    //! @brief Look through Defender configuration and extract UDP communications
    //!        to be set up and listened on
    //!
    //! @param[in] appConfig Defender configuration
    //!
    //! @return number of UDP connections
    //!
    static std::size_t getUDPAcceptorNumber(const Defender::Tools::AppConfiguration& appConfig);

    //!
    //! @brief Look through Defender configuration and extract TCP communications
    //!        to be set up and listened on
    //!
    //! @param[in] appConfig Defender configuration
    //!
    //! @return number of TCP connections
    //!
    static std::size_t getTCPAcceptorNumber(const Defender::Tools::AppConfiguration& appConfig);

    //!
    //! @brief Put a SIP Request Message for processing
    //!
    //! @see @ref Defender::ISIPProcessorUnit
    //!
    //! @param[in] sipMsg SIP Request Message to be processed
    //! @param[in] protocol Protocol type the request has been received via
    //!                     (TCP or UDP)
    //! @param[in] source IP address of source side
    //! @param[in] port TCP or UDP port number of source side
    //! @param[in] publisher functor used to publish the response
    //!
    void putMessage(const Defender::Tools::SIPRequestMessageSPtr_t& sipMsg,
                    const Defender::Common::Protocol_t protocol,
                    const Defender::Tools::IPAddress_t& source,
                    const std::uint16_t port,
                    const Defender::SIPResponsePublisher_t& publisher) override;

    //!
    //! @brief Poted task initializing application stop operation
    //!
    void doStop();

    //!
    //! @brief Set up a UDP communication to get client requests
    //!
    //! @param[in] bindPoint UDP address to be listened on
    //!
    void addUDPAcceptPoint(const Defender::Common::AddressData& bindPoint);

    //!
    //! @brief Shut UDP connunications down
    //!
    void closeUDPAcceptPoints();

    //!
    //! @brief Callback invoked when a UDP channel is ready for reading or
    //!        if an issue occurs
    //!
    //! @param[in] udpSocket UDP socket that has changed its state
    //! @param[in] error error code passed if an issue occurs
    //!
    void udpPacketReceiveHandler(const Defender::Tools::UDPSocketSPtr_t udpSocket,
                                 const boost::system::error_code& error);

    //!
    //! @brief Deadline timer callback invoked if a finalizing part of inbound
    //!        SIP Request message cannot be received in time
    //!
    //! @param[in] udpSocket UDP socket
    //! @param[in] udpSocketTimer deadline timer associated with given operation
    //! @param[in] source source peer side where SIP Request message is expected
    //!                   to be received from
    //! @param[in] error error code passed if an issue occurs
    //!
    void udpReceiveTimerHandler(const Defender::Tools::UDPSocketSPtr_t udpSocket,
                                const Defender::Tools::DeadlineTimerSPtr_t udpSocketTimer,
                                const Defender::Tools::UDPEndPointSPtr_t source,
                                const boost::system::error_code& error);

    //!
    //! @brief Prepare a UDP socket to get next inbound message
    //!
    //! @param[in] udpSocket UDP socket
    //!
    void doUDPWaitForNextPacket(const Defender::Tools::UDPSocketSPtr_t& udpSocket);

    //!
    //! @brief Read another inbound packet with new SIP Request Message via
    //!        UDP channel and start processing it
    //!
    //! @param[in] udpSocket UDP socket
    //! @param[in] source source peer side where SIP Request message has been
    //!                   received from
    //!
    void doUDPReadAndProcess(const Defender::Tools::UDPSocketSPtr_t& udpSocket,
                             Defender::Tools::UDPEndPoint_t& source);

    //!
    //! @brief Read another inbound chunk of partially received Request Message
    //!        via a UDP channel and go on processing it
    //!
    //! @param[in] udpSocket UDP socket
    //! @param[in] data
    //!
    bool doUDPReadAndProcess(const Defender::Tools::UDPSocketSPtr_t& udpSocket,
                             Defender::UDPCollectionData& data);

    //!
    //! @brief Callback invoked when a SIP Response transmigration via a UDP
    //!        channel is over
    //!
    //! @param[in] udpSocket UDP socket
    //! @param[in] destination UDP End Point where a response has been sent to
    //! @param[in] buffer packet buffer with SIP Response message image sent
    //! @param[in] responseSize SIP Response message image size
    //! @param[in] ioSocketTimer deadline timer used to send a response in time
    //! @param[in] cancelFlag shared boolean flag used to notify if time is over
    //!                       and send operation has been canceled
    //!                       (see @ref udpSendTimerHandler)
    //! @param[in] error error code passed if an issue occurs
    void udpPacketSendHandler(const Defender::Tools::UDPSocketSPtr_t udpSocket,
                              const Defender::Tools::UDPEndPointSPtr_t destination,
                              const Defender::Tools::BufferSPtr_t buffer,
                              const std::size_t responseSize,
                              const Defender::Tools::DeadlineTimerSPtr_t ioSocketTimer,
                              const Defender::Tools::AtomicBoolSPtr_t cancelFlag,
                              const boost::system::error_code& error);

    //!
    //! @brief Callback invoked if time period to send a response message via
    //!        UDP channel is exhausted but sending operation is not completed
    //!        yet
    //!
    //! @param[in] udpSocket UDP socket
    //! @param[in] destination UDP End Point where a response has been sent to
    //! @param[in] ioSocketTimer deadline timer used to send a response in time
    //! @param[in] cancelFlag shared boolean flag used to notify if time is over
    //!                       and send operation has been canceled
    //!                       (see @ref udpPacketSendHandler)
    //! @param[in] error error code passed if an issue occurs
    //!
    void udpSendTimerHandler(const Defender::Tools::UDPSocketSPtr_t udpSocket,
                             const Defender::Tools::UDPEndPointSPtr_t destination,
                             const Defender::Tools::DeadlineTimerSPtr_t ioSocketTimer,
                             const Defender::Tools::AtomicBoolSPtr_t cancelFlag,
                             const boost::system::error_code& error);

    //!
    //! @brief Put a SIP Request message received via UDP channel
    //!        to a SIP Processor
    //!
    //! @param[in] sipMsg SIP Request Message to be processed
    //! @param[in] source source peer side where SIP Request message is expected
    //!                   to be received from
    //! @param[in] udpSocket UDP socket
    //!
    void putMessage(const Defender::Tools::SIPRequestMessageSPtr_t& sipMsg,
                    const Defender::Tools::UDPEndPointSPtr_t& source,
                    const Defender::Tools::UDPSocketSPtr_t& udpSocket);

    //!
    //! @brief Set up a TCP communication to get client requests
    //!
    //! @param[in] bindPoint TCPP address to be listened on
    //!
    void addTCPAcceptPoint(const Defender::Common::AddressData& bindPoint);

    //!
    //! @brief Shut TCP connunications down
    //!
    void closeTCPAcceptPoints();

    //!
    //! @brief Callback invoked when a TCP listen socket changes its state
    //!
    //! @param[in] acceptSocket TCP acceptor
    //! @param[in] ioSocket TCP socket to be used to set up TCP communication chammel
    //! @param[in] peerEndPoint source peer side where connection request has
    //!                         been received from
    //! @param[in] error error code passed if an issue occurs
    //!
    void tcpAcceptHandler(Defender::Tools::TCPAcceptor_t& acceptSocket,
                          const Defender::Tools::TCPSocketSPtr_t ioSocket,
                          const Defender::Tools::TCPEndPointSPtr_t peerEndPoint,
                          const boost::system::error_code& error);

    //!
    //! @brief Initialize TCP Acceptors to get connection requests
    //!
    void startTCPListen();

    //!
    //! @brief Initialize a TCP Acceptor to get connection requests
    //!
    //! @param[in] acceptSocket TCP acceptor
    //!
    void doTCPAccept(Defender::Tools::TCPAcceptor_t& acceptSocket);

    //!
    //! @brief Initialize a TCP socket to receive inbound traffic
    //!
    //! @param[in] ioSocket TCP socket to be used to set up TCP communication chammel
    //! @param[in] peerEndPoint source peer side where connection request is
    //!                         received from
    //! @param[in] buffer packet buffer to receive incomming data
    //! @param[in] bufferSize `buffer` size
    //! @param[in] bufferOffset offset where incomming data is written to passed
    //!                         `buffer` at
    //! @param[in] processedSize number of bytes SIP Parser has processed already
    //! @param[in] lastMsgOffset offset where the latest recognized SIP message
    //!                          in `buffer` is placed from
    //! @param[in] ioSocketTimer deadline timer used to check if a partially
    //!                          retransmitted SIP Request message can be
    //!                          received in time
    //! @param[in] sipMsg SIP Request message instance to be populated with
    //!                   incoming data
    //!
    void doTCPReceive(const Defender::Tools::TCPSocketSPtr_t& ioSocket,
                      const Defender::Tools::TCPEndPointSPtr_t& peerEndPoint,
                      const Defender::Tools::BufferSPtr_t& buffer,
                      const std::size_t bufferSize,
                      const std::size_t bufferOffset,
                      const std::size_t processedSize,
                      const std::size_t lastMsgOffset,
                      const Defender::Tools::DeadlineTimerSPtr_t& ioSocketTimer,
                      const Defender::Tools::SIPRequestMessageSPtr_t& sipMsg);

    //!
    //! @brief Callback invoked when another chunk of the data has been received
    //!        via a TCP cannel or an issue has occurred
    //!
    //! @param[in] ioSocket TCP socket to be used to set up TCP communication chammel
    //! @param[in] peerEndPoint source peer side where data chunk has been
    //!                         received from
    //! @param[in] buffer packet buffer with received incomming data
    //! @param[in] bufferOffset offset where incomming data is written to passed
    //!                         `buffer` at
    //! @param[in] processedSize number of bytes SIP Parser has processed already
    //! @param[in] lastMsgOffset offset where the latest recognized SIP message
    //!                          in `buffer` is placed from
    //! @param[in] ioSocketTimer deadline timer used to check if a partially
    //!                          retransmitted SIP Request message can be
    //!                          received in time
    //!                          (see @ref tcpReceiveTimerHandler)
    //! @param[in] sipMsg SIP Request message instance to be populated with
    //!                   incoming data
    //! @param[in] error error code passed if an issue occurs
    //! @param[in] bytes number of bytes been receved
    //!
    void tcpPacketReceiveHandler(const Defender::Tools::TCPSocketSPtr_t ioSocket,
                                 const Defender::Tools::TCPEndPointSPtr_t peerEndPoint,
                                 Defender::Tools::BufferSPtr_t buffer,
                                 std::size_t bufferOffset,
                                 std::size_t processedSize,
                                 std::size_t lastMsgOffset,
                                 const Defender::Tools::DeadlineTimerSPtr_t ioSocketTimer,
                                 Defender::Tools::SIPRequestMessageSPtr_t sipMsg,
                                 const boost::system::error_code& error,
                                 const std::size_t bytes);

    //!
    //! @brief Callback invoked if a data chunk cannot be received in time via
    //!        a TCP channel
    //!
    //! @param[in] ioSocket TCP socket to be used to set up TCP communication chammel
    //! @param[in] ioSocketTimer deadline timer used to check if a partially
    //!                          retransmitted SIP Request message can be
    //!                          received in time
    //!                          (see @ref tcpPacketReceiveHandler)
    //! @param[in] error error code passed if an issue occurs
    //!
    void tcpReceiveTimerHandler(const Defender::Tools::TCPSocketSPtr_t ioSocket,
                                const Defender::Tools::DeadlineTimerSPtr_t ioSocketTimer,
                                const boost::system::error_code& error);

    //!
    //! @brief Callback invoked when a response message has been sent via a TCP
    //!        channel or an issue occurs
    //!
    //! @param[in] ioSocket TCP socket to be used to set up TCP communication chammel
    //! @param[in] buffer packet buffer with received incomming data
    //! @param[in] responseSize sent message size (in bytes)
    //! @param[in] ioSocketTimer deadline timer used to check if a response
    //!                          is retransmitted in time
    //!                          (see @ref tcpPacketSendHandler)
    //! @param[in] error error code passed if an issue occurs
    //! @param[in] bytes number of bytes been sent
    //!
    void tcpPacketSendHandler(const Defender::Tools::TCPSocketSPtr_t ioSocket,
                              const Defender::Tools::BufferSPtr_t buffer,
                              const std::size_t responseSize,
                              const Defender::Tools::DeadlineTimerSPtr_t ioSocketTimer,
                              const boost::system::error_code& error,
                              const std::size_t bytes);

    //!
    //! @brief Callback invoked when a response message has been sent via a TCP
    //!        channel in time
    //!
    //! @param[in] ioSocket TCP socket to be used to set up TCP communication chammel
    //! @param[in] ioSocketTimer deadline timer used to check if a response
    //!                          is retransmitted in time
    //!                          (see @ref tcpPacketSendHandler)
    //! @param[in] error error code passed if an issue occurs
    //!
    void tcpSendTimerHandler(const Defender::Tools::TCPSocketSPtr_t ioSocket,
                             const Defender::Tools::DeadlineTimerSPtr_t ioSocketTimer,
                             const boost::system::error_code& error);

    //!
    //! @brief Put a SIP Request message received via TCP channel
    //!        to a SIP Processor
    //!
    //! @param[in] sipMsg received SIP Request Message
    //! @param[in] source source peer side where the request has been received
    //!                   from
    //! @param[in] ioSocket TCP socket the request message has been received via
    //!
    void putMessage(const Defender::Tools::SIPRequestMessageSPtr_t& sipMsg,
                    const Defender::Tools::TCPEndPointSPtr_t& source,
                    const Defender::Tools::TCPSocketSPtr_t& ioSocket);

    //!
    //! @brief Shut down TCP socket
    //!
    //! @param[in] ioSocket TCP socket
    //! @param[in] release boolean flag used to release TCP socket used to
    //                     retransmit a response
    //!
    void closeTCPSocket(const Defender::Tools::TCPSocketSPtr_t& ioSocket, const bool release = false);

    //!
    //! @brief Shut down TCP Acceptor
    //!
    //! @param[in] acceptSocket TCP aceptor
    //!
    void closeTCPAcceptPoint(Defender::Tools::TCPAcceptor_t& acceptSocket);

    //!
    //! @brief Invoke SIP Parser to process received data chunk
    //!
    //! @tparam SocketSPtr_t socket type (TCP or UDP)
    //! @tparam EndPointSPtr_t end point type (TCP or UDP)
    //! @param[in] ioSocket socket used to received incoming data
    //! @param[in] peerEndPoint end point (IP address & TCP/UDP port number)
    //!                         where inbound data has been received from
    //! @param[in] buffer data chunk to be processed (parsed)
    //! @param[in] bufferSize buffer size
    //! @param[in] contentSize total amount of bytes collected in `buffer`
    //! @param[in,out] bufferOffset offset where next received data chunk
    //!                             should be written at
    //! @param[in,out] processedSize amount of bytes SIP Parser has processed
    //! @param[in,out] lastMsgOffset offset of the latest SIP Request Message
    //!                              SIP Parser has recognized in processed
    //!                              `buffer`
    //! @param[in,out] sipMsg SIP Request Message to be populated
    //! @param[in] connectionType protocol type (TCP or UDP)
    //!
    //! @return the result SIP parser has returned
    //!
    template <class SocketSPtr_t,
              class EndPointSPtr_t>
    ParseResult_t parseBufferChunk(const SocketSPtr_t& ioSocket,
                                   const EndPointSPtr_t& peerEndPoint,
                                   const Defender::Tools::BufferSPtr_t& buffer,
                                   const std::size_t bufferSize,
                                   const std::size_t contentSize,
                                   std::size_t& bufferOffset,
                                   std::size_t& processedSize,
                                   std::size_t& lastMsgOffset,
                                   Defender::Tools::SIPRequestMessageSPtr_t& sipMsg,
                                   const char* connectionType);

    //!
    //! @brief Publish a response via TCP channel
    //!
    //! @param[in] ioSocket TCP communication socket to be used for data
    //!                     transfer
    //! @param[in] destination TCP destination where the response is sent to
    //! @param[in] sipResponse SIP Response message to be sent
    //! @param[in] attempt number of attempts done to send given response
    //!
    void publishResponse(const Defender::Tools::TCPSocketSPtr_t ioSocket,
                         const Defender::Tools::TCPEndPointSPtr_t destination,
                         const Defender::Tools::SIPResponseMessageSPtr_t sipResponse,
                         const std::size_t attempt = 1);

    //!
    //! @brief Publish a response via UDP channel
    //!
    //! @param[in] udpSocket UDP socket to be used for data transfer
    //! @param[in] destination UDP destination where the response is sent to
    //! @param[in] sipResponse SIP Response message to be sent
    //! @param[in] attempt number of attempts done to send given response
    //!
    void publishResponse(const Defender::Tools::UDPSocketSPtr_t udpSocket,
                         const Defender::Tools::UDPEndPointSPtr_t destination,
                         const Defender::Tools::SIPResponseMessageSPtr_t sipResponse,
                         const std::size_t attempt = 1);

    //!
    //! @brief Spawn and start running SIP Processors in separate threads
    //!
    void runSIPProcessors();

    //!
    //! @brief Notify SIP Processors to stop running
    //!
    void stopSIPProcessors();

    //!
    //! ASIO service context
    //!
    boost::asio::io_context& ioService_;

    //!
    //! Defender configuration
    //!
    const Defender::Tools::AppConfiguration& appConfig_;

    //!
    //! Threads where SIP Processors are running in
    //!
    ThreadVector_t sipProcessorThreads_;

    //!
    //! Collection of SIP Processors
    //!
    SIPProcessorSPtrVector_t sipProcessors_;

    //!
    //! Collection of UDP accept points where client requests are listened on
    //!
    UDPSocketSPtrVector_t udpAcceptors_;

    //!
    //! Collection of TCP acceptors where client connection requests are
    //! listened on
    //!
    TCPAcceptorVector_t tcpAcceptors_;

    //!
    //! Pool based fast Memory allocation unit
    //!
    Defender::Tools::MemoryPoolUnit memoryPoolUnit_;

    //!
    //! SIP Parser
    //!
    Defender::Tools::SIPParserUnit sipParser_;

    //!
    //! Round Trip Policy used to choose a SIP Processor where incoming
    //! SIP Request Message is posted for processing
    //!
    RoundTripPolicy processorChooser_;

    //!
    //! UDP Packet Collector used to order inbound UDP traffic
    //!
    Defender::UDPPacketCollector udpPacketCollector_;

    //!
    //! Empty buffer used for some kinds of data transfer operations
    //!
    std::vector<std::uint8_t> emptyBuffer_;

    //!
    //! SIP Listener TID (thread ID)
    //!
    Defender::Common::tid_t tid_;
};

}  // namespace Defender

#include "Defender/DefenderApp.inc.h"
