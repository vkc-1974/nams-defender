// File		:DefenderApp.cpp
// Author	:Victor Kovalevich
// Created	:Fri Nov 13 19:53:41 2020
#include "Defender/DefenderApp.h"
#include <format>
#include <algorithm>

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;

namespace Defender {

DefenderApplication::RoundTripPolicy::RoundTripPolicy(const std::size_t capacity)
    : capacity_(capacity),
      current_(0) {
}

std::size_t DefenderApplication::RoundTripPolicy::next() {
    auto res = current_;
    current_ = (current_ + 1) % capacity_;
    return res;
}

DefenderApplication::DefenderApplication(boost::asio::io_context& ioService,
                                         const AppConfiguration& appConfig)
    : ioService_(ioService),
      appConfig_(appConfig),
      memoryPoolUnit_(MemoryPoolUnitOptions{
            .packetBufferSize_     = appConfig.listCfg_.bufferLength_,
            .packetBufferPoolSize_ = appConfig.listCfg_.bufferPoolSize_,
            .udpPoolSize_          = getUDPAcceptorNumber(appConfig),
            .tcpPoolSize_          = getTCPAcceptorNumber(appConfig)
        }),
      processorChooser_(appConfig.listCfg_.number_),
      tid_(getTid()) {
    for (std::size_t i = 0; i < appConfig.listCfg_.number_; i++) {
        sipProcessors_.emplace_back(std::make_shared<SIPProcessor>(appConfig.listCfg_,
                                                                    appConfig.dbCfg_));
    }
}

DefenderApplication::~DefenderApplication() {
}

void DefenderApplication::start() {
    //
    // Change service's state to "running"
    Stopable::start();

    //
    // Start SIP processors' threads running
    runSIPProcessors();

    for (const auto& bindPoint: appConfig_.listCfg_.bindPoints_) {
        const std::string s = bindPoint;
        GL_FORKED_LOG_INFOT(tid_,
                            "Add [%s] accept point to SIP listener",
                            s.c_str());
        if (bindPoint.protocol_ == Protocol_t::UDP) {
            addUDPAcceptPoint(bindPoint);
        } else if (bindPoint.protocol_ == Protocol_t::TCP) {
            addTCPAcceptPoint(bindPoint);
        } else {
            auto error = std::format("Unable to process unsupported acept point [{}]",
                                     s);
            GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
        }
    }

    startTCPListen();
}

void DefenderApplication::stop() {
    //
    // Change service's state to "is stopping"
    Stopable::stop();
    auto task = [this]() {
        doStop();
    };
    boost::asio::post(ioService_,
                      std::move(task));
}

void DefenderApplication::doStop() {
    GL_FORKED_LOG_WARNT(tid_,
                        "%s",
                        "Defender Application stops running");
    //
    // Stop SIP Processors (threads)
    stopSIPProcessors();
    GL_FORKED_LOG_WARNT(tid_,
                        "[%lu] SIP Processor Thread(s) has(ve) stopped running",
                        sipProcessorThreads_.size());

    //
    // Close TCP Acceptors
    closeTCPAcceptPoints();

    //
    // Close UDP Acceptors
    closeUDPAcceptPoints();

    //
    // Change service's state to "stopped"
    Stopable::stopCompleted();
}

void DefenderApplication::putMessage(const SIPRequestMessageSPtr_t& sipMsg,
                                     const Protocol_t protocol,
                                     const IPAddress_t& source,
                                     const std::uint16_t port,
                                     const SIPResponsePublisher_t& publisher) {
    //
    // Looking for a SIP processor to pass the message for processing
    std::size_t idx = processorChooser_.next();
    auto sipResponse = memoryPoolUnit_.reserveSIPResponseMessageSPtr(sipMsg);
    sipProcessors_[idx]->putMessage(sipMsg,
                                    protocol,
                                    source,
                                    port,
                                    sipResponse,
                                    publisher);
}

void DefenderApplication::runSIPProcessors() {
    for (auto& processor: sipProcessors_) {
        sipProcessorThreads_.emplace_back([proc = processor]() { proc->start(); });
    }
    GL_FORKED_LOG_INFOT(tid_,
                        "[%lu] SIP Processors Threads have been started running",
                        sipProcessorThreads_.size());
}

void DefenderApplication::stopSIPProcessors() {
    for (auto& processor: sipProcessors_) {
        processor->stop();
    }
    for (auto& th: sipProcessorThreads_) {
        th.join();
    }
}

}  // namespace Defender
