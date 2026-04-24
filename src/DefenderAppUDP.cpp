// File		:DefenderAppUDP.cpp
// Author	:Victor Kovalevich
// Created	:Wed Dec  2 13:45:56 2020
#include "Defender/DefenderApp.h"
#include <algorithm>

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;

namespace Defender {
std::size_t DefenderApplication::getUDPAcceptorNumber(const AppConfiguration& appConfig) {
    std::size_t res = 0;
    std::for_each(appConfig.listCfg_.bindPoints_.begin(),
                  appConfig.listCfg_.bindPoints_.end(),
                  [&](const AddressData_t& o) { if (o.protocol_ == Protocol_t::UDP) { res++; } });
    return res;
}

void DefenderApplication::addUDPAcceptPoint(const AddressData& bindPoint) {
    auto udpSocket = memoryPoolUnit_.reserveUDPSocketSPtr(ioService_,
                                                          UDPEndPoint_t(bindPoint.address_,
                                                                        bindPoint.port_));
    boost::system::error_code ec;

    udpSocket->socket().non_blocking(true, ec);
    if (ec) {
        // clang-format off
        GL_FORKED_LOG_ERRORT(tid_,
                             "Unable to set [non-blocking] option to UDP socket "
                             "due to occurred issue: [%s]",
                             ec.message().c_str());
        // clang-format on
    } else {
        GL_FORKED_LOG_INFOT(tid_,
                            "[%s:%hu/udp] access point switched to [non-blocking] mode",
                            bindPoint.address_.to_string().c_str(),
                            bindPoint.port_);
    }

    if (appConfig_.listCfg_.socketReadBufferSize_) {
        boost::asio::socket_base::receive_buffer_size option(appConfig_.listCfg_.socketReadBufferSize_);
        udpSocket->socket().set_option(option, ec);

        if (ec) {
            // clang-format off
            GL_FORKED_LOG_ERRORT(tid_,
                                 "Unable to increase UDP socket receive buffer "
                                 "due to occurred issue: [%s]",
                                 ec.message().c_str());
            // clang-format on
        } else {
            GL_FORKED_LOG_INFOT(tid_,
                                "Set read buffer to [%lu] for [%s:%hu/udp] access point",
                                appConfig_.listCfg_.socketReadBufferSize_,
                                bindPoint.address_.to_string().c_str(),
                                bindPoint.port_);
        }
    }

    udpAcceptors_.emplace_back(udpSocket);
    doUDPWaitForNextPacket(udpSocket);

    GL_FORKED_LOG_INFOT(tid_,
                        "Add UDP listener at [%s:%hu/udp]",
                        bindPoint.address_.to_string().c_str(),
                        bindPoint.port_);
}

void DefenderApplication::closeUDPAcceptPoints() {
    for (auto& ap: udpAcceptors_) {
        boost::system::error_code ec;
        auto ep = ap->socket().local_endpoint(ec);
        //
        // NOTE: `local_endpoint` method may throw an exception;
        //       due to reliability reasons no exception throwing version is used
        if (!ec) {
            GL_FORKED_LOG_INFOT(tid_,
                                "Closing [%s:%hu/udp] acceptor",
                                ep.address().to_string().c_str(),
                                ep.port());
        }
        ap->socket().close();
    }
}

void DefenderApplication::udpPacketReceiveHandler(const UDPSocketSPtr_t udpSocket,
                                                  const boost::system::error_code& error) {
    if (error) {
        if (error == boost::asio::error::operation_aborted) {
            //
            // The application has closed communication channel itself (e.g. time is out)
            GL_FORKED_LOG_WARNT(tid_,
                                "UDP communication [%p:%lu] has been just closed by the application itself",
                                static_cast<const void*>(&udpSocket->socket()),
                                udpSocket.use_count());
            //
            // Close UDP communication
            udpSocket->socket().close();
            return;
        }

        //
        // A serious issue has occured
        // (it is quite strange if an issue occurs on UDP socket and given
        // code branch may not be invokeed ever)
        GL_FORKED_LOG_ERRORT(tid_,
                             "UDP reader has run into the issue: [%s]",
                             error.message().c_str());
        return;
    }

    UDPEndPoint_t peerEndPoint;
    boost::system::error_code err = boost::system::errc::make_error_code(boost::system::errc::success);
    std::size_t size = udpSocket->socket().receive_from(boost::asio::buffer(emptyBuffer_),
                                                        peerEndPoint,
                                                        boost::asio::ip::udp::socket::message_peek,
                                                        err);
    if (err) {
        // clang-format off
        GL_FORKED_LOG_ERRORT(tid_,
                             "Unable to get peer side addrress/port of inbound UDP message "
                             "due to occurred issue: [%s]",
                             err.message().c_str());
        // clang-format on
        return;
    }

    GL_FORKED_LOG_DEBUGT(tid_,
                         "UDP packet from [%s:%hu/udp] is ready to be read",
                         peerEndPoint.address().to_string().c_str(),
                         peerEndPoint.port());

    //
    // Check if there is a message chunk received from given peer side before
    auto item = udpPacketCollector_.lookUp(peerEndPoint);

    if (item == udpPacketCollector_.end()) {
        doUDPReadAndProcess(udpSocket, peerEndPoint);
    } else {
        auto& data = UDPPacketCollector::get(item);
        if (data.timer_) {
            data.timer_->cancel();
        }
        if (doUDPReadAndProcess(udpSocket, data)) {
            udpPacketCollector_.erase(item, false);
        }
    }

    doUDPWaitForNextPacket(udpSocket);
}

void DefenderApplication::udpReceiveTimerHandler(const UDPSocketSPtr_t udpSocket,
                                                 const DeadlineTimerSPtr_t udpSocketTimer,
                                                 const UDPEndPointSPtr_t source,
                                                 const boost::system::error_code& error) {
    if (error) {
        if (error == boost::asio::error::operation_aborted) {
            //
            // Timer has been cancelled, it looks like data transfer operation
            // has completed properly
            return;
        }

        // clang-format off
        GL_FORKED_LOG_ERRORT(tid_,
                             "UDP reader deadline timer to [%s:%hu/udp] peer side "
                             "has run into the issue: [%s]",
                             source->address().to_string().c_str(),
                             source->port(),
                             error.message().c_str());
        // clang-format on
    } else {
        GL_FORKED_LOG_WARNT(tid_,
                            "UDP reader deadline timer to [%s:%hu/udp] peer side has expired",
                            source->address().to_string().c_str(),
                            source->port());
    }

    //
    // TBD: eliminate appropriate data entry in `udpPacketCollector_`
}

void DefenderApplication::publishResponse(const UDPSocketSPtr_t udpSocket,
                                          const Defender::Tools::UDPEndPointSPtr_t destination,
                                          const SIPResponseMessageSPtr_t sipResponse,
                                          const std::size_t attempt /*= 1*/) {
    //
    // This method is intended to be posted into boost::asio::io_context contex
    // Due to data consistency reasons just a single response can be
    // retransmitted via a socket instance; if appropriate socket is in busy state
    // the task is reposted to be executed in a while
    if (udpSocket->reserve() == false) {
        // clang-format off
        GL_FORKED_LOG_WARNT(tid_,
                            "Cannot publish a SIP response to [%s:%hu/udp] peer side "
                            "as appropriate UDP channel is still busy, "
                            "reposting [publishResponse] to try againg in a while, "
                            "attempt [%lu]",
                            destination->address().to_string().c_str(),
                            destination->port(),
                            attempt);
        // clang-format on
        auto task = [=, this]() {
            publishResponse(udpSocket,
                            destination,
                            sipResponse,
                            attempt + 1);
        };
        boost::asio::post(ioService_,
                          std::move(task));
        return;
    }

    // clang-format off
    GL_FORKED_LOG_DEBUGT(tid_,
                         "Start publihing the response to [%s:%hu/udp] peer side, "
                         "attempt: [%lu]",
                         destination->address().to_string().c_str(),
                         destination->port(),
                         attempt);
    // clang-format off

    auto buffer = memoryPoolUnit_.reservePacketBufferSPtr();
    const auto bufferSize = memoryPoolUnit_.getPacketBufferSize();
    std::size_t responseSize = sipResponse->serialize(buffer.get(), bufferSize);
    auto udpSocketTimer = memoryPoolUnit_.reserveDeadlineTimerSPtr(ioService_);
    auto cancelFlag = memoryPoolUnit_.reserveAtomicBoolSPtr(false);

    auto ioHandler = [=, this](const boost::system::error_code& error) {
        udpPacketSendHandler(udpSocket,
                             destination,
                             buffer,
                             responseSize,
                             udpSocketTimer,
                             cancelFlag,
                             error);
    };
    auto timerHandler = [=, this ](const boost::system::error_code& error) {
        udpSendTimerHandler(udpSocket,
                            destination,
                            udpSocketTimer,
                            cancelFlag,
                            error);
    };

    //
    // Waiting for deadline timer expires (it means time period while a request
    // is received from the peer side)
    udpSocketTimer->expires_after(appConfig_.listCfg_.requestProcessingTimeout_);
    udpSocketTimer->async_wait(timerHandler);

    udpSocket->socket().async_wait(boost::asio::ip::udp::socket::wait_write,
                                   ioHandler);
}

void DefenderApplication::doUDPWaitForNextPacket(const UDPSocketSPtr_t& udpSocket) {
    GL_FORKED_LOG_DEBUGT(tid_,
                         "%s",
                         "Set up UDP \"ready for read\" callback");

    auto ioHandler = [=, this](const boost::system::error_code& error) {
        udpPacketReceiveHandler(udpSocket,
                                error);
    };

    udpSocket->socket().async_wait(boost::asio::ip::udp::socket::wait_read,
                                   ioHandler);
}

void DefenderApplication::doUDPReadAndProcess(const UDPSocketSPtr_t& udpSocket,
                                              UDPEndPoint_t& source) {
    //
    // Given method is used if an inbound UDP packet is reeived first time
    // from specified peer (or the latest received packet has been parsed
    // completly)
    const std::size_t bufferSize = memoryPoolUnit_.getPacketBufferSize();
    UDPEndPointSPtr_t peerEndPoint = memoryPoolUnit_.reserveUDPEndPointSPtr();

    //
    // Passed socket is in "ready to read" state
    boost::system::error_code err = boost::system::errc::make_error_code(boost::system::errc::success);
    BufferSPtr_t buffer = memoryPoolUnit_.reservePacketBufferSPtr();
    auto readBuffer = boost::asio::buffer(buffer.get(), bufferSize);
    std::size_t contentSize = udpSocket->socket().receive_from(readBuffer,
                                                               *peerEndPoint,
                                                               0,
                                                               err);
    if (contentSize == 0) {
        if (err) {
            GL_FORKED_LOG_ERRORT(tid_,
                                 "Unable to read UDP packet sent from [%s:%hu/udp] side due to occurred issue: [%s]",
                                 source.address().to_string().c_str(),
                                 source.port(),
                                 err.message().c_str());
        } else {
            GL_FORKED_LOG_ERRORT(tid_,
                                 "Zero size packet has been received from [%s:%hu/udp] side",
                                 peerEndPoint->address().to_string().c_str(),
                                 peerEndPoint->port());
        }
        return;
    }

    GL_FORKED_LOG_DEBUGT(tid_,
                         "[%lu] bytes length package has been received from [%s:%hu/udp] side",
                         contentSize,
                         peerEndPoint->address().to_string().c_str(),
                         peerEndPoint->port());
    //
    // Extract and parse SIP messages from received packet
    SIPRequestMessageSPtr_t sipMsg = memoryPoolUnit_.reserveSIPRequestMessageSPtr();
    DeadlineTimerSPtr_t timer;
    std::size_t bufferOffset = 0;
    std::size_t processedSize = 0;
    std::size_t lastMsgOffset = 0;
    std::size_t extractedMsgNumber = 0;
    auto state = SIPParserUnit::ParseState::Error;

    auto res = parseBufferChunk(udpSocket,
                                peerEndPoint,
                                buffer,
                                bufferSize,
                                contentSize,
                                bufferOffset,
                                processedSize,
                                lastMsgOffset,
                                sipMsg,
                                "UDP");

    if (res.first == Defender::Tools::SIPParserUnit::ParseState::Error) {
        //
        // SIP parser has run into an issue (wrong inbound message)
        return;
    }

    bufferOffset += contentSize;

    if (res.first == SIPParserUnit::ParseState::PartiallyParsed) {
        //
        // The latest message from the buffer was read/parsed partially;
        // new buffer is reserved to be used in following iterations
        if (res.second > 0) {
            //
            // Recevied buffer contained some SIP messages; thus we have to
            // "flush" extracted messages that means to switch to another
            // buffer where partially received message is copied to
            auto newBuffer = memoryPoolUnit_.reservePacketBufferSPtr();
            auto movedPartSize = contentSize - lastMsgOffset;
            std::memcpy(newBuffer.get() + 0,
                        buffer.get() + lastMsgOffset,
                        movedPartSize);
            bufferOffset = movedPartSize;
            processedSize = processedSize - lastMsgOffset;
            lastMsgOffset = 0;
            std::swap(buffer, newBuffer);
            // clang-format off
            GL_FORKED_LOG_DEBUGT(tid_,
                                 "Replace [%p/%lu] buffer with [%p/%lu][%lu/%lu/%lu] "
                                 "with partially received SIP message [%p/%lu] "
                                 "received from [%s:%hu/udp] peer side as "
                                 "[%lu] message(s) was(were) extracted",
                                 static_cast<const void*>(newBuffer.get()),
                                 newBuffer.use_count(),
                                 static_cast<const void*>(buffer.get()),
                                 buffer.use_count(),
                                 bufferOffset,
                                 processedSize,
                                 lastMsgOffset,
                                 static_cast<const void*>(sipMsg.get()),
                                 sipMsg.use_count(),
                                 peerEndPoint->address().to_string().c_str(),
                                 peerEndPoint->port(),
                                 res.second);
            // clang-format on
        }

        //
        // As just a part of a message has been eceived we have to set up deadline
        // timer
        auto udpSocketTimer = memoryPoolUnit_.reserveDeadlineTimerSPtr(ioService_);

        auto timerHandler = [=, this](const boost::system::error_code& error) {
            udpReceiveTimerHandler(udpSocket,
                                   udpSocketTimer,
                                   peerEndPoint,
                                   error);
        };

        udpSocketTimer->expires_after(appConfig_.listCfg_.requestProcessingTimeout_);
        udpSocketTimer->async_wait(timerHandler);
        //
        // This method is invoked if there is no entry to given peer side entry
        // point; thus we can add appropriate entry in UDPPacketCollector unit

        // clang-format off
        GL_FORKED_LOG_DEBUGT(tid_,
                             "Put partially parsed packet buffer [%p/%lu][%lu/%lu/%lu] and "
                             "partially populated SIP message [%p/%lu] received from [%s:%hu/udp] "
                             "info UDP Packet Collector",
                             static_cast<const void*>(buffer.get()),
                             buffer.use_count(),
                             bufferOffset,
                             processedSize,
                             lastMsgOffset,
                             static_cast<const void*>(sipMsg.get()),
                             sipMsg.use_count(),
                             peerEndPoint->address().to_string().c_str(),
                             peerEndPoint->port());
        // clang-format on

        udpPacketCollector_.put(UDPCollectionData(peerEndPoint,
                                                  sipMsg,
                                                  buffer,
                                                  bufferOffset,
                                                  processedSize,
                                                  lastMsgOffset,
                                                  udpSocketTimer));
    }

    // doUDPWaitForNextPacket(udpSocket);
}

bool DefenderApplication::doUDPReadAndProcess(const UDPSocketSPtr_t& udpSocket,
                                              UDPCollectionData& data) {
    //
    // Given method is used if another data chunk is received in inbound
    // UDP packet from specified peer
    const std::size_t bufferSize = memoryPoolUnit_.getPacketBufferSize();

    //
    // Note: `doUDPReadAndProcess` method is called after Peer End Point value
    //       has been read; thus it is expected that `data.endPoint_` and
    //       `source` values both are equal.
    UDPEndPointSPtr_t& peerEndPoint = data.endPoint_;
    SIPRequestMessageSPtr_t& sipMsg = data.sipMsg_;
    BufferSPtr_t& buffer = data.buffer_;
    std::size_t& bufferOffset = data.bufferOffset_;
    std::size_t& processedSize = data.processedSize_;
    std::size_t& lastMsgOffset = data.lastMsgOffset_;
    DeadlineTimerSPtr_t& udpSocketTimer = data.timer_;
    UDPEndPoint_t source;

    // clang-format off
    GL_FORKED_LOG_DEBUGT(tid_,
                         "Go on receiving and processing message chunk from [%s:%hu/udp]: "
                         "partially processed buffer [%p/%lu][%lu/%lu/%lu], "
                         "partially populated SIP message [%p/%lu]",
                         peerEndPoint->address().to_string().c_str(),
                         peerEndPoint->port(),
                         static_cast<const void*>(buffer.get()),
                         buffer.use_count(),
                         bufferOffset,
                         processedSize,
                         lastMsgOffset,
                         static_cast<const void*>(sipMsg.get()),
                         sipMsg.use_count());
    // clang-format on

    boost::system::error_code err = boost::system::errc::make_error_code(boost::system::errc::success);
    auto readBuffer = boost::asio::buffer(buffer.get(), bufferSize) + bufferOffset;

    GL_FORKED_LOG_DEBUGT(tid_,
                         "Destination buffer: [%p][%lu]",
                         readBuffer.data(),
                         readBuffer.size());

    std::size_t chunkSize = udpSocket->socket().receive_from(readBuffer,
                                                             source,
                                                             0,
                                                             err);
    if (chunkSize == 0) {
        if (err) {
            GL_FORKED_LOG_ERRORT(tid_,
                                 "Unable to read UDP packet sent from [%s:%hu/udp] side due to occurred issue: [%s]",
                                 source.address().to_string().c_str(),
                                 source.port(),
                                 err.message().c_str());
        } else {
            GL_FORKED_LOG_ERRORT(tid_,
                                 "Zero size packet has been received from [%s:%hu/udp] side",
                                 source.address().to_string().c_str(),
                                 source.port());
        }

        //
        // Note: an error has occurred; thus appropriate data entry in `udpPacketCollector_`
        //       should be eliminated to try to restore UDP communication channel
        return true;
    }

    std::size_t contentSize = bufferOffset + chunkSize;

    // clang-format off
    GL_FORKED_LOG_DEBUGT(tid_,
                         "Another [%lu][%lu] bytes length chunk "
                         "has been received from [%s:%hu/udp] side",
                         chunkSize,
                         contentSize,
                         peerEndPoint->address().to_string().c_str(),
                         peerEndPoint->port());
    // clang-format on

    //
    // Go on extracting/parsing SIP messages from received data chunk
    auto state = SIPParserUnit::ParseState::Error;

    auto res = parseBufferChunk(udpSocket,
                                peerEndPoint,
                                buffer,
                                bufferSize,
                                contentSize,
                                bufferOffset,
                                processedSize,
                                lastMsgOffset,
                                sipMsg,
                                "UDP");

    if (res.first == Defender::Tools::SIPParserUnit::ParseState::Error) {
        //
        // SIP parser has run into an issue (wrong inbound message)
        return true;
    }

    if (res.first == SIPParserUnit::ParseState::Ok) {
        //
        // All the messages from aggregated data chunks have been just
        // processed/parsed; thus appropriate data entry in `udpPacketCollector_`
        // can be eliminated.

        // clang-format off
        GL_FORKED_LOG_DEBUGT(tid_,
                             "Message set [%lu] bytes length has been received from [%s:%hu/udp] side "
                             "and processed completely",
                             contentSize,
                             peerEndPoint->address().to_string().c_str(),
                             peerEndPoint->port());
        // clang-format on
        return true;
    }

    //
    // The latest message from the buffer was read/parsed partially;
    // new buffer is reserved to be used in following iterations
    bufferOffset += chunkSize;
    if (res.second > 0) {
        //
        // Recevied buffer contained some SIP messages; thus we have to
        // "flush" extracted messages that means to switch to another
        // buffer where partially received message is copied to
        auto newBuffer = memoryPoolUnit_.reservePacketBufferSPtr();
        auto movedPartSize = contentSize - lastMsgOffset;
        std::memcpy(newBuffer.get() + 0,
                    buffer.get() + lastMsgOffset,
                    movedPartSize);
        bufferOffset = 0;
        processedSize = processedSize - lastMsgOffset;
        lastMsgOffset = 0;
        std::swap(buffer, newBuffer);
    }

    //
    // As just a part of a message has been eceived we have to set up deadline
    // timer
    if (!udpSocketTimer) {
        udpSocketTimer = memoryPoolUnit_.reserveDeadlineTimerSPtr(ioService_);
    }

    auto timerHandler = [=, this](const boost::system::error_code& error) {
        udpReceiveTimerHandler(udpSocket,
                               udpSocketTimer,
                               peerEndPoint,
                               error);
    };

    udpSocketTimer->expires_after(appConfig_.listCfg_.requestProcessingTimeout_);
    udpSocketTimer->async_wait(std::move(timerHandler));

    return false;
}

void DefenderApplication::udpPacketSendHandler(const UDPSocketSPtr_t udpSocket,
                                               const UDPEndPointSPtr_t destination,
                                               BufferSPtr_t buffer,
                                               const std::size_t responseSize,
                                               const DeadlineTimerSPtr_t udpSocketTimer,
                                               const AtomicBoolSPtr_t cancelFlag,
                                               const boost::system::error_code& error) {
    if (udpSocketTimer) {
        udpSocketTimer->cancel();
    }

    CallAtReturn<> c([&]() { udpSocket->release(); });

    if (error) {
        if (error == boost::asio::error::operation_aborted) {
            //
            // The application has closed communication channel itself (e.g. time is out)
            // clang-format off
            GL_FORKED_LOG_WARNT(tid_,
                                "UDP communication has been just closed by the application itself, "
                                "response sending to [%s:%hu/udp] operation is dropped",
                                destination->address().to_string().c_str(),
                                destination->port());
            // clang-format on
        } else {
            //
            // A serious issue has occured (e.g the peer has closed the channel)
            // clang-format off
            GL_FORKED_LOG_ERRORT(tid_,
                                 "UDP reader has run into the issue: [%s], "
                                 "response sending to [%s:%hu/udp] operation is dropped",
                                 error.message().c_str(),
                                 destination->address().to_string().c_str(),
                                 destination->port());
            // clang-format on
        }
        return;
    }

    //
    //
    // NOTE   I: if a response cannot be sent in time (send timer expires) we
    //           cannot close UDP connection as it is actually shared by different
    //           peers; we just can stop publishing the response;
    // NOTE  II: `cancelFlag` is shared with `udpSendTimerHandler` method; both of
    //           them can be invoked just in the same thread context (in other
    //           words thare is no concurrent access to it at all);
    // NOTE III: please keep un mind that ASIO context (io_service) calls posted
    //           tasks (callbacks) one by one in a single thread context;
    //           in other words there is a single chanse to get proper value of
    //           `cancelFlag` variable if timer's callback `udpSendTimerHandler`
    //           is invoked BEFORE `udpPacketSendHandler` method; thus we can check
    //           it once only;
    // NOTE  IV: as UDP communication is not reliable it should not be blocking;
    //           thus we can just check if UDP socket is ready for writing and
    //           publish the response at once
    if (cancelFlag->load(std::memory_order_consume) == true) {
        // clang-format off
        GL_FORKED_LOG_ERRORT(tid_,
                             "Time is out to send a response to [%s:%hu] peer side; "
                             "operation is dropped",
                             destination->address().to_string().c_str(),
                             destination->port());
        // clang-format on
        return;
    }

    //
    // NOTE: the response is tried to be sent at once:
    //       it is expected that UDP communication is non-blocking
    std::size_t sentSize = 0;
    std::size_t leftSize = responseSize;
    boost::asio::const_buffer sendBuffer = boost::asio::buffer(buffer.get(), responseSize);

    while (leftSize) {
        boost::system::error_code err = boost::system::errc::make_error_code(boost::system::errc::success);
        sendBuffer += sentSize;
        sentSize = udpSocket->socket().send_to(sendBuffer,
                                               *destination,
                                               0,
                                               err);
        if (sentSize == 0 && err) {
            // clang-format off
            GL_FORKED_LOG_ERRORT(tid_,
                                 "Unable to send a response to [%s:%hu] peer side "
                                 "via UDP comminication due to occurred issue: [%s]",
                                 destination->address().to_string().c_str(),
                                 destination->port(),
                                 error.message().c_str());
            // clang-format on
            //
            // TBD: check if the situation really possible or not
            if (err == boost::system::errc::operation_would_block) {
                continue;
            }
            //
            // TBD: probably it would be good enough
            //      to stop the service running at all
            return;
        }

        leftSize -= sentSize;
    }

    // clang-format off
    GL_FORKED_LOG_DEBUGT(tid_,
                         "[%lu] bytes length response has been sent to [%s:%hu] peer side",
                         responseSize,
                         destination->address().to_string().c_str(),
                         destination->port());
    // clang-format on
}

void DefenderApplication::udpSendTimerHandler(const UDPSocketSPtr_t udpSocket,
                                              const UDPEndPointSPtr_t destination,
                                              const DeadlineTimerSPtr_t udpSocketTimer,
                                              const AtomicBoolSPtr_t cancelFlag,
                                              const boost::system::error_code& error) {
    //
    // This method is invoked in the same thread context as `udpPacketSendHandler`;
    // both of these methods shares `cancelFlag` variable; if time expires it is set
    // to true; in the turn if `udpPacketSendHandler` manages to be invoked AFTER that
    // no message is sent (operation is cancelled)
    if (error) {
        if (error == boost::asio::error::operation_aborted) {
            //
            // Timer has been cancelled, it looks like data transfer operation
            // is done in proper way (or has been ever done already)
            return;
        }

        // clang-format off
        GL_FORKED_LOG_ERRORT(tid_,
                             "UDP send deadline timer has run into the issue: [%s], "
                             "response sending to [%s:%hu] operation is cancelled",
                             error.message().c_str(),
                             destination->address().to_string().c_str(),
                             destination->port());
        // clang-format on
    } else {
        // clang-format off
        GL_FORKED_LOG_WARNT(tid_,
                            "UDP send deadline timer has expired, "
                            "response sending to [%s:%hu] operation is cancelled",
                            destination->address().to_string().c_str(),
                            destination->port());
        // clang-format on
    }

    cancelFlag->store(true, std::memory_order_release);
}

void DefenderApplication::putMessage(const SIPRequestMessageSPtr_t& sipMsg,
                                     const UDPEndPointSPtr_t& source,
                                     const UDPSocketSPtr_t& ioSocket) {
    auto publisher = [=, this](const SIPResponseMessageSPtr_t sipResponse) {
        auto task = [=, this]() {
            publishResponse(ioSocket,
                            source,
                            sipResponse);
        };
        boost::asio::post(ioService_,
                          std::move(task));
    };
    putMessage(sipMsg,
               Protocol_t::UDP,
               source->address(),
               source->port(),
               std::move(publisher));
}

}  // namespace Defender
