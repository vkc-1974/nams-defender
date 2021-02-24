// File		:SIPProcessor.cpp
// Author	:Victor Kovalevich
// Created	:Sat Nov 14 03:52:14 2020
#include "Defender/SIPProcessor.h"

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;

namespace Defender {
SIPProcessor::SIPProcessor(const SIPProcessorConfig& listCfg,
                           const DBConectionConfig& dbCfg)
    : listCfg_(listCfg),
      dbCfg_(dbCfg),
      state_(RunState::Unknown),
      pid_(-1),
      tid_(-1) {
}

SIPProcessor::~SIPProcessor() {
}

ISIPProcessor::RunState SIPProcessor::getState() const {
    return state_.load(std::memory_order_consume);
}

void SIPProcessor::putMessage(const SIPRequestMessageSPtr_t& sipMsg,
                              const Protocol_t protocol,
                              const IPAddress_t& source,
                              const std::uint16_t port,
                              SIPResponseMessageSPtr_t& sipResponse,
                              const SIPResponsePublisher_t& publisher) {
    //
    // This method is intended to be called in SIP Listener thread context!
    auto task = [=]() {
        beginIteration();
        GL_FORKED_LOG_DEBUGT(tid_,
                             "SIPProcessor::putMessage: msg[%p][%p/%lu]",
                             static_cast<const void*>(&sipMsg),
                             static_cast<const void*>(sipMsg.get()),
                             sipMsg.use_count());
        processMessage(SIPRequestMessageSPtr_t(sipMsg),
                       protocol,
                       IPAddress_t(source),
                       port,
                       SIPResponseMessageSPtr_t(std::move(sipResponse)),
                       SIPResponsePublisher_t(publisher));
        finalizeIteration();
    };

    ioService_.post(task);
}

void SIPProcessor::start() {
    Stopable::start();
    pid_ = getpid();
    tid_ = getTid();
    GL_FORKED_LOG_INFOT(tid_,
                        "SIP Processor [%d][%d] is starting running",
                        getpid(),
                        tid_);
    boost::asio::io_service::work w(ioService_);
    ioService_.run();
    Stopable::stopCompleted();
    GL_FORKED_LOG_INFOT(tid_,
                        "SIP Processor [%d][%d] has stopped running",
                        getpid(),
                        tid_);
}

void SIPProcessor::stop() {
    GL_FORKED_LOG_INFOT(tid_,
                        "%s",
                        "Notify SIP Processor to stop running");
    Stopable::stop();
    ioService_.post([&]() { doStop(); });
}

void SIPProcessor::doStop() {
    ioService_.stop();
}

void SIPProcessor::beginIteration() {
    state_.store(RunState::Processing, std::memory_order_release);
}

void SIPProcessor::finalizeIteration() {
    state_.store(RunState::Waiting, std::memory_order_release);
}

void SIPProcessor::processMessage(const SIPRequestMessageSPtr_t msg,
                                  const Protocol_t protocol,
                                  const IPAddress_t source,
                                  const std::uint16_t port,
                                  SIPResponseMessageSPtr_t sipResponse,
                                  const SIPResponsePublisher_t publisher) {
    //
    // TBD: analyze inbound SIP message to prepare appropriate answer
    //      (confirmation or decline)
    GL_FORKED_LOG_DEBUGT(tid_,
                         "SIP Processor [%d]: start processing SIP INVITE message",
                         tid_);

    GL_FORKED_LOG_DEBUGT(tid_,
                         "SIPProcessor::processMessage[%d]: msg[%p][%p/%lu], bufferSPtr[%p][%p/%lu]",
                         tid_,
                         static_cast<const void*>(&msg),
                         static_cast<const void*>(msg.get()),
                         msg.use_count(),
                         static_cast<const void*>(&msg->bufferSPtr()),
                         static_cast<const void*>(msg->bufferSPtr().get()),
                         msg->bufferSPtr().use_count());

    //
    // NOTE: confirmation is set by default just for debug reasons
    (*sipResponse) = SIPResponseMessage::ResponseStatus::ServiceUnavailable;

    char b[SIPResponseMessage::UserDataLength + 1] = "";

    snprintf(b,
             sizeof(b),
             "SIP Processor [%d][%d]",
             pid_,
             tid_);

    sipResponse->setUserData(b);

    GL_FORKED_LOG_DEBUGT(tid_,
                         "SIP Processor [%d]: processing is over, the response code:  [%d]",
                         tid_,
                         toIntegral(sipResponse->status()));

    publisher(sipResponse);
}

}  // namespace Defender
