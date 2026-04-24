// File		:DefenderAppTCP.cpp
// Author	:Victor Kovalevich
// Created	:Wed Dec  2 13:43:37 2020
#include "Defender/DefenderApp.h"
#include <algorithm>
#include <inttypes.h>

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;

namespace Defender {
std::size_t DefenderApplication::getTCPAcceptorNumber(const AppConfiguration& appConfig) {
    std::size_t res = 0;
    std::for_each(appConfig.listCfg_.bindPoints_.begin(),
                  appConfig.listCfg_.bindPoints_.end(),
                  [&](const AddressData_t& o) { if (o.protocol_ == Protocol_t::TCP){ res++; } });
    return res;
}

void DefenderApplication::addTCPAcceptPoint(const AddressData& bindPoint) {
    tcpAcceptors_.emplace_back(ioService_,
                               TCPEndPoint_t(bindPoint.address_,
                                             bindPoint.port_),
                               true);
}

void DefenderApplication::startTCPListen() {
    std::size_t idx = 0;
    for (auto& acceptSocket: tcpAcceptors_) {
        doTCPAccept(acceptSocket);
    }
}

void DefenderApplication::closeTCPAcceptPoints() {
    for (auto& ap: tcpAcceptors_) {
        boost::system::error_code ec;
        const auto ep = ap.local_endpoint(ec);
        if (!ec) {
            GL_FORKED_LOG_INFOT(tid_,
                                "Closing [%s:%hu/tcp] acceptor",
                                ep.address().to_string().c_str(),
                                ep.port());
        }
        closeTCPAcceptPoint(ap);
    }
}

void DefenderApplication::doTCPAccept(TCPAcceptor_t& acceptSocket) {
    if (!isRunning()) {
        return;
    }

    auto ioSocket = memoryPoolUnit_.reserveTCPSocketSPtr(ioService_);
    auto peerEndPoint = memoryPoolUnit_.reserveTCPEndPointSPtr();
    auto handler = [&acceptSocket,
                    ioSocket,
                    peerEndPoint,
                    this](const boost::system::error_code& error) {
        tcpAcceptHandler(acceptSocket,
                         std::move(ioSocket),
                         std::move(peerEndPoint),
                         error);
    };

    boost::system::error_code ec;
    auto ep = acceptSocket.local_endpoint(ec);

    if (!ec) {
        // clang-format off
        GL_FORKED_LOG_DEBUGT(tid_,
                             "Start listening TCP connection requests at "
                             "[%p][%s:%hu/tcp], ioSocket: [%p/%lu]",
                             static_cast<const void*>(&acceptSocket),
                             ep.address().to_string().c_str(),
                             ep.port(),
                             static_cast<const void*>(&ioSocket->socket()),
                             ioSocket.use_count());
        // clang-format on
    } else {
        // clang-format off
        GL_FORKED_LOG_DEBUGT(tid_,
                             "Start listening TCP connection requests at [%p], "
                             "ioSocket: [%p/%lu]",
                             static_cast<const void*>(&acceptSocket),
                             static_cast<const void*>(&ioSocket->socket()),
                             ioSocket.use_count());
        // clang-format on
    }

    acceptSocket.async_accept(ioSocket->socket(), *peerEndPoint, handler);
}

void DefenderApplication::tcpAcceptHandler(TCPAcceptor_t& acceptSocket,
                                           const TCPSocketSPtr_t ioSocket,
                                           const TCPEndPointSPtr_t peerEndPoint,
                                           const boost::system::error_code& error) {
    if (error) {
        //
        // TBD: check if the code below is correct or not
        if (error == boost::asio::error::operation_aborted) {
            GL_FORKED_LOG_WARNT(tid_,
                                "%s",
                                "TCP acceptor has been closed by the application itself");
            return;
        }

        GL_FORKED_LOG_ERRORT(tid_,
                             "TCP acceptor has run into the issue: [%s]",
                             error.message().c_str());

        closeTCPAcceptPoint(acceptSocket);
        closeTCPSocket(ioSocket);
        stop();
        return;
    }

    if (!isRunning()) {
        // clang-format off
        GL_FORKED_LOG_WARNT(tid_,
                            "New connection request from [%s][%hu] is dropped "
                            "as the service has been stopping",
                            peerEndPoint->address().to_string().c_str(),
                            peerEndPoint->port());
        // clang-format on

        closeTCPAcceptPoint(acceptSocket);
        closeTCPSocket(ioSocket);
        return;
    }

    GL_FORKED_LOG_DEBUGT(tid_,
                         "New connection request from [%s][%hu] has been received",
                         peerEndPoint->address().to_string().c_str(),
                         peerEndPoint->port());

    boost::system::error_code ec;
    ioSocket->socket().non_blocking(true, ec);

    if (ec) {
        // clang-format off
        GL_FORKED_LOG_ERRORT(tid_,
                             "Unable to set [non-blocking] option to TCP socket "
                             "due to occurred issue: [%s]",
                             ec.message().c_str());
        // clang-format on
    } else {
        GL_FORKED_LOG_INFOT(tid_,
                            "[%s:%hu/tcp] access point switched to [non-blocking] mode",
                            peerEndPoint->address().to_string().c_str(),
                            peerEndPoint->port());
    }

    if (appConfig_.listCfg_.socketReadBufferSize_) {
        boost::asio::socket_base::receive_buffer_size option(appConfig_.listCfg_.socketReadBufferSize_);
        ioSocket->socket().set_option(option, ec);

        if (ec) {
            // clang-format off
            GL_FORKED_LOG_ERRORT(tid_,
                                 "Unable to increase TCP socket receive buffer "
                                 "due to occurred issue: [%s]",
                                 ec.message().c_str());
            // clang-format on
        } else {
            GL_FORKED_LOG_INFOT(tid_,
                                "Set read buffer to [%lu] for [%s:%hu/tcp] communication socket",
                                appConfig_.listCfg_.socketReadBufferSize_,
                                peerEndPoint->address().to_string().c_str(),
                                peerEndPoint->port());
        }
    }

    auto buffer = memoryPoolUnit_.reservePacketBufferSPtr();
    const auto bufferSize = memoryPoolUnit_.getPacketBufferSize();
    DeadlineTimerSPtr_t ioSocketTimer;
    auto sipMsg = memoryPoolUnit_.reserveSIPRequestMessageSPtr();

    //
    // Note: Defender uses no time period restriction to receive a message
    //       once a peer connects; it may be useful due to security reasons
    //       and could be implemented in the future
    doTCPReceive(ioSocket,
                 peerEndPoint,
                 buffer,
                 bufferSize,
                 0,
                 0,
                 0,
                 ioSocketTimer,
                 sipMsg);

    doTCPAccept(acceptSocket);
}

void DefenderApplication::doTCPReceive(const TCPSocketSPtr_t& ioSocket,
                                       const TCPEndPointSPtr_t& peerEndPoint,
                                       const BufferSPtr_t& buffer,
                                       const std::size_t bufferSize,
                                       const std::size_t bufferOffset,
                                       const std::size_t processedSize,
                                       const std::size_t lastMsgOffset,
                                       const DeadlineTimerSPtr_t& ioSocketTimer,
                                       const SIPRequestMessageSPtr_t& sipMsg) {
    if (!isRunning()) {
        return;
    }

    // clang-format off
    GL_FORKED_LOG_DEBUGT(tid_,
                         "Ready to receive another data chunk from [%s:%hu/tcp] "
                         "to [%p][%lu] bytes length buffer [%lu:%lu:%lu]",
                         peerEndPoint->address().to_string().c_str(),
                         peerEndPoint->port(),
                         static_cast<void*>(buffer.get()),
                         bufferSize,
                         bufferOffset,
                         processedSize,
                         lastMsgOffset);
    // clang-format on

    auto ioHandler = [=, this](const boost::system::error_code& error,
                               const std::size_t bytes) {
        tcpPacketReceiveHandler(ioSocket,
                                peerEndPoint,
                                buffer,
                                bufferOffset,
                                processedSize,
                                lastMsgOffset,
                                ioSocketTimer,
                                sipMsg,
                                error,
                                bytes);
    };
    auto b = boost::asio::buffer(buffer.get(), bufferSize) + bufferOffset;
    ioSocket->socket().async_receive(b, ioHandler);
    if (ioSocketTimer) {
        auto timerHandler = [=, this](const boost::system::error_code& error) {
            tcpReceiveTimerHandler(ioSocket,
                                   ioSocketTimer,
                                   error);
        };

        ioSocketTimer->expires_after(appConfig_.listCfg_.requestProcessingTimeout_);
        ioSocketTimer->async_wait(timerHandler);
    }
}

void DefenderApplication::tcpPacketReceiveHandler(const TCPSocketSPtr_t ioSocket,
                                                  const TCPEndPointSPtr_t peerEndPoint,
                                                  BufferSPtr_t buffer,
                                                  std::size_t bufferOffset,
                                                  std::size_t processedSize,
                                                  std::size_t lastMsgOffset,
                                                  const DeadlineTimerSPtr_t ioSocketTimer,
                                                  SIPRequestMessageSPtr_t sipMsg,
                                                  const boost::system::error_code& error,
                                                  const std::size_t bytes) {
    if (ioSocketTimer) {
        ioSocketTimer->cancel();
    }

    if (error) {
        if (error == boost::asio::error::operation_aborted) {
            //
            // The application has closed communication channel itself (e.g. time is out)
            GL_FORKED_LOG_WARNT(tid_,
                                "%s",
                                "Unable to receive new messages as "
                                "TCP communication has been just closed by the application itself");
        } else {
            //
            // A serious issue has occured (e.g the peer has closed the channel)
            GL_FORKED_LOG_ERRORT(tid_,
                                 "TCP reader has run into the issue: [%s]",
                                 error.message().c_str());
        }

        //
        // NOTE: if even a request received via given communication channel is
        //       processed now appropriate SIP processor is not notified as
        //       it is expected SIP request processing takes too few of the time!

        //
        // Close TCP communication
        closeTCPSocket(ioSocket);
        return;
    }

    if (!isRunning()) {
        return;
    }

    const std::size_t bufferSize = memoryPoolUnit_.getPacketBufferSize();
    const std::size_t contentSize = bufferOffset + bytes;

    auto res = parseBufferChunk(ioSocket,
                                peerEndPoint,
                                buffer,
                                bufferSize,
                                contentSize,
                                bufferOffset,
                                processedSize,
                                lastMsgOffset,
                                sipMsg,
                                "TCP");

    if (res.first == SIPParserUnit::ParseState::Error) {
        //
        // SIP parser has run into an issue (wrong inbound message);
        // TCP communication to appropriate peer side is closed;
        // it is expected that response publish procedure can recognize
        // in proper way that connection has been dropped

        // clang-format off
        GL_FORKED_LOG_ERRORT(tid_,
                             "TCP connection to [%s:%hu/tcp] is closed "
                             "as message processing has failed",
                             peerEndPoint->address().to_string().c_str(),
                             peerEndPoint->port());
        // clang-format on
        closeTCPSocket(ioSocket);
        return;
    }

    if (res.first == SIPParserUnit::ParseState::Ok) {
        //
        // All messages from the buffer where read/parsed completely;
        // new buffer is reserved to be used in following iterations
        buffer = memoryPoolUnit_.reservePacketBufferSPtr();
        sipMsg = memoryPoolUnit_.reserveSIPRequestMessageSPtr();

        //
        // Note: Defender uses no time restrictions to wait for another inbound
        //       message; connection drop may be useful due to security reasons
        //       and could be implemented in the future
        doTCPReceive(ioSocket,
                     peerEndPoint,
                     buffer,
                     bufferSize,
                     0,
                     0,
                     0,
                     DeadlineTimerSPtr_t(),
                     sipMsg);
        return;
    }

    //
    // Buffer end has not been reached yet, waiting for another message chunk
    // to be received
    bufferOffset += bytes;
    if (res.second > 0) {
        //
        // If at least one message has been extracted we have to reserve another
        // buffer to be used for following read operations (it allows to avoid
        // possible buffer exhausting issue); not completly processed message
        // part is moved there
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
                             "received from [%s:%hu/tcp] peer side as "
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
    auto ioSocketTimerNew = memoryPoolUnit_.reserveDeadlineTimerSPtr(ioService_);

    doTCPReceive(ioSocket,
                 peerEndPoint,
                 buffer,
                 bufferSize,
                 bufferOffset,
                 processedSize,
                 lastMsgOffset,
                 ioSocketTimerNew,
                 sipMsg);
}

void DefenderApplication::tcpReceiveTimerHandler(const TCPSocketSPtr_t ioSocket,
                                                 const DeadlineTimerSPtr_t ioSocketTimer,
                                                 const boost::system::error_code& error) {
    if (error) {
        if (error == boost::asio::error::operation_aborted) {
            //
            // Timer has been cancelled, it looks like data transfer operation
            // has completed properly
            return;
        }

        GL_FORKED_LOG_ERRORT(tid_,
                             "TCP reader deadline timer has run into the issue: [%s]",
                             error.message().c_str());
    } else {
        GL_FORKED_LOG_WARNT(tid_,
                            "%s",
                            "TCP reader deadline timer has expired, communication channel is closed");
    }

    closeTCPSocket(ioSocket);
}

void DefenderApplication::publishResponse(const TCPSocketSPtr_t ioSocket,
                                          const TCPEndPointSPtr_t destination,
                                          const SIPResponseMessageSPtr_t sipResponse,
                                          const std::size_t attempt /*= 1*/) {
    if (!isRunning()) {
        // clang-format off
        GL_FORKED_LOG_WARNT(tid_,
                            "Cannot publish a SIP response to [%s:%hu/tcp] "
                            "as the application is stopping running; "
                            "appropriate TCP channel is closed",
                            destination->address().to_string().c_str(),
                            destination->port());
        // clang-format on

        closeTCPSocket(ioSocket);
        return;
    }

    //
    // This method is intended to be posted into boost::asio::io_context contex
    // Due to data consistency reasons just a single response can be
    // retransmitted via a socket instance; if appropriate socket is in busy state
    // the task is reposted to be executed in a while
    if (ioSocket->reserve() == false) {
        // clang-format off
        GL_FORKED_LOG_WARNT(tid_,
                            "Cannot publish a SIP response "
                            "as appropriate TCP channel is still busy, "
                            "reposting [publishResponse] to try againg in a while, "
                            "attempt [%lu]",
                            attempt);
        // clang-format on
        auto task = [=, this]() {
            publishResponse(ioSocket,
                            destination,
                            sipResponse,
                            attempt + 1);
        };
        boost::asio::post(ioService_,
                          std::move(task));
        return;
    }

    GL_FORKED_LOG_DEBUGT(tid_,
                         "SIP Listener [%d] is going to publish a SIP response",
                         getTid());

    auto buffer = memoryPoolUnit_.reservePacketBufferSPtr();
    auto ioSocketTimer = memoryPoolUnit_.reserveDeadlineTimerSPtr(ioService_);
    const auto bufferSize = memoryPoolUnit_.getPacketBufferSize();
    std::size_t responseSize = sipResponse->serialize(buffer.get(), bufferSize);
    auto timerHandler = [=, this](const boost::system::error_code& error) {
        tcpSendTimerHandler(ioSocket,
                            ioSocketTimer,
                            error);
    };
    auto ioHandler = [=, this](const boost::system::error_code& error,
                            const std::size_t bytes) {
        tcpPacketSendHandler(ioSocket,
                             buffer,
                             responseSize,
                             ioSocketTimer,
                             error,
                             bytes);
    };

    //
    // Waiting for deadline timer expires (it means time period while a request
    // is received from the peer side)
    GL_FORKED_LOG_DEBUGT(tid_,
                         "TCP send operation should be completed in [%" PRId64 "] usecs",
                         appConfig_.listCfg_.requestProcessingTimeout_.count());
    ioSocketTimer->expires_after(appConfig_.listCfg_.requestProcessingTimeout_);
    ioSocketTimer->async_wait(timerHandler);

    //
    // Send a response to the peer
    boost::asio::async_write(ioSocket->socket(),
                             boost::asio::buffer(buffer.get(), responseSize),
                             ioHandler);
    // ioSocket->socket().async_send(boost::asio::buffer(buffer.get(), responseSize),
    //                               ioHandler);
}

void DefenderApplication::tcpPacketSendHandler(const TCPSocketSPtr_t ioSocket,
                                               const BufferSPtr_t buffer,
                                               const std::size_t responseSize,
                                               const DeadlineTimerSPtr_t ioSocketTimer,
                                               const boost::system::error_code& error,
                                               const std::size_t bytes) {
    if (ioSocketTimer) {
        ioSocketTimer->cancel();
    }

    if (error) {
        if (error == boost::asio::error::operation_aborted) {
            //
            // The application has closed communication channel itself (e.g. time is out)
            GL_FORKED_LOG_WARNT(tid_,
                                "%s",
                                "Unable to send new responses as "
                                "TCP communication has been just closed by the application itself");
        } else {
            //
            // A serious issue has occured (e.g the peer has closed the channel)
            GL_FORKED_LOG_ERRORT(tid_,
                                 "TCP reader has run into the issue: [%s]",
                                 error.message().c_str());
        }

        //
        // Close TCP communication
        closeTCPSocket(ioSocket);
    } else {
        //
        // As boost::asio::async_write sends a message completely
        // we are sure the message has been retransmitted successfully
        // clang-format off
        GL_FORKED_LOG_DEBUGT(tid_,
                             "SIP response [%lu][%lu] bytes length "
                             "has been retransmitted via a TCP communication channel",
                             responseSize,
                             bytes);
        // clang-format on
    }

    //
    // Exclusive write operation is over, socket instance can be released now
    ioSocket->release();
}

void DefenderApplication::tcpSendTimerHandler(const TCPSocketSPtr_t ioSocket,
                                              const DeadlineTimerSPtr_t ioSocketTimer,
                                              const boost::system::error_code& error) {
    if (error) {
        if (error == boost::asio::error::operation_aborted) {
            //
            // Time has been cancelled, it looks like data transfer operation
            // has completed properly
            return;
        }

        GL_FORKED_LOG_ERRORT(tid_,
                             "TCP writer deadline timer has run into the issue: [%s]",
                             error.message().c_str());
    } else {
        boost::system::error_code ec;
        auto endpoint = ioSocket->socket().local_endpoint(ec);

        if (ec) {
            GL_FORKED_LOG_WARNT(tid_,
                                "%s",
                                "TCP writer deadline timer has expired, "
                                "communication channel is closed");
        } else {
            // clang-format off
            GL_FORKED_LOG_WARNT(tid_,
                                "TCP writer deadline timer has expired, "
                                "communication channel to [%s:%hu/tcp] is closed",
                                ioSocket->socket().local_endpoint().address().to_string().c_str(),
                                ioSocket->socket().local_endpoint().port());
            // clang-format on
        }
    }

    closeTCPSocket(ioSocket, true);
}

void DefenderApplication::closeTCPSocket(const Defender::Tools::TCPSocketSPtr_t& ioSocket,
                                         const bool release /*=false*/) {
    if (ioSocket) {
        boost::system::error_code ec;
        ioSocket->socket().close(ec);

        if (ec) {
            // clang-format off
            GL_FORKED_LOG_ERRORT(tid_,
                                 "Unable to close TCP socket [%p/%lu] "
                                 "due to occurred issue: [%s]",
                                 static_cast<const void*>(&ioSocket->socket()),
                                 ioSocket.use_count(),
                                 ec.message().c_str());
            // clang-format on
        }
        if (release) {
            ioSocket->release();
            GL_FORKED_LOG_DEBUGT(tid_,
                                 "TCP socket [%p/%lu] has been closed/released",
                                 static_cast<const void*>(&ioSocket->socket()),
                                 ioSocket.use_count());
        } else {
            GL_FORKED_LOG_DEBUGT(tid_,
                                 "TCP socket [%p/%lu] has been closed",
                                 static_cast<const void*>(&ioSocket->socket()),
                                 ioSocket.use_count());
        }
    }
}

void DefenderApplication::closeTCPAcceptPoint(Defender::Tools::TCPAcceptor_t& acceptSocket) {
    boost::system::error_code ec;
    acceptSocket.cancel(ec);
    if (ec) {
        // clang-format off
        GL_FORKED_LOG_ERRORT(tid_,
                             "Unable to cancel TCP accept point [%p] "
                             "due to occurred issue: [%s]",
                             static_cast<const void*>(&acceptSocket),
                             ec.message().c_str());
        // clang-format on
    }
    acceptSocket.close(ec);
    if (ec) {
        // clang-format off
        GL_FORKED_LOG_ERRORT(tid_,
                             "Unable to close TCP accet point [%p] "
                             "due to occurred issue: [%s]",
                             static_cast<const void*>(&acceptSocket),
                             ec.message().c_str());
        // clang-format on
    }
    GL_FORKED_LOG_DEBUGT(tid_,
                         "TCP accept point socket [%p] has been canceled/closed",
                         static_cast<const void*>(&acceptSocket));
}

void DefenderApplication::putMessage(const SIPRequestMessageSPtr_t& sipMsg,
                                     const TCPEndPointSPtr_t& source,
                                     const TCPSocketSPtr_t& ioSocket) {
    if (isRunning()) {
        auto publisher = [=, this](const SIPResponseMessageSPtr_t sipResponse) {
            auto task = [=, this]() {
                publishResponse(TCPSocketSPtr_t(ioSocket),
                                TCPEndPointSPtr_t(source),
                                sipResponse);
            };
            boost::asio::post(ioService_,
                              std::move(task));
        };
        putMessage(sipMsg,
                   Protocol_t::TCP,
                   source->address(),
                   source->port(),
                   std::move(publisher));
    }
}

}  // namespace Defender
